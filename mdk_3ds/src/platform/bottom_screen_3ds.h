#pragma once

// ============================================================================
// bottom_screen_3ds.h -- the bottom screen's backlight, off while MDK runs.
//
// MDK draws only on the top screen; the bottom one showed black with its
// backlight on for the whole session (owner, 2026-12-02: turn it off). The
// backlight is powered off at boot and on again whenever the game is not the
// one showing: lit at the HOME menu (the APT suspend hook, main_3ds.cpp, on the
// main thread inside aptMainLoop) and dark again where the frame loops take
// the resume flag (main thread, game in front -- the wake hook runs on APT's
// own thread and fires while MDK is suspended too, so it only sets the flag);
// lit at the ordinary exit and in the out-of-memory abort (which may run on
// the streaming worker) -- so neither HOME nor the next title inherits a dark
// screen. Sleep needs nothing: the LCDs go off with it. Each call is cheap IPC
// to gsp::Lcd and a no-op when the service could not be opened.
// ============================================================================

namespace mdk {

// Opens gsp::Lcd and powers the bottom backlight off. False (and the screen
// left as it was) when the service could not be opened.
bool bottomScreenOff();
// The backlight on (`lit`) or off again, once bottomScreenOff succeeded.
void bottomScreenLight(bool lit);
// The backlight on and the service closed (before gfxExit).
void bottomScreenRestore();

} // namespace mdk
