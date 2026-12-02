// ============================================================================
// bottom_screen_3ds.cpp -- see bottom_screen_3ds.h.
// ============================================================================

#include "platform/bottom_screen_3ds.h"

#include <3ds.h>

#include "platform/log_3ds.h"

namespace mdk {

namespace {
bool g_lcdOpen = false;
} // namespace

bool bottomScreenOff() {
    if (g_lcdOpen) {
        bottomScreenLight(false);
        return true;
    }
    const Result opened = gspLcdInit();
    if (R_FAILED(opened)) {
        log3dsPrintf("screen: gsp::Lcd did not open (0x%08lx); the bottom screen stays lit",
                     (unsigned long)opened);
        return false;
    }
    g_lcdOpen = true;
    const Result off = GSPLCD_PowerOffBacklight(GSPLCD_SCREEN_BOTTOM);
    log3dsPrintf("screen: the bottom screen's backlight %s",
                 R_SUCCEEDED(off) ? "is off" : "did not turn off");
    return R_SUCCEEDED(off);
}

void bottomScreenLight(bool lit) {
    if (!g_lcdOpen) {
        return;
    }
    if (lit) {
        GSPLCD_PowerOnBacklight(GSPLCD_SCREEN_BOTTOM);
    } else {
        GSPLCD_PowerOffBacklight(GSPLCD_SCREEN_BOTTOM);
    }
}

void bottomScreenRestore() {
    if (!g_lcdOpen) {
        return;
    }
    GSPLCD_PowerOnBacklight(GSPLCD_SCREEN_BOTTOM);
    gspLcdExit();
    g_lcdOpen = false;
}

} // namespace mdk
