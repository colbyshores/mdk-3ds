#pragma once

// ============================================================================
// level_3ds.h -- one level, from its loading screen to its teardown.
//
// main_3ds.cpp owns the session: the platform, the renderer, the game flow, and
// the loop that goes round the screens -- the stream, the front screens (menu,
// statistics, briefing, fall, save prompt), then a level. The level is here:
// its load, its frame loop, and its teardown, as one function. It reaches the
// session's state through LevelLoop3ds, whose members are named as main_3ds.cpp
// names them, so the level's code reads the same in both places.
// ============================================================================

#include <stdint.h>

#include "game/cheats_menu.h"
#include "game/game_flow.h"
#include "game/pause_menu.h"
#include "game/save_games.h"
#include "platform/controls_3ds.h"
#include "platform/input_3ds.h"
#include "render/render.h"
#include "render/render_types.h"

namespace mdk {

namespace formats {
class Bni;
}

// What the session loop does after a level: round again for the screen the
// flow names next (the stream, the menu, the next level), or out to the exit.
enum class LevelEnd { Again, Exit };

// The session's state a level reads and writes (main_3ds.cpp owns all of it).
struct LevelLoop3ds {
    MdkRenderer& renderer;
    flow::GameFlow& flow;
    flow::Screen& screen;          // the flow's screen: the level's end sets the next
    const char*& exitReason;       // why the run ends, when it does
    uint32_t& frame;               // the session's frame and step counters
    uint32_t& steps;
    bool isNew3ds;
    // THE 800PX MODE (issue #1): main_3ds.cpp's CFGU check -- false on the Old
    // 2DS, whose panel has no wide mode. The pause menu hides the row with it.
    bool wideScreen;
    EnhancedToggles& enhancedToggles;
    ControlBindings& controls;
    RunState& run;
    const flow::SaveGames& saves;
    menu::PauseMenu& pauseOptions; // the START menu's pages, kept for the session
    CheatsMenu& cheatsPage;
    CheatsMenu::Switches& cheatSwitches;
    // Kurt's sprite archive (TRAVERSE/TRAVSPRT.BNI): one file for every level, so
    // main() reads it before the first level and the session keeps it.
    formats::Bni& sprites;
    bool& spritesParsed;
    volatile bool* resumePending;  // set by the APT hook (main_3ds.cpp) on a wake
};

} // namespace mdk

// The level: load it, play it, tear it down. Global, as main() is, so the
// level's code finds every name the way it did inside main().
mdk::LevelEnd runLevel3ds(mdk::LevelLoop3ds& loop);
