// ============================================================================
// bottom_screen_3ds.cpp -- see bottom_screen_3ds.h.
// ============================================================================

#include "platform/bottom_screen_3ds.h"

#include <3ds.h>

#include "platform/log_3ds.h"

namespace mdk {

namespace {

// Cached CFGU query (bottomScreenInit). Safe default: treat an unanswered
// query as single-panel so the shared Old 2DS panel is never blanked.
bool s_singlePanel = true;
bool s_modelKnown = false;
uint8_t s_model = 0xFF;

// The TRANSIENT gsp::Lcd idiom, ported from the Turok and Perfect Dark 3DS
// ports (both hardware-validated): open the service, issue ONE backlight
// command, close it. The session is NEVER held between calls, and in
// particular never across an APT applet transition -- on HOME/sleep libctru
// releases and reacquires GSP, and a gsp::Lcd session held across that handover
// deadlocks the transition. That was MDK's HOME-button lockup: boot opened the
// service and kept it open for the whole session, then the suspend hook issued
// IPC on the stale session. A no-op is the honest result when gsp::Lcd will not
// open (emulators stub it): the screen stays lit, which is cosmetic.
bool applyBacklight(bool lit) {
    if (R_FAILED(gspLcdInit())) {
        return false;
    }
    const Result result = lit ? GSPLCD_PowerOnBacklight(GSPLCD_SCREEN_BOTTOM)
                              : GSPLCD_PowerOffBacklight(GSPLCD_SCREEN_BOTTOM);
    gspLcdExit();
    return R_SUCCEEDED(result);
}

} // namespace

void bottomScreenInit() {
    s_singlePanel = true;
    s_modelKnown = false;
    s_model = 0xFF;
    if (R_FAILED(cfguInit())) {
        return;
    }
    uint8_t model = 0xFF;
    if (R_SUCCEEDED(CFGU_GetSystemModel(&model))) {
        s_model = model;
        s_modelKnown = true;
        s_singlePanel = (model == CFG_MODEL_2DS);
    }
    cfguExit();
}

bool bottomScreenSinglePanel() { return s_singlePanel; }
bool bottomScreenModelKnown() { return s_modelKnown; }
uint8_t bottomScreenModel() { return s_model; }

bool bottomScreenOff() {
    if (s_singlePanel) {
        log3dsPrintf("screen: the bottom screen's backlight stays on (%s)",
                     s_modelKnown ? "one LCD panel" : "model unknown");
        return false;
    }
    const bool off = applyBacklight(false);
    log3dsPrintf("screen: the bottom screen's backlight %s",
                 off ? "is off" : "stays on (gsp::Lcd did not answer)");
    return off;
}

void bottomScreenLight(bool lit) {
    if (!lit && s_singlePanel) {
        return;   // one panel: the shared backlight must stay lit
    }
    applyBacklight(lit);
}

void bottomScreenRestore() {
    applyBacklight(true);
}

} // namespace mdk
