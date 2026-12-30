// ============================================================================
// main_3ds.cpp — the 3DS frontend's session.
//
// The 3DS is one of MDK's two frontends. It owns the platform lifecycle (apt,
// the display, the input) and drives the shared game through the render.h
// seam; it never touches a C3D type itself (every GPU call goes through
// renderer_c3d.cpp).
//
// WHAT IS HERE: the boot -- FZ/DN, the heap split, the log, the services, the
// renderer, the config, the controls, the save games, the game flow -- then the
// SESSION LOOP, which goes round the screens the flow names: the stream
// (stream_3ds.cpp), the front screens (menu_screens_3ds.cpp: the menu, the
// statistics, the briefing, the fall, the save prompt, the end movies), and the
// level; then the teardown, in dependency order.
//
// WHAT IS NOT HERE: the level itself -- its load, its frame loop, its end and
// its teardown -- is runLevel3ds (level_3ds.cpp, split out of this file on
// 2026-12-02), which reads and writes the session's state through LevelLoop3ds.
//
// The lifecycle rules are AGENTS.md P1; the frame rules are P2.
// ============================================================================

#include <3ds.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <map>
#include <memory>
#include <new>
#include <string>

#include "audio/audio_3ds.h"
#include "audio/audio_dsp_3ds.h"
#include "audio/level_music.h"
#include "audio/sound_bank.h"
#include "audio/sound_mixer.h"
#include "formats/bni.h"
#include "formats/cmi.h"
#include "formats/file_system.h"
#include "formats/mdk_data.h"
#include "game/arena_space.h"
#include "game/arena_views.h"
#include "game/enhanced_config.h"
#include "game/enhanced_menu.h"
#include "game/cheats_menu.h"
#include "platform/controls_3ds.h"
#include "game/font_view.h"
#include "game/cutscene_camera.h"
#include "game/strike_view.h"
#include "game/follow_camera.h"
#include "game/frame_blend.h"
#include "fall/fall_sim.h"
#include "game/game_flow.h"
#include "game/game_settings.h"
#include "game/pause_menu.h"
#include "game/screen_view.h"
#include "game/save_games.h"
#include "game/save_prompt.h"
#include "game/viewer_saves.h"
#include "game/hud_view.h"
#include "game/input.h"
#include "game/kurt_sprite.h"
#include "game/level_data.h"
#include "game/level_light.h"
#include "game/mod_images.h"
#include "game/level_view.h"
#include "game/effects_draw.h"
#include "game/rope_view.h"
#include "game/effects_view.h"
#include "game/object_draw.h"
#include "game/object_view.h"
#include "game/play_memory.h"
#include "game/player.h"
#include "game/loading_screen.h"
#include "game/sniper_view.h"
#include "render/camera_builder.h"
#include "render/material_resolver.h"
#include "render/render.h"
#include "updater/mdk_updater.h"
#include "formats/ascii_case.h"
#include "scripts/game_stats.h"
#include "scripts/pose_cache.h"
#include "scripts/script_runtime.h"
#include "util/math_lut.h"
#include "platform/filesystem_romfs.h"
#include "game/sky_modes.h"
#include "platform/input_3ds.h"
#include "platform/vfp_fpscr.h"
#include "platform/log_3ds.h"
#include "platform/run_end_3ds.h"
#include "platform/stream_worker_3ds.h"
#include "config_3ds.h"
#include "level_load_3ds.h"
#include "level_3ds.h"
#include "menu_screens_3ds.h"
#include "packs_3ds.h"
#include "render/render_c3d_hd_set.h"
#include "render/render_c3d_mirror.h"
#include "platform/clock_3ds.h"
#include "platform/bottom_screen_3ds.h"
#include "platform/heap_probe_3ds.h"
#include "platform/heap_split_policy.h"
#include "stream_3ds.h"

namespace {

// Set by the APT lifecycle hook when the console wakes (lid opened /
// resumed): the main loop rebases its frame clock on the next frame
// (P1, AGENTS.md 11) instead of spending the suspended interval. The
// hook itself does nothing but set this; all work stays on the loop's
// own thread.
static volatile bool g_resumePending = false;

} // namespace

int main(int argc, char** argv) {
    // P1 lifecycle (AGENTS.md 11): know when the console sleeps and
    // wakes. The hook only records the wake; the loop rebases its clock
    // and logs it there. Unregistered before return, below.
    // Issue #3: query the model once BEFORE any backlight call or APT hook
    // registration. The Old 2DS shares one LCD panel/backlight, so a bottom
    // backlight power-off would blank both screens; that query also feeds the
    // 800px hardware gate below (wideScreen).
    mdk::bottomScreenInit();
    static aptHookCookie s_lifecycleCookie;
    aptHook(&s_lifecycleCookie,
            [](APT_HookType hook, void*) {
                if (hook == APTHOOK_ONWAKEUP || hook == APTHOOK_ONRESTORE) {
                    // Back in front: the loops rebase their clocks and take the
                    // bottom screen dark again via this flag (main thread, game
                    // in front). Not set here: this runs while APT hands focus
                    // back, before the frame loop resumes.
                    g_resumePending = true;
                } else if (hook == APTHOOK_ONSUSPEND || hook == APTHOOK_ONSLEEP ||
                           hook == APTHOOK_ONEXIT) {
                    // Hand the OS a LIT bottom screen for anything it drives
                    // itself: the HOME menu needs it, and the launcher will NOT
                    // re-power a backlight we turned off, so exit must restore it
                    // too (Turok / Perfect Dark both do this). The call is a
                    // transient gsp::Lcd session, so it is safe to issue from
                    // inside the hook and across the applet handover.
                    mdk::bottomScreenLight(true);
                }
            },
            nullptr);
    // The command line. A 3DS title's arguments are short; --frames is the
    // one the test harness needs.
    // `--frames N` is the deterministic frame budget for a test run: exactly N
    // frames and then the ordinary exit, in whichever frame loop the run is in
    // (platform/run_end_3ds.h). 0 (the default) means "run until asked to stop".
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--frames") == 0 && i + 1 < argc) {
            mdk::runEndSetFrameBudget((uint32_t)strtoul(argv[i + 1], nullptr, 10));
            i++;
        }
    }

    // ---------------------------------------------------------------------
    // R1: the FPSCR's Flush-to-Zero and Default-NaN bits MUST be set before
    // any application float work, and the read-back must prove they stuck.
    //
    // This is the FIRST thing main does, before gfxInitDefault: on failure
    // we return 1 IMMEDIATELY and never enter a cleanup path, because the
    // cleanup path's own arithmetic would then run with an unverified
    // numerical mode.
    //
    // WHY: decay reaches subnormals. MDK's per-frame geometry build, the
    // script VM's arithmetic and the audio mixer's envelopes all multiply
    // and accumulate small values. FZ and DN are the chosen numerical mode.
    // Modern libctru already initialises these bits on supported entry
    // paths, but MAIN-THREAD STATE ALONE IS NOT EVIDENCE OF A WORKER'S
    // STATE, so each worker sets its own (see audio_dsp_3ds.cpp).
    // ---------------------------------------------------------------------
    if (!mdk::vfpSetFzDnMain()) {
        printf("[3ds] FZ/DN could not be set on the main thread; refusing to run.\n");
        return 1;
    }

    // R6: the trig LUT is the ONE trig path on both targets, and an
    // uninitialised table is all zeroes -- every fast* call would return 0.
    // Must run before any camera or geometry trig.
    mdk::mathLutInit();

    // The emergency reserve, first, at the heap's base (heap_probe_3ds.h).
    mdk::heapHoldReserve();
    mdk::log3dsOpen();
    // The main thread's dtoa cache, made at the heap's bottom (heap_probe_3ds.h).
    mdk::heapPrimeFloatFormatting();
    std::set_new_handler(mdk::onHeapExhausted);
    mdk::heapProbe("boot");
    // P6 evidence: the split heap_split.cpp asks for, printed before any
    // level is loaded. `cap` is what the allocator granted main; `lin` is the
    // GPU heap's size before the renderer touches it.
    mdk::log3dsPrintf("main: heap split main=%u linear=%u (avail=%u)", (unsigned)envGetHeapSize(),
                      (unsigned)envGetLinearHeapSize(),
                      (unsigned)(envGetHeapSize() + envGetLinearHeapSize()));
    {
        int version[3] = {0, 0, 0};
        mdk::buildVersion(version);
        mdk::log3dsPrintf("main: MDK 3DS version %d.%d.%d", version[0], version[1], version[2]);
    }
    mdk::log3dsPrintf("main: FZ/DN ok (fpscr=0x%08lx)",
                      (unsigned long)mdk::vfpReadFpscr());

    // NEW 3DS: ask for the 804 MHz clock and the L2 cache (one ptm:sysm call;
    // libctru re-applies it each time the app wakes from HOME or an applet).
    // A .3dsx launch starts at 268 MHz with L2 off, and so does the CIA
    // (cia/mdk.rsf), so nothing gets the fast mode without asking. The Old 3DS
    // is not asked. svcGetSystemTick keeps its 268 MHz rate in either mode, so
    // the frame clock (clock_3ds.h) is unaffected.
    bool isNew3ds = false;
    APT_CheckNew3DS(&isNew3ds);
    if (isNew3ds) {
        osSetSpeedupEnable(true);
    }
    mdk::log3dsPrintf("main: %s 3DS, %s", isNew3ds ? "New" : "Old",
                      isNew3ds ? "804 MHz + L2 requested" : "268 MHz (no speedup to request)");
    // THE TWO-CORE LAYOUT (docs/3DS_ARCHITECTURE.md section 2), the same on both
    // models: core 0 is this thread; core 1 runs the one streaming worker -- the
    // music, every file read the renderer and the menus ask for, and the log's
    // writes. Started before anything is read, stopped before the log closes.
    mdk::streamWorkerStart();

    // The self-updater (updater/mdk_updater.h): brings its worker up and
    // starts one check. Work happens on its thread; a failure anywhere
    // in it leaves the game exactly as it was.
    mdk::updaterInitAndCheck();

    gfxInitDefault();
    // The top screen's parallax barrier. MDK's flat-display stereo modes do
    // not apply to the 3DS; the hardware's own stereoscopic is used
    // instead, and the slider's depth comes from osGet3DSliderState().
    gfxSet3D(true);
    // THE 800PX MODE's hardware gate (issue #1, render_types.h wideMode): the
    // Old 2DS (CFG_MODEL_2DS) has no wide mode -- its panel cannot show the
    // 400x240 wide picture at all -- so the option is hidden there and never
    // tried; every other model (3DS, 3DS XL, New 3DS, New 3DS XL, New 2DS XL)
    // offers it. A CFGU that will not answer hides it too: the same cached
    // boot query (bottomScreenInit) also keeps the shared Old 2DS backlight
    // lit (issue #3). The renderer keeps the answer for its frame boundary
    // (render.h mdk_render_set_wide_available) and the pause menu hides the
    // row with the same fact (level_3ds.cpp).
    const u8 model = mdk::bottomScreenModel();
    const bool wideScreen = mdk::bottomScreenModelKnown() && model != CFG_MODEL_2DS;
    mdk::log3dsPrintf("screen: model %u, 800px mode %s, bottom backlight %s",
                      (unsigned)model, wideScreen ? "offered" : "hidden",
                      mdk::bottomScreenSinglePanel()
                          ? (mdk::bottomScreenModelKnown() ? "stays on (one LCD panel)"
                                                           : "stays on (model unknown)")
                          : "can go dark");
    // MDK draws on the top screen only: the bottom one's backlight goes off
    // while the game shows (platform/bottom_screen_3ds.h). Every gfxExit
    // below is preceded by bottomScreenRestore.
    mdk::bottomScreenOff();

    // The game's data. The RomFS holds the MDK data staged at build time,
    // and the file system seam is what makes the case-insensitive path
    // resolution work against it (AGENTS.md P5).
    const bool romfsOk = mdk::romfsFileSystemInit();
    if (romfsOk) {
        printf("[3ds] romfs mounted\n");
    } else {
        printf("[3ds] romfsInit FAILED -- the game will not find its data\n");
    }

    // The Enhanced Mode toggles (SPEC.md 7.9): persisted on the SD card
    // so they can be flipped between runs (and, when the settings menu
    // lands, live, through mdk_render_set_enhanced_toggles + this same
    // write). A missing file is written with the defaults (all on) so
    // the knobs are discoverable; a file that does not parse keeps the
    // defaults too, and says so in the boot log.
    mdk::EnhancedToggles enhancedToggles;
    mdk::loadConfig3ds(&enhancedToggles);
    // THE CONTROLS (owner, 2026-11-19): sdmc:/3ds/mdk/controls.ini, one line
    // per action (platform/controls_3ds.h has the format and the defaults).
    // Cold, once, here: a missing file is the defaults and is written out once
    // so the owner can edit it; a bad line keeps that action's default and an
    // unknown key is ignored, both logged; the resolved table is one line.
    static mdk::ControlBindings controls = mdk::defaultControlBindings();
    mdk::loadControls3ds(&controls);
    // THE RUN TOGGLE (owner 2026-11-27; input_3ds.h input3dsRun): ZL or SELECT
    // flips it, ZR held inverts it. The session's, like a caps lock: a death, a
    // reload or the next level keeps it as the player left it.
    static mdk::RunState run;

    MdkRenderDesc desc;
    desc.width = 240;
    desc.height = 400;
    desc.surface = nullptr;   // the 3DS owns its own surface
    desc.vsync = true;
    desc.enhanced_look = false;  // the 3DS shows the ORIGINAL look
    desc.enhanced_toggles = enhancedToggles;
    // The stereo pair (config.ini stereo_separation / stereo_convergence, the
    // pause menu's 3D DEPTH / 3D SCREEN DISTANCE), scaled by the 3D STYLE
    // (issue #2): DEEP, the default, moves the glass twice as far back and pushes
    // the eyes to 1.28x the set separation; CLASSIC leaves the sliders exact
    // (camera_builder.h). The level loop sets it again every frame (frameStereo)
    // and puts the plain settings back after each. The screens before the first
    // level frame -- the main menu -- draw with this pair, so they get the style
    // too.
    desc.stereo.separation = mdk::stereoStyleSeparation(mdk::g_gameSettings.stereoSeparation,
                                                        enhancedToggles.stereoStyle);
    desc.stereo.convergence = mdk::stereoStyleConvergence(mdk::g_gameSettings.stereoConvergence,
                                                          enhancedToggles.stereoStyle);
    // HARDWARE EVIDENCE (issue #2): the pair the pre-level screens actually draw
    // with, so a guest log names the style before any level has started. Each
    // level says its own `stereo:` line when its first frame settles the pair
    // (level_3ds.cpp).
    mdk::log3dsPrintf("stereo startup: style=%d set=%.2f/%.1f effective=%.2f/%.1f",
                      (int)enhancedToggles.stereoStyle,
                      (double)mdk::g_gameSettings.stereoSeparation,
                      (double)mdk::g_gameSettings.stereoConvergence,
                      (double)desc.stereo.separation, (double)desc.stereo.convergence);

    MdkRenderer renderer = mdk_render_create(&desc);
    if (renderer) {
        // The 800px mode's model gate reaches the renderer (issue #1): the same
        // answer the pause menu gets, so the row and the frame boundary agree.
        mdk_render_set_wide_available(renderer, wideScreen);
    }
    if (!renderer) {
        mdk::log3dsPrintf("renderer creation FAILED");
        mdk::streamWorkerStop();
        mdk::log3dsClose();
        mdk::bottomScreenRestore();
        gfxExit();
        return 1;
    }
    mdk::log3dsPrintf("backend: %s", mdk_render_backend_name(renderer));
    mdk::heapProbe("renderer");

    // ---------------------------------------------------------------------
    // The flow, BEFORE the level: the flow is what decides which level plays
    // (C# Game owns _state.Level and hands it to the Viewer), so the frontend
    // asks it rather than naming a level of its own. It starts at the main menu
    // (package #20a).
    // ---------------------------------------------------------------------
    // THE ENTRY SCREEN (package #20a, the owner un-cut 2026-11-20): the main menu,
    // as the C#'s game starts (Start.Menu).
    mdk::g_toggles = &enhancedToggles;
    mdk::flow::FlowOptions options;
    options.start = mdk::flow::Start::Menu;
    // THE INTRO1A SPLASH at boot (package #20c): the C#'s default (Program.cs:241,
    // no --menu).
    options.splash = true;
    mdk::flow::GameFlow flow(options);
    // THE SAVES (package #19): sdmc:/3ds/mdk/saves, an explicit path (AGENTS.md P5),
    // the C#'s `<user folder>/saves`. LASTGAME goes at start, as the C#'s Game
    // constructor deletes it. Every write is whole-to-temporary-then-rename and every
    // read is size-checked (game/save_games.h): a full or missing card is a logged
    // `false`, never a retry.
    const mdk::flow::SaveGames saves("sdmc:/3ds/mdk/saves");
    saves.remove(mdk::flow::SaveGames::kLastGame);
    flow.setSaves(saves);
    mdk::flow::Screen screen = flow.handle(flow.firstEvent());
    mdk::log3dsPrintf("flow: screen=%d level=%d", (int)screen, (int)flow.state().level);
    if (screen != mdk::flow::Screen::Level && screen != mdk::flow::Screen::Menu &&
        screen != mdk::flow::Screen::Briefing && screen != mdk::flow::Screen::Stream &&
        screen != mdk::flow::Screen::Fall && screen != mdk::flow::Screen::EndMovie) {
        mdk::log3dsPrintf("flow asked for screen %d, which this frontend cannot show; exiting",
                          (int)screen);
        mdk_render_destroy(renderer);
        mdk::romfsFileSystemExit();
        mdk::streamWorkerStop();
        mdk::log3dsClose();
        mdk::bottomScreenRestore();
        gfxExit();
        return 0;
    }

    // The run's frame and step counts and its end: run-scoped, so the frame
    // budget and the log count across every level the run plays.
    uint32_t frame = 0;
    uint32_t steps = 0;
    const char* exitReason = "aptMainLoop returned false";
    mdk::heapProbe("run-start");
    // The menus' screens (menu_screens_3ds.h).
    mdk::FrontScreens3ds front;
    front.renderer = renderer;
    front.flow = &flow;
    front.settings = &mdk::g_gameSettings;
    front.save = mdk::saveConfigNow;
    front.controls = &controls;
    front.toggles = &enhancedToggles;
    front.now = mdk::nowSeconds;
    front.resumePending = &g_resumePending;
    front.frame = &frame;
    // The main menu's Continue and Saved Game page read the saves (package #19).
    front.saves = &saves;
    // The START menu's OPTIONS row opens the C# PauseMenu's options pages
    // (pause_menu.h's openOptions). Static: it outlives the levels, as the menu
    // and its fonts do.
    static mdk::menu::PauseMenu pauseOptions;
    // THE CHEATS (gap package #21): the START menu's CHEATS row opens this page of
    // toggles, because this target has no keyboard for TOOSCARYFORME and no console for
    // god and noclip. The switches are the session's, as the C#'s DevSession holds god
    // and noclip for every level (Viewer.cs:286-288); gore is the settings' own flag,
    // mirrored when the page opens.
    static mdk::CheatsMenu cheatsPage;
    static mdk::CheatsMenu::Switches cheatSwitches;
    // KURT'S SPRITE ARCHIVE (TRAVERSE/TRAVSPRT.BNI, 2.3 MB): the same file for every
    // level -- Kurt's frames, the HUD and the scripts' built-in behaviours all read
    // it -- so it is read once, before the first level, and the session keeps it.
    // Read per level it was the load's largest single block: a level after others
    // had to find 2.3 MB in one piece among what the levels before had left between
    // their data, and the chain harness's cycle 10 (Old 3DS, 2026-12-02, the
    // allocation-map build) ran out of exactly that at level 3's load. Read before
    // any level's data, it is placed among the session's own blocks. Its contents
    // never change after the parse (nothing here adds to it); its decode caches are
    // given back at each level's end (Bni::forgetDecoded).
    static mdk::formats::Bni sprites;
    static bool spritesParsed = false;

    // =====================================================================
    // THE LEVEL LOOP (package 2, the next-level transition). One pass per level:
    // load, play, and -- when the level ends and the flow names another level
    // (GameFlow::skipUnported: the screens this port lacks, skipped the way the
    // C# skips them; the stream, statistics, fall and save prompt are shown) -- tear the level down and go
    // round again. The C#'s Game.Show does the same between two screens: the old
    // screen disposed, every voice stopped, the renderer's scope released
    // (Game.cs:539-547), then the next Viewer built.
    //
    // THE LEVEL ITSELF is runLevel3ds (level_3ds.cpp). THE ORDER OF ITS TEARDOWN is
    // at its level block's end (marked "END OF THE LEVEL"): Kurt's pack read settled, the music, the DSP path (its worker joined
    // and its bank pins given back while the bank lives), the runtime, the pose
    // caches, the arena views; then the block's brace destroys the rest in reverse
    // order of declaration (the passes, the HUD, Kurt's sprite, the bank and its SNI
    // archives, the CMI, the level data, the HD pack); then the renderer's scope
    // releases what the level made through it -- textures, palettes, meshes, newest
    // first, so linear memory goes back in the reverse order it was taken -- and two
    // empty frames give the GPU its completion boundary (C3D_FrameBegin waits for the
    // last queue; the deferred releases are freed there, AGENTS.md P3) BEFORE the
    // next level allocates anything.
    // =====================================================================
    // What a level reads and writes of the session (level_3ds.h).
    mdk::LevelLoop3ds levelLoop{renderer,         flow,           screen,          exitReason,
                                frame,            steps,          isNew3ds,        wideScreen,
                                enhancedToggles,  controls,       run,             saves,
                                pauseOptions,     cheatsPage,     cheatSwitches,   sprites,
                                spritesParsed,    &g_resumePending};
    for (;;) {
    // THE STREAM (package #18b), when the flow shows one: after a level's end (the
    // level-end hook goes round the loop for it, after the level's teardown). Its
    // own renderer scope and the same two
    // empty frames a level's teardown gets; then its Event is handled, the screens
    // this port still lacks are skipped, and the level that follows loads below.
    if (flow.screen() == mdk::flow::Screen::Stream) {
        const MdkScope streamScope = mdk_render_mark(renderer);
        // C# ShowStream's seed: DefaultSeed for a direct stream, else
        // Environment.TickCount -- the console's tick counter.
        const uint32_t clockSeed = (uint32_t)svcGetSystemTick();
        const int32_t streamLevel = flow.state().level;
        int32_t streamEndHealth = flow.streamHealth();
        const char* streamExit = exitReason;
        mdk::flow::Event streamEvent = mdk::flow::Event::Quit;
        {
            const mdk::formats::MdkData streamData =
                mdk::formats::MdkData::find(mdk::formats::fileSystem());
            mdk::Stream3dsFrontend streamFrontend;
            streamFrontend.renderer = renderer;
            streamFrontend.controls = &controls;
            streamFrontend.frame = &frame;
            streamFrontend.resumePending = &g_resumePending;
            streamFrontend.heapProbe = mdk::heapProbe;
            streamFrontend.difficulty = (mdk::Kurt::Difficulty)mdk::g_gameSettings.difficulty;
            streamEvent = mdk::runStream3ds(streamFrontend, streamData, streamLevel,
                                            flow.streamHealth(), flow.streamSeed(clockSeed),
                                            &streamEndHealth, &streamExit);
        }
        mdk_render_release(renderer, streamScope);
        mdk::streamBlankFrames3ds(renderer, frame, 2);
        mdk_render_forget_hd_records(renderer);   // again, if a read held it at the level's end
        mdk::heapProbe("stream-teardown");
        if (streamEvent == mdk::flow::Event::Quit) {
            exitReason = streamExit;
            break;
        }
        // C# AfterStream reads the stream screen's Health before it shows the next.
        flow.setStreamHealth(streamEndHealth);
        screen = flow.handle(streamEvent);
        mdk::log3dsPrintf("flow: the stream after level %d ended (health %d); the flow shows %s",
                          (int)streamLevel, (int)streamEndHealth,
                          mdk::flow::GameFlow::screenName(screen));
        mdk::flow::GameFlow::SkipTrail trail;
        screen = flow.skipUnported(&trail);
        for (int32_t i = 0; i < trail.count; i++) {
            mdk::log3dsPrintf("flow: skipped %s (package #%d not ported)",
                              mdk::flow::GameFlow::screenName(trail.skipped[i]),
                              (int)mdk::flow::GameFlow::screenPackage(trail.skipped[i]));
        }
        if (screen == mdk::flow::Screen::Level) {
            mdk::log3dsPrintf("flow: next level %d at frame %lu, entered at health %d",
                              (int)flow.state().level, (unsigned long)frame,
                              (int)flow.levelHealth());
        } else if (screen == mdk::flow::Screen::Menu || screen == mdk::flow::Screen::Fall ||
                   screen == mdk::flow::Screen::Statistics ||
                   screen == mdk::flow::Screen::SavePrompt) {
            // Kurt died in the Gunter stream: the main menu (package #20a), below. Or
            // the statistics (#20b), then the next level's fall (#17b); or the save
            // prompt after the Gunter stream (C# SavePromptScreen), then LEVEL5: the
            // front screens show them, then the level.
            mdk::log3dsPrintf("flow: the %s follow%s",
                              screen == mdk::flow::Screen::Fall         ? "fall"
                              : screen == mdk::flow::Screen::Statistics ? "statistics"
                              : screen == mdk::flow::Screen::SavePrompt ? "save prompt"
                                                                        : "menu",
                              screen == mdk::flow::Screen::Statistics ? "" : "s");
        } else {
            mdk::log3dsPrintf("flow: %s follows, which this frontend cannot show; exiting",
                              mdk::flow::GameFlow::screenName(screen));
            exitReason = "stream ended";
            break;
        }
    }
    // THE MENU AND THE BRIEFING (package #20a), until the flow names a level.
    bool fromFrontScreens = false;
    if (screen != mdk::flow::Screen::Level) {
        screen = mdk::runFrontScreens3ds(&front);
        if (screen != mdk::flow::Screen::Level) {
            exitReason = front.exitReason;
            break;
        }
        fromFrontScreens = true;
    }
    // The updater is a main-menu feature: no level runs with it up. Its ~4.4 MB
    // of main heap (the 4 MiB socket buffer, its worker's stack) is what the
    // 64 MiB mode -- the CIA on either model, every Old 3DS -- does not have
    // to spare (updater/mdk_updater.h). Idempotent: after the first level it
    // is already gone. A check still running is cancelled (its transfer
    // honours the cancel within about a second).
    mdk::updaterRelease("a level loads");
    mdk_render_forget_hd_records(renderer);   // a no-op once the table is empty
    // The pre-level budget (platform/heap_split_policy.h): what the front
    // screens leave resident is memory every level plays without. Probed after
    // the release, on the path the budget was measured on (the front screens;
    // a level that follows a level directly carries its own state here).
    if (fromFrontScreens) {
        mdk::heapProbe("menus-done");
        // Kurt's sprite archive and the emergency reserve are not counted: they stay
        // by design. The archive: every level
        // needs it (a level that would otherwise read it is not playing without it).
        const uint32_t heapUsed = mdk::heapUsedNow();
        const uint32_t archive =
            (uint32_t)sprites.bytes().capacity() + mdk::heapReserveHeld();
        const uint32_t used = heapUsed > archive ? heapUsed - archive : 0u;
        if (mdk::preLevelHeapOverBudget(used)) {
            mdk::log3dsPrintf("WARNING: main heap holds %u bytes before the level loads (not "
                              "counting Kurt's sprite archive), over the %u-byte budget: "
                              "something stayed resident that every level must now play "
                              "without (heap_split_policy.h)",
                              (unsigned)used, (unsigned)mdk::kPreLevelMainHeapBudgetBytes);
        }
    }
    // Kurt's sprite archive, before the first level (see its declaration): read
    // here, ahead of any level's data, it is placed among the session's own
    // blocks and not left as an island in the middle when that level goes. A
    // failure is the level's to report (Kurt invisible, no HUD, no scripts), and
    // the next level tries again.
    if (!spritesParsed) {
        const mdk::formats::MdkData spriteData =
            mdk::formats::MdkData::find(mdk::formats::fileSystem());
        std::vector<uint8_t> spriteBytes;
        spritesParsed = spriteData.read("TRAVERSE/TRAVSPRT.BNI", &spriteBytes) &&
                        mdk::formats::Bni::parse(&sprites, std::move(spriteBytes));
        mdk::log3dsPrintf("sprites: TRAVSPRT.BNI %s for the session (%u bytes)",
                          spritesParsed ? "read" : "NOT read",
                          (unsigned)sprites.bytes().size());
    }
    // The emergency reserve, held again if the last level gave it back
    // (heap_probe_3ds.h): here, with no level loaded, on every path into one.
    mdk::heapRearmReserve();
    // THE LEVEL (level_3ds.cpp): load, play, tear down; then round the loop for
    // the screen the flow names next, or out of it.
    if (runLevel3ds(levelLoop) == mdk::LevelEnd::Again) {
        continue;
    }
    break;
    }   // END OF THE LEVEL LOOP

    printf("[3ds] exiting after %lu frames\n", (unsigned long)frame);

    mdk::log3dsPrintf("exiting after %lu frames (%u steps): %s", (unsigned long)frame,
                      (unsigned)steps, exitReason);
    aptUnhook(&s_lifecycleCookie);
    // The arenas' GPU objects, the DSP path (its worker joined, its bank pins given
    // back while the bank was alive) and the software sink went with the last level
    // (the level loop's teardown); both closes are no-ops on what is already closed.
    mdk_render_destroy(renderer);
    mdk::audioClose();
    mdk::audioDspClose();
    mdk::romfsFileSystemExit();
    // The updater's worker joins before the services it used go away.
    mdk::updaterShutdownNow();
    // Every service is detached (the renderer's reader, the DSP path): the
    // streaming worker can go, then the log it wrote for.
    mdk::streamWorkerStop();
    // The log is closed BEFORE gfxExit(): libctru's gfxExit() tears the SD
    // card's filesystem down, and a FILE* opened on it cannot be flushed
    // afterwards -- the final line would be silently lost.
    mdk::log3dsClose();
    // The bottom screen lit again for whatever runs next.
    mdk::bottomScreenRestore();
    gfxExit();
    return 0;
}
