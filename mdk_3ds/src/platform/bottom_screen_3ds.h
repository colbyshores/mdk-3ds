#pragma once

// ============================================================================
// bottom_screen_3ds.h -- the bottom screen's backlight, off while MDK runs.
//
// MDK draws only on the top screen; the bottom one showed black with its
// backlight on for the whole session (owner, 2026-12-02: turn it off). The
// backlight is powered off at boot and on again whenever the game is not the
// one showing: lit at the HOME menu / sleep / exit (the APT hook, main_3ds.cpp)
// and dark again where the frame loops take the resume flag (main thread, game
// in front). Lit at the ordinary exit and in the out-of-memory abort too, so
// neither HOME nor the next title inherits a dark screen.
//
// EVERY call uses a TRANSIENT gsp::Lcd session (open, one command, close) and
// never holds the service between calls or across an APT transition. A held
// session deadlocks the HOME handover; this is the Turok / Perfect Dark idiom.
// Each call is cheap IPC, and a no-op when the service could not be opened
// (the cosmetic fallback is a lit screen).
// ============================================================================

#include <stdint.h>

namespace mdk {

// Queries the console model once at boot (CFGU) and caches whether this is
// the original wedge 2DS (CFG_MODEL_2DS): its top and bottom share one LCD
// panel and one backlight, so powering the bottom backlight off blanks the
// whole display. Must run before the first backlight call or APT hook
// registration. A failed query is treated as single-panel so the screen
// stays lit.
void bottomScreenInit();
bool bottomScreenSinglePanel();
bool bottomScreenModelKnown();
uint8_t bottomScreenModel();

// Powers the bottom backlight off. False when gsp::Lcd could not be opened (the
// screen is then left as it was) or when the console is single-panel (the
// screen intentionally stays lit).
bool bottomScreenOff();

// The backlight on (`lit`) or off, in a transient session.
void bottomScreenLight(bool lit);

// The backlight on, for every exit route: called before gfxExit and from the
// OOM abort. Equivalent to bottomScreenLight(true) with the transient idiom.
void bottomScreenRestore();

} // namespace mdk
