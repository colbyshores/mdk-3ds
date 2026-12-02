// menu_screens_3ds.cpp -- see menu_screens_3ds.h. The C#'s Game.Run loop
// (Game.cs:284-364) for the screens the 3DS shows besides the level: the
// elapsed, the presses, the screen's frame, its event handled (Game.Handle), and
// the fall's sound device after it (Game.cs:334-337).

#include "menu_screens_3ds.h"

#include <3ds.h>
#include <stdio.h>
#include <string.h>

#include <memory>
#include <string>
#include <vector>

#include "audio/audio_3ds.h"
#include "audio/audio_dsp_3ds.h"
#include "audio/sound_bank.h"
#include "audio/sound_mixer.h"
#include "fall/fall_screen.h"
#include "formats/bni.h"
#include "formats/file_system.h"
#include "formats/font.h"
#include "formats/fti.h"
#include "formats/mdk_data.h"
#include "formats/palette.h"
#include "game/async_read.h"
#include "game/end_movie.h"
#include "game/font_view.h"
#include "game/input.h"
#include "game/loading_screen.h"
#include "game/main_menu.h"
#include "game/pause_menu.h"
#include "game/save_prompt_screen.h"
#include "game/movie_view.h"
#include "game/viewer_saves.h"
#include "game/screen_view.h"
#include "game/stats_screen.h"
#include "platform/bottom_screen_3ds.h"
#include "platform/controls_3ds.h"
#include "platform/input_3ds.h"
#include "updater/mdk_updater.h"
#include "platform/heap_probe_3ds.h"
#include "platform/log_3ds.h"
#include "platform/run_end_3ds.h"
#include "render/render_c3d_hd_set.h"
#include "render/render_types.h"

namespace mdk {
namespace {

void printLine(void*, const char* line) {
    log3dsPrintf("%s", line);
}

// C# Ui.ApplySettings: applied (the level reads them as it starts) and saved.
void applied(void* user) {
    FrontScreens3ds* front = static_cast<FrontScreens3ds*>(user);
    const bool saved = front->save ? front->save() : false;
    log3dsPrintf("menu: options changed: master=%d music=%d effects=%d filter=%d difficulty=%s "
                 "gore=%d (saved=%d)",
                 (int)front->settings->masterVolume, (int)front->settings->musicVolume,
                 (int)front->settings->effectsVolume, (int)front->settings->musicFilter,
                 GameSettings::difficultyName(front->settings->difficulty),
                 (int)front->settings->gore, (int)saved);
}

// The fall pause menu's options (the C#'s PauseMenu reads and applies the Ui's
// settings, as the main menu's do): saved as the main menu's are, and heard at
// once on the fall's own mixer, as the level pause menu's are on the level's.
struct FallApply {
    FrontScreens3ds* front;
    fall::FallScreen* fall;
};

void fallApplied(void* user) {
    FallApply* self = static_cast<FallApply*>(user);
    applied(self->front);
    self->front->settings->applyAudio(&self->fall->mixer().device());
}

// MDKFONT.FTI's two fonts in SYS_PAL (C# Fonts), its texts, SYS_PAL's bytes, and
// the two archives the screens draw from. On the heap: each Font and FontView is
// ~11 KB, and the main thread's stack is not the place (AGENTS.md section 10).
struct UiAssets {
    formats::Fti fti;
    formats::Font bigFont;
    formats::Font smallFont;
    FontView big;
    FontView small;
    std::vector<uint8_t> systemRgb;
    formats::Bni options;
    formats::Bni stats;
    PalettedImage background;
};

bool loadAssets(MdkRenderer renderer, const formats::MdkData& data, UiAssets* ui) {
    std::vector<uint8_t> bytes;
    std::vector<uint8_t> bigBytes;
    std::vector<uint8_t> smallBytes;
    if (!data.read("MISC/MDKFONT.FTI", &bytes) ||
        !formats::Fti::parse(&ui->fti, std::move(bytes)) ||
        !ui->fti.getBytes("FONTBIG", &bigBytes) || !ui->fti.getBytes("FONTSML", &smallBytes) ||
        !ui->fti.getBytes("SYS_PAL", &ui->systemRgb) ||
        !formats::Font::parse(bigBytes.data(), (int32_t)bigBytes.size(), 6, &ui->bigFont) ||
        !formats::Font::parse(smallBytes.data(), (int32_t)smallBytes.size(), 4, &ui->smallFont)) {
        log3dsPrintf("menu: MDKFONT.FTI's fonts did not load");
        return false;
    }
    const formats::Palette palette =
        formats::Palette::fromRgb(ui->systemRgb.data(), (int32_t)ui->systemRgb.size());
    // C# StatsScreen: `_systemRgb = new byte[768]`, SYS_PAL copied in.
    ui->systemRgb.resize(768, 0);
    const int32_t paletteId = mdk_render_create_palette(renderer, palette.rgba());
    if (paletteId < 0 || !ui->big.load(renderer, ui->bigFont, paletteId, palette.rgba()) ||
        !ui->small.load(renderer, ui->smallFont, paletteId, palette.rgba())) {
        log3dsPrintf("menu: the font atlases did not upload");
        return false;
    }
    std::vector<uint8_t> optionsBytes;
    if (data.read("MISC/OPTIONS.BNI", &optionsBytes) &&
        formats::Bni::parse(&ui->options, std::move(optionsBytes))) {
        if (!loadPalettedImage(renderer, ui->options, "MDKOPT", nullptr, &ui->background)) {
            log3dsPrintf("menu: MDKOPT did not load; the menu draws on black");
        }
    }
    std::vector<uint8_t> statsBytes;
    if (data.read("MISC/STATS.BNI", &statsBytes)) {
        formats::Bni::parse(&ui->stats, std::move(statsBytes));
    }
    return true;
}

// THE LENT FILE READER (game/async_read.h): the renderer's file thread
// (render.h's mdk_render_read_file_async, platform/async_file_reader.h's
// kChannelFile). The main menu reads MDK12.FLC and the slideshow's eight GIFs
// (~632 KB and ~650 KB of files, ~1.7 MiB decoded) through it instead of on the
// main thread in one frame (the owner's rule: no main-thread stalls), and the
// GIFs are decoded there too (1.4-2.1 ms each on the host, so ~70-120 ms each on
// an Old 3DS by the usual 50-60x ratio: one long hitch per slide on the main
// thread even spread one a frame).
bool lentRequest(void* user, int32_t tag, const char* path, AsyncWork work) {
    return mdk_render_read_file_async(static_cast<MdkRenderer>(user), tag, path, work);
}

bool lentPoll(void* user, int32_t tag, uint8_t** bytes, uint32_t* size, bool* ok) {
    return mdk_render_poll_file_read(static_cast<MdkRenderer>(user), tag, bytes, size, ok);
}

void lentCancel(void* user, int32_t tag) {
    mdk_render_cancel_file_read(static_cast<MdkRenderer>(user), tag);
}

} // namespace

// The main menu's view of the saves (package #19): the C#'s SaveGames.In(user)
// behind MainMenu's List/Read/Load.
static menu::MenuSaves menuSavesOf(const flow::SaveGames* saves) {
    menu::MenuSaves hooks;
    if (saves != nullptr) {
        hooks.list = flow::menuListSaves;
        hooks.peek = flow::menuPeekSave;
        hooks.load = flow::menuLoadSave;
        hooks.user = const_cast<flow::SaveGames*>(saves);
    }
    return hooks;
}

flow::Screen runFrontScreens3ds(FrontScreens3ds* front) {
    flow::GameFlow& flow = *front->flow;
    flow::Screen screen = flow.screen();
    const MdkScope scope = mdk_render_mark(front->renderer);
    const formats::MdkData data = formats::MdkData::find(formats::fileSystem());
    std::unique_ptr<UiAssets> ui(new UiAssets());
    if (!data.found() || !loadAssets(front->renderer, data, ui.get())) {
        mdk_render_release(front->renderer, scope);
        front->exitReason = "the menus' assets did not load";
        return flow::Screen::None;
    }

    std::unique_ptr<menu::MainMenu> mainMenu(new menu::MainMenu());
    // THE MAIN MENU'S SONGS (MainMenu::song: MAINSONG, OPTSONG under the options),
    // on the DSP path exactly as a level's music: a bank that knows only the two
    // streamed tracks (romfs:/music/menu, mdk_3ds/music/menu), a mixer whose music
    // voice the VoiceBinder streams on ndsp 23/22, the settings' master and music
    // volumes and the music filter. Opened with the menu screen and closed -- the
    // worker joined, its linear buffers freed -- when the flow leaves it (C#
    // Game.Show's StopAll), so nothing of it is allocated once a level loads.
    std::unique_ptr<audio::SoundBank> menuBank;
    std::unique_ptr<audio::SoundMixer> menuMixer;
    bool menuAudio = false;
    int32_t menuVoice = 0;
    std::string menuSong;
    uint32_t menuStarts = 0;
    auto closeMenuMusic = [&]() {
        if (menuAudio) {
            audioDspClose();
            menuAudio = false;
        }
        menuMixer.reset();
        menuBank.reset();
        menuVoice = 0;
        menuSong.clear();
    };
    auto openMenuMusic = [&]() {
        closeMenuMusic();
        menuBank.reset(new audio::SoundBank());
        const int32_t tracks = audioDspMusicRegisterFolder(menuBank.get(), "romfs:/music/menu");
        menuMixer.reset(new audio::SoundMixer(menuBank.get()));
        menuAudio = tracks > 0 && audioDspOpen();
        menuMixer->device().setSampleMix(false);
        front->settings->applyAudio(&menuMixer->device());
        menuStarts = mainMenu->songStarts() - 1u;   // the song the menu opened with starts
    };
    // One frame of it (the fall's order: mixer, the DSP path, the device). A new
    // song, or the same one started again, stops the old voice and plays the
    // song from its start, looping, at full volume on the music bus (C#
    // `ui.Play(song, Bus.Music)`). The settings are applied every frame: the
    // options' volume and filter changes are heard at once, as in the C#.
    auto menuMusicFrame = [&](float elapsed) {
        if (!menuMixer) {
            return;
        }
        const char* want = mainMenu->song();
        const uint32_t starts = mainMenu->songStarts();
        if (std::string(want ? want : "") != menuSong || starts != menuStarts) {
            if (menuVoice != 0) {
                menuMixer->stopVoice(menuVoice);
            }
            menuVoice = 0;
            menuSong = want ? want : "";
            menuStarts = starts;
            if (want) {
                menuVoice = menuMixer->playMusic(want);
                menuMixer->setVolume(menuVoice, audio::SoundMixer::kFullVolume);
            }
            log3dsPrintf("menu: song %s", want ? want : "none");
        }
        front->settings->applyAudio(&menuMixer->device());
        menuMixer->update(elapsed);
        audioDspFrame(*menuMixer);
        menuMixer->device().update(elapsed);
    };
    // THE STATISTICS AND THE BRIEFING (package #20b): the C#'s StatsScreen, all its
    // pages after a level, the briefing alone for a new game. Its renderer objects
    // (the pages' images, the heads' model) are this function's scope's; its sound
    // device mixes on the ARM11 into audio_3ds.cpp's one ndsp channel (a handful
    // of voices on a screen between levels; the DSP path, audio_dsp_3ds.h, binds
    // a level's SoundMixer and bank, which this screen has neither of), opened
    // with the screen and closed when the flow leaves it.
    std::unique_ptr<StatsScreen> stats(new StatsScreen());
    bool statsOpen = false;
    bool statsAudio = false;
    bool promptOpen = false;
    StatsScreen::Phase statsPhaseProbed = StatsScreen::Phase::None;
    auto closeStats = [&]() {
        if (!statsOpen) {
            return;
        }
        // C# Dispose: every voice stopped; then the sink's channel.
        stats->close();
        if (statsAudio) {
            audioClose();
            statsAudio = false;
        }
        statsOpen = false;
        heapProbe("stats-close");
    };
    auto openStats = [&](flow::Screen shown) {
        closeStats();
        const bool all = shown == flow::Screen::Statistics;
        StatsScreen::Setup setup;
        setup.fti = &ui->fti;
        setup.stats = &ui->stats;
        setup.systemRgb = ui->systemRgb.data();
        setup.state = &flow.state();
        if (front->saves) {
            setup.saves = *front->saves;
        }
        setup.pages = all ? StatsPages::All : StatsPages::Briefing;
        setup.gore = front->settings->gore;
        // The C#'s `new Random()` picks only sounds: the system tick.
        setup.seed = (uint32_t)svcGetSystemTick();
        setup.print.line = printLine;
        stats->open(setup);
        if (all) {
            stats->attach(front->renderer, data);
        }
        audio::SoundDevice& device = stats->device();
        statsAudio = audioOpen();
        device.setSampleMix(true);
        if (statsAudio) {
            device.setSink(audioSink, nullptr);
        }
        front->settings->applyAudio(&device);
        statsOpen = true;
        statsPhaseProbed = stats->phase();   // the open's probe below is its first page's
        heapProbe(all ? "stats-open" : "briefing-open");
        if (all) {
            log3dsPrintf("flow: the statistics after level %d (from %s, heads %d, audio %d)",
                         (int)flow.state().level, StatsScreen::phaseName(stats->phase()),
                         stats->headsView().ready() ? 1 : 0, statsAudio ? 1 : 0);
        } else {
            log3dsPrintf("flow: the briefing of level %d (L%d_MAP)", (int)flow.state().level,
                         (int)(stats->index() + 1));
        }
    };
    // THE FALL (package #17b): made when the flow shows it; closed -- the DSP path
    // first, while the bank it binds lives, then the screen's voices and renderer
    // scope -- when the flow leaves it.
    std::unique_ptr<fall::FallScreen> fall(new fall::FallScreen());
    // START in the fall opens the pause menu, as in a level (upstream 75ec50e2; the
    // original's abort prompt, 0x403cf8): the fall waits under it.
    menu::PauseMenu fallPause;
    FallApply fallApply{front, fall.get()};
    bool fallAudio = false;
    // THE TEXTURE CENSUS (render_c3d_hd_set.h) of the fall: at its open and over
    // its frames, measured, not converted (owner, 2026-11-26).
    MdkTextureCensus fallCensusAtOpen;
    MdkTextureCensus fallCensusAtRun;
    bool fallCensusOpen = false;
    bool fallWasOpen = false;
    auto closeFall = [&]() {
        if (fallAudio) {
            audioDspClose();
            fallAudio = false;
        }
        if (fallCensusOpen) {
            MdkTextureCensus censusAtEnd;
            mdk_render_texture_census(front->renderer, &censusAtEnd);
            mdk_render_log_texture_census("fall run", fallCensusAtRun, censusAtEnd);
            fallCensusOpen = false;
        }
        fall->close(front->renderer);
        // Probed only when a fall was open: closeFall also runs on paths where
        // none was (the flow leaving, the screens' end).
        if (fallWasOpen) {
            fallWasOpen = false;
            heapProbe("fall-close");
        }
    };
    // C# Show for the fall: a new FallScreen and its output. False when its data
    // did not load: the caller skips it the C#'s way.
    auto openFall = [&]() -> bool {
        // The C#'s new FallScreen comes with a new PauseMenu. This one outlives the
        // fall, and its "Main menu" leaves it open with its answer (Menu) still
        // set: kept, the next fall's first frame would take that answer and go
        // straight back to the main menu.
        fallPause = menu::PauseMenu();
        fall::FallViewOptions options;
        options.lean = true;
        options.funnel = true;   // the air funnel (feat/skydive-air-funnel)
        const int32_t seed = (int32_t)(uint32_t)svcGetSystemTick();   // the C#'s `new Random()`
        fall::FallScreen::Print print;
        print.line = printLine;
        std::string why;
        mdk_render_texture_census(front->renderer, &fallCensusAtOpen);
        if (!fall->open(front->renderer, data, ui->fti, ui->bigFont, ui->smallFont, flow.state().level,
                        (Kurt::Difficulty)front->settings->difficulty, seed, options, print, &why)) {
            log3dsPrintf("flow: the fall of level %d did not load (%s)", (int)flow.state().level,
                         why.c_str());
            heapProbe("fall-refused");
            return false;
        }
        audio::SoundDevice& device = fall->mixer().device();
        fallAudio = audioDspOpen();
        device.setSampleMix(false);
        // The fall's effects into the arena now (its bank decoded them at open),
        // so the fall copies none on its frames.
        if (fallAudio) {
            audioDspPlaceEffects(fall->bank());
        }
        front->settings->applyAudio(&device);
        log3dsPrintf("flow: the fall before level %d (seed %d, audio %d)", (int)flow.state().level,
                     (int)seed, fallAudio ? 1 : 0);
        heapProbe("fall-open");
        fallWasOpen = true;
        mdk_render_texture_census(front->renderer, &fallCensusAtRun);
        mdk_render_log_texture_census("fall open", fallCensusAtOpen, fallCensusAtRun);
        fallCensusOpen = true;
        return true;
    };
    // The flow's screen after an event, past a fall that did not load (skipped
    // the C#'s Esc way: FallSim.Skip's carry, then the level).
    auto settle = [&](flow::Screen shown) -> flow::Screen {
        for (int32_t i = 0; i < flow::GameFlow::kMaxSkips && shown == flow::Screen::Fall; i++) {
            if (openFall()) {
                break;
            }
            log3dsPrintf("flow: skipped Fall (it did not load)");
            shown = flow.handle(flow.skipScreen());
        }
        return shown;
    };
    // THE SAVE PROMPT AFTER LEVEL8 (C# SavePromptScreen, game/save_prompt_screen.h):
    // the Gunter stream's AfterStream shows it before LEVEL5. The D-pad chooses, A
    // answers (yes: saved under the offered name, "6" -- there is no keyboard to
    // type another), B says no; then LEVEL5.
    SavePromptScreen savePrompt;
    // Package #20c: the end movies, and the pictures of the splash and the movies
    // (game/movie_view.h). The splash is the GPU cross-fade of its two pictures
    // (no per-frame expansion); a movie frame is one streamed RGB565 upload at a
    // frame boundary, every second one with the MOVIES HALF RATE toggle.
    std::unique_ptr<menu::EndMovie> endMovie;
    MovieView movieView;
    SplashView splashView;
    auto open = [&](flow::Screen shown) {
        if (movieView.uploads > 0) {
            log3dsPrintf("movie: %lu uploads", (unsigned long)movieView.uploads);
        }
        movieView.release(front->renderer);
        splashView.release(front->renderer);
        if (endMovie) {
            endMovie->close();
            endMovie.reset();
        }
        if (shown == flow::Screen::Menu) {
            mainMenu.reset(new menu::MainMenu());
            menu::MenuItems& items = mainMenu->items();
            items.setFonts(&ui->bigFont, &ui->smallFont);
            items.setHost(menu::Host::Console);
            items.setSettings(front->settings, applied, front);
            items.setPrint(printLine, nullptr);
            mainMenu->setMedia(&ui->options, &data);
            // Without a running file thread the menu reads at once, as the C#.
            const bool lent = mdk_render_has_file_reader(front->renderer);
            if (lent) {
                AsyncRead reader;
                reader.request = lentRequest;
                reader.poll = lentPoll;
                reader.cancel = lentCancel;
                reader.user = front->renderer;
                mainMenu->setReader(reader);
            }
            log3dsPrintf("flow: the main menu%s%s",
                         flow.state().splash ? " (the INTRO1A splash first)" : "",
                         lent ? "" : " (no file thread: the video and slides read at once)");
            mainMenu->open(&ui->fti, &flow.state(), menuSavesOf(front->saves), false,
                           menu::MenuPage::Main);
            openMenuMusic();
            splashView.open(front->renderer, mainMenu->splash(), true);
        } else if (shown == flow::Screen::EndMovie) {
            // C# EndMovie: MDKEND.FLC, then MDKBZK.MVE, then the menu. FINISH.BNI's
            // sounds and the MVE's stream voice are not wired (end_movie.h): the
            // GOG data has neither movie, so the menu follows at once.
            endMovie.reset(new menu::EndMovie());
            endMovie->player().setData(&data);
            endMovie->open(menu::EndSounds());
            log3dsPrintf("flow: the end movies (%s)", endMovie->status());
        } else if (shown == flow::Screen::Briefing || shown == flow::Screen::Statistics) {
            openStats(shown);
        } else if (shown == flow::Screen::SavePrompt) {
            savePrompt.open(front->saves ? *front->saves : flow::SaveGames(), flow.state());
            log3dsPrintf("flow: the save prompt before level %d (offering \"%s\")",
                         (int)flow.state().level, savePrompt.prompt()->name().c_str());
        }
    };
    if (screen == flow::Screen::Fall) {
        screen = settle(screen);
        if (screen == flow::Screen::Level) {
            mdk_render_release(front->renderer, scope);
            return screen;
        }
    }
    open(screen);

    double last = front->now();
    bool slidesLoading = false;
    bool relaunchQuit = false;   // updater: quit so the new build starts
    // Every button counts as held on the first frame: the press that left the
    // last screen (A on the START menu's MAIN MENU) must not choose here too.
    u32 prevHeld = 0xFFFFFFFFu;
    front->exitReason = "aptMainLoop returned false";
    flow::Screen result = flow::Screen::None;
    while (aptMainLoop()) {
        const double now = front->now();
        if (*front->resumePending) {
            *front->resumePending = false;
            bottomScreenLight(false);   // back in front: dark again
            last = now;
            log3dsPrintf("lifecycle: woke; frame clock rebased");
        }
        double delta = now - last;
        last = now;
        if (delta < 0.0) delta = 0.0;
        if (delta > 0.25) delta = 0.25;
        const float elapsed = (float)delta;

        // ONE HID scan for the frame (input_3ds.h's trap), its edges.
        Input input;
        // The menus read no stick walk and no swap: the D-pad and the face buttons.
        const u32 held = input3dsPoll(&input, elapsed, *front->controls, false, false);
        const u32 pressed = held & ~prevHeld;
        prevHeld = held;
        menu::Keys keys;
        keys.up = (pressed & KEY_DUP) != 0;
        keys.down = (pressed & KEY_DDOWN) != 0;
        keys.left = (pressed & KEY_DLEFT) != 0;
        keys.right = (pressed & KEY_DRIGHT) != 0;
        keys.accept = (pressed & (KEY_A | KEY_START)) != 0;
        keys.back = (pressed & KEY_B) != 0;
        keys.leftHeld = (held & KEY_DLEFT) != 0;
        keys.rightHeld = (held & KEY_DRIGHT) != 0;
        keys.any = pressed != 0;

        flow::Event next = flow::Event::None;
        const bool halfRate = front->toggles != nullptr && front->toggles->movieHalfRate;
        if (screen == flow::Screen::Fall) {
            // C# FallScreen.Frame: START (the C#'s Esc) opens the pause menu and the
            // fall waits under it (upstream 75ec50e2); otherwise the movement
            // actions, the circle pad and the D-pad steer.
            if (fallPause.open()) {
                next = fallPause.update(keys, elapsed);
                if (!fallPause.open()) {
                    log3dsPrintf("fall: the pause menu closes at %s", fall->status().c_str());
                }
            } else if ((pressed & KEY_START) != 0) {
                // The C# PauseMenu's items over the Ui: its fonts, host, settings
                // and print, as the main menu's (and the level pause menu's) are.
                menu::MenuItems& items = fallPause.items();
                items.setFonts(&ui->bigFont, &ui->smallFont);
                items.setHost(menu::Host::Console);
                items.setSettings(front->settings, fallApplied, &fallApply);
                items.setPrint(printLine, nullptr);
                fallPause.show();
                log3dsPrintf("fall: the pause menu opens at %s", fall->status().c_str());
            } else {
                fall::FallSim::Input steer = fall::FallScreen::steering(input, false);
                const int32_t padX = ((held & (KEY_CPAD_RIGHT | KEY_DRIGHT)) != 0 ? 1 : 0) -
                                     ((held & (KEY_CPAD_LEFT | KEY_DLEFT)) != 0 ? 1 : 0);
                const int32_t padY = ((held & (KEY_CPAD_UP | KEY_DUP)) != 0 ? 1 : 0) -
                                     ((held & (KEY_CPAD_DOWN | KEY_DDOWN)) != 0 ? 1 : 0);
                const int32_t x = steer.steerX + padX;
                const int32_t y = steer.steerY + padY;
                steer.steerX = x > 0 ? 1 : (x < 0 ? -1 : 0);
                steer.steerY = y > 0 ? 1 : (y < 0 ? -1 : 0);
                fall->frame(steer, elapsed);
            }
        } else if (screen == flow::Screen::Menu) {
            // The updater's state transitions land in the log once each:
            // on hardware this is how a silent check is told from a stuck
            // one (updater: state N in mdk.log).
            {
                static mdk::UpdaterState lastLogged = mdk::UpdaterState::Unavailable;
                const mdk::UpdaterState nowState = mdk::updaterState();
                if (nowState != lastLogged) {
                    mdk::log3dsPrintf("updater: state %d", (int)nowState);
                    if (nowState == mdk::UpdaterState::Failed) {
                        mdk::log3dsPrintf("updater: failed: %s (error %d)",
                                          mdk::updaterErrorText(), (int)mdk::updaterErrorCode());
                    }
                    lastLogged = nowState;
                }
                // Settled with nothing to offer: its memory goes back now,
                // not at the level load (updater/mdk_updater.h). An offered
                // update stays up until the player takes it or starts a game.
                if (nowState == mdk::UpdaterState::UpToDate ||
                    nowState == mdk::UpdaterState::Failed ||
                    nowState == mdk::UpdaterState::Cancelled) {
                    mdk::updaterRelease("the check settled");
                }
            }
            // Read before the prompt below: B's cancel flips the state at
            // once, and that same press must not also reach the menu.
            const bool updateBusy = mdk::updaterBusy();
            // The self-updater's prompt (updater/mdk_updater.h): Y takes
            // an offered update, B cancels a download, A relaunches into
            // an installed one. Its work is all on its own thread.
            switch (mdk::updaterState()) {
                case mdk::UpdaterState::UpdateAvailable:
                    if ((pressed & KEY_Y) != 0) {
                        mdk::updaterStartInstall();
                    }
                    break;
                case mdk::UpdaterState::Downloading:
                    if ((pressed & KEY_B) != 0) {
                        mdk::updaterCancel();
                    }
                    break;
                case mdk::UpdaterState::Installing:
                    // No cancel once installation has started (owner):
                    // the title is being overwritten, and stopping
                    // mid-write is exactly what must not happen.
                    break;
                case mdk::UpdaterState::ReadyToRelaunch:
                    if ((pressed & KEY_A) != 0 && mdk::updaterRelaunchNow()) {
                        relaunchQuit = true;   // chainloader set: quit normally (below)
                    }
                    break;
                default:
                    break;
            }
            // No game starts while an update downloads, installs or waits for
            // its restart (owner): the level load releases the updater, which
            // would cancel the download or stop the install mid-write, and once
            // installed A belongs to the restart alone. The menu still runs;
            // only its choices wait. B still cancels a download (above), and
            // that press is the updater's alone. Y taking an update locks the
            // menu in the same frame.
            if (updateBusy || mdk::updaterBusy()) {
                keys.accept = false;
                keys.back = false;
            }
            next = mainMenu->frame(keys, elapsed);
            menuMusicFrame(elapsed);
            movieView.sync(front->renderer, mainMenu->video(), halfRate);
            // The lent reader's slide load, for the log: its start and its end.
            if (mainMenu->slideshow().loading() != slidesLoading) {
                slidesLoading = mainMenu->slideshow().loading();
                log3dsPrintf("menu: slides %s at frame %lu (%d loaded)",
                             slidesLoading ? "loading off the main thread" : "loaded",
                             (unsigned long)*front->frame,
                             (int)mainMenu->slideshow().slideCount());
            }
        } else if (screen == flow::Screen::EndMovie) {
            // C# EndMovie.Frame's Back: B, and START or A as the console's skip.
            next = endMovie->frame(keys.back || keys.accept, elapsed);
            movieView.sync(front->renderer, endMovie->player(), halfRate);
        } else if (screen == flow::Screen::SavePrompt) {
            // C# SavePromptScreen.Frame: the D-pad, A (yes, then save under the
            // offered name) and B (no / give up), as the statistics' prompt.
            flow::SavePrompt::Input prompt;
            prompt.up = keys.up;
            prompt.down = keys.down;
            prompt.left = keys.left;
            prompt.right = keys.right;
            prompt.accept = keys.accept;
            prompt.back = keys.back;
            next = savePrompt.frame(prompt, elapsed);
            if (next != flow::Event::None) {
                // C# SavePrompt.Save's line, or why it closed without one.
                log3dsPrintf("flow: the save prompt closes at frame %lu (%s%s)",
                             (unsigned long)*front->frame,
                             savePrompt.prompt()->saved() ? "saved game " : "no save",
                             savePrompt.prompt()->saved() ? savePrompt.prompt()->name().c_str()
                                                          : "");
            }
        } else {
            // C# StatsScreen.Frame: any button, B (Esc) skips, Fire or Jump held
            // runs it fast. The save prompt between its pages takes the D-pad, A
            // (yes; then save under the offered name, the next level's number --
            // there is no keyboard to type another) and B (no / give up).
            StatsScreen::Keys statsKeys;
            statsKeys.any = keys.any;
            statsKeys.back = keys.back;
            statsKeys.fastHeld = input.isDown(kKeyFire) || input.isDown(kKeyJump);
            statsKeys.prompt.up = keys.up;
            statsKeys.prompt.down = keys.down;
            statsKeys.prompt.left = keys.left;
            statsKeys.prompt.right = keys.right;
            statsKeys.prompt.accept = keys.accept;
            statsKeys.prompt.back = keys.back;
            next = stats->frame(statsKeys, elapsed);
            // A page change makes its picture (the Intermission's, the map's): the
            // heap after it, once a page.
            if (stats->phase() != statsPhaseProbed) {
                statsPhaseProbed = stats->phase();
                char tag[40];
                snprintf(tag, sizeof(tag), "stats %s", StatsScreen::phaseName(statsPhaseProbed));
                heapProbe(tag);
            }
            if ((stats->prompt() != nullptr) != promptOpen) {
                promptOpen = stats->prompt() != nullptr;
                log3dsPrintf("statistics: the save prompt %s at frame %lu",
                             promptOpen ? "opens" : "closes", (unsigned long)*front->frame);
            }
        }

        MdkFrameParams params;
        params.elapsed = elapsed;
        params.frame_index = *front->frame;
        params.clear_colour = screen == flow::Screen::Fall ? fall->backdrop() : 0xFF000000u;
        params.present = true;
        params.screenshot_path = nullptr;
        mdk_render_begin_frame(front->renderer, &params);
        if (screen == flow::Screen::Fall) {
            fall->draw(front->renderer);
            if (fallPause.open()) {
                // C# FallScreen.Paused: the fall as it stopped, the menu over it.
                ScreenView pauseView;
                pauseView.layoutInside(mdk_render_canvas_width(front->renderer), kCanvasHeight);
                mdk_render_canvas_begin(front->renderer);
                fallPause.draw(front->renderer, pauseView, ui->big, ui->small);
                mdk_render_canvas_end(front->renderer);
            }
            mdk_render_end_frame(front->renderer);
            // Game.Run: the device after the screen's frame (the DSP frame between
            // the mixer and the device, voice_binding.h); then FallScreen.Next.
            audio::SoundMixer& mixer = fall->mixer();
            mixer.update(elapsed);
            audioDspFrame(mixer);
            mixer.device().update(elapsed);
            if (next == flow::Event::None) {
                next = fall->next(&flow.state());
            }
        } else {
        ScreenView view;
        view.layoutInside(mdk_render_canvas_width(front->renderer), kCanvasHeight);
        const float canvasWidth = mdk_render_canvas_width(front->renderer);
        if (screen == flow::Screen::SavePrompt) {
            // C# SavePromptScreen.Frame: Layout(Fit.Inside), then SavePrompt.Draw.
            mdk_render_canvas_begin(front->renderer);
            savePrompt.draw(front->renderer, view, ui->big, &ui->fti);
            mdk_render_canvas_end(front->renderer);
        } else if (screen == flow::Screen::Menu || screen == flow::Screen::EndMovie) {
            mdk_render_canvas_begin(front->renderer);
            if (screen == flow::Screen::Menu && mainMenu->splashFrame()) {
                // C# MainMenu.Frame's early return: the splash alone (black once done).
                splashView.draw(front->renderer, mainMenu->splash(), canvasWidth);
            } else if (screen == flow::Screen::Menu) {
                // C#: MDKOPT only while the player has no picture, then the picture,
                // then the items. MDKOPT is the settled picture -- Kurt
                // already on the logo -- so while the FLC's first frame is
                // still being read (pending) it must not show, or the menu
                // opens on the video's last frame before its first
                // (owner, 2026-11-29). A failed play keeps MDKOPT.
                if (!mainMenu->video().playing() && !mainMenu->video().hasStill() &&
                    !mainMenu->video().pending()) {
                    view.image(front->renderer, ui->background.texture, ui->background.palette,
                               ui->background.width, ui->background.height, 0.0f, 0.0f);
                }
                movieView.draw(front->renderer, mainMenu->video(), canvasWidth);
                mainMenu->items().draw(front->renderer, view, ui->big, ui->small);
                // The updater's one line, bottom of the view, only while
                // it has something to say (its states worth showing).
                {
                    char line[96] = {};
                    const mdk::UpdaterState state = mdk::updaterState();
                    if (state == mdk::UpdaterState::Checking) {
                        snprintf(line, sizeof(line), "CHECKING FOR UPDATES...");
                    } else if (state == mdk::UpdaterState::UpdateAvailable) {
                        snprintf(line, sizeof(line), "UPDATE AVAILABLE - PRESS Y TO INSTALL");
                    } else if (state == mdk::UpdaterState::Downloading) {
                        uint64_t done = 0, total = 0;
                        mdk::updaterProgress(&done, &total);
                        if (total > 0) {
                            // No `done * 100 / total`: a 64-bit divide is a runtime
                            // helper on the ARM11 (AGENTS.md R11). The CIA is far under
                            // 4 GB, so the counts go to 32 bits, which convert to float
                            // in hardware (a 64-bit count needs a helper too), and
                            // 100% is only ever shown once the last byte is in.
                            const uint32_t got = (uint32_t)done;
                            const uint32_t all = (uint32_t)total;
                            int percent = 100;
                            if (got < all) {
                                percent = (int)(100.0f * ((float)got / (float)all));
                                percent = percent > 99 ? 99 : percent;
                            }
                            snprintf(line, sizeof(line), "DOWNLOADING UPDATE %d%% - B CANCELS",
                                     percent);
                        } else {
                            snprintf(line, sizeof(line), "DOWNLOADING UPDATE - B CANCELS");
                        }
                    } else if (state == mdk::UpdaterState::Installing) {
                        // The title is being overwritten in place: this
                        // is the one moment power loss can hurt (owner).
                        snprintf(line, sizeof(line),
                                 "INSTALLING UPDATE - DO NOT TURN OFF THE POWER OR REMOVE THE SD CARD");
                    } else if (state == mdk::UpdaterState::ReadyToRelaunch) {
                        snprintf(line, sizeof(line), "UPDATE INSTALLED - PRESS A TO RESTART");
                    } else if (state == mdk::UpdaterState::Failed) {
                        snprintf(line, sizeof(line), "UPDATE FAILED - THE GAME PLAYS ON");
                    }
                    if (line[0] != '\0') {
                        // One uniform scale for every updater line, sized
                        // so the longest of them (the install warning)
                        // fits the view: it overflowed both edges at the
                        // old fixed 1.5 (owner's photo, 2026-11-30).
                        static const char kLongestLine[] =
                            "INSTALLING UPDATE - DO NOT TURN OFF THE POWER OR REMOVE THE SD CARD";
                        const float longest = (float)ui->small.width((const uint8_t*)kLongestLine,
                                                                     (int32_t)strlen(kLongestLine));
                        float lineScale = 560.0f / longest;
                        if (lineScale > 1.5f) lineScale = 1.5f;
                        const int32_t length = (int32_t)strlen(line);
                        const float rawWidth = (float)ui->small.width((const uint8_t*)line, length);
                        view.text(front->renderer, ui->small, (const uint8_t*)line, length,
                                  300.0f - rawWidth * lineScale * 0.5f, 348.0f, lineScale, 1.0f);
                    }
                }
            } else {
                movieView.draw(front->renderer, endMovie->player(), canvasWidth);
            }
            mdk_render_canvas_end(front->renderer);
        } else {
            // C# StatsScreen.Draw: the heads (meshes, queued for both eyes' replay
            // with the camera, lighting and glow state they read set by the screen
            // this frame), then the page on the canvas.
            stats->draw(front->renderer, view, ui->big, ui->small);
        }
        mdk_render_end_frame(front->renderer);
        if (screen == flow::Screen::Statistics || screen == flow::Screen::Briefing) {
            // Game.Run: the audio device after the screen's frame.
            stats->device().update(elapsed);
        }
        }
        (*front->frame)++;
        // The run's own end holds on the front screens too (platform/run_end_3ds.h):
        // a run that died into the main menu ends here, through this function's
        // closes and the caller's ordinary exit.
        if (runEnded3ds(*front->frame, &front->exitReason)) {
            break;
        }
        // A on "PRESS A TO RESTART": the chainloader is set, so quit now through
        // the closes below and the caller's ordinary exit, and the installed
        // version starts. Before the no-event skip: the menu is locked in that
        // state, so the press never makes a menu event of its own (owner,
        // 2026-12-01: it was checked only after one, and A did nothing).
        if (relaunchQuit) {
            front->exitReason = "updater relaunch";
            break;
        }
        if (next == flow::Event::None) {
            continue;
        }
        // C# Game.Handle (Show closes the screen that ends: the fall's output,
        // voices and scope; the statistics' voices and sink), then the screens this
        // port lacks skipped.
        if (screen == flow::Screen::Fall) {
            closeFall();
        } else if (screen == flow::Screen::Menu) {
            closeMenuMusic();
        } else if (screen == flow::Screen::SavePrompt) {
            savePrompt.close();
        } else if (screen != flow::Screen::Menu) {
            closeStats();
        }
        flow::Screen shown = flow.handle(next);
        flow::GameFlow::SkipTrail trail;
        shown = flow.skipUnported(&trail);
        for (int32_t i = 0; i < trail.count; i++) {
            log3dsPrintf("flow: skipped %s (package #%d not ported)",
                         flow::GameFlow::screenName(trail.skipped[i]),
                         (int)flow::GameFlow::screenPackage(trail.skipped[i]));
        }
        shown = settle(shown);
        if (shown == flow::Screen::Fall) {
            screen = shown;
            prevHeld = 0xFFFFFFFFu;
            continue;
        }
        if (shown == flow::Screen::Menu || shown == flow::Screen::Briefing ||
            shown == flow::Screen::Statistics || shown == flow::Screen::EndMovie ||
            shown == flow::Screen::SavePrompt) {
            screen = shown;
            open(screen);
            prevHeld = 0xFFFFFFFFu;
            continue;
        }
        if (shown == flow::Screen::Level) {
            log3dsPrintf("flow: level %d at frame %lu", (int)flow.state().level,
                         (unsigned long)*front->frame);
            result = flow::Screen::Level;
        } else if (shown == flow::Screen::None) {
            front->exitReason = "menu Quit";
        } else {
            log3dsPrintf("flow: %s follows, which this frontend cannot show; exiting",
                         flow::GameFlow::screenName(shown));
            front->exitReason = "the flow asked for a screen this frontend cannot show";
        }
        break;
    }
    closeFall();
    closeStats();
    closeMenuMusic();
    if (endMovie) {
        endMovie->close();
    }
    mdk_render_release(front->renderer, scope);
    return result;
}

// C# Play's LoadingScreen.Show (Game.cs:478-483): the screen loaded and its first
// frame, the bar empty. It stays on the screen through the level's load; the
// caller moves the bar (drawLoadingScreen3ds) and frees it before play.
void showLoadingScreen3ds(MdkRenderer renderer, int32_t level, uint32_t frameIndex,
                          LoadingScreen* loading) {
    const formats::MdkData data = formats::MdkData::find(formats::fileSystem());
    const bool ready = data.found() && loading->load(renderer, data, level);
    drawLoadingScreen3ds(renderer, *loading, 0.0f, frameIndex);
    log3dsPrintf("flow: the loading screen of level %d%s", (int)level,
                 ready ? "" : " (no LOAD_n.LBB: black)");
}

// Without the LBB the frame is black, as the first one was.
void drawLoadingScreen3ds(MdkRenderer renderer, const LoadingScreen& loading, float progress,
                          uint32_t frameIndex) {
    MdkFrameParams params;
    params.elapsed = 0.0f;
    params.frame_index = frameIndex;
    params.clear_colour = 0xFF000000u;
    params.present = true;
    params.screenshot_path = nullptr;
    params.loading = true;
    mdk_render_begin_frame(renderer, &params);
    mdk_render_canvas_begin(renderer);
    loading.draw(renderer, mdk_render_canvas_width(renderer), progress);
    mdk_render_canvas_end(renderer);
    mdk_render_end_frame(renderer);
}

} // namespace mdk
