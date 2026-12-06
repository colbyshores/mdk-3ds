// ============================================================================
// bottom_screen_3ds.cpp -- see bottom_screen_3ds.h.
// ============================================================================

#include "platform/bottom_screen_3ds.h"

#include <3ds.h>

#include "platform/log_3ds.h"

namespace mdk {

namespace {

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

bool bottomScreenOff() {
    const bool off = applyBacklight(false);
    log3dsPrintf("screen: the bottom screen's backlight %s",
                 off ? "is off" : "stays on (gsp::Lcd did not answer)");
    return off;
}

void bottomScreenLight(bool lit) {
    applyBacklight(lit);
}

void bottomScreenRestore() {
    applyBacklight(true);
}

} // namespace mdk
