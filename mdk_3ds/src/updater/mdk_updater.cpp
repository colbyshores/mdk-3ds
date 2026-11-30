// ============================================================================
// mdk_updater.cpp -- see mdk_updater.h. The host seam the submodule
// library asks for (UpdaterHostInfo + the three hooks), MDK's endpoints,
// and the thin wrappers the frontend calls. Everything but the hooks is
// behind THREEDS_UPDATER, exactly as the library itself is.
// ============================================================================

#include "updater/mdk_updater.h"

#include <stdio.h>

#include "platform/log_3ds.h"
#include "platform/vfp_fpscr.h"

#ifdef THREEDS_UPDATER
#include "3ds_updater/updater.h"
#endif

// ---- the library's host hooks ---------------------------------------------

void updater_host_thread_init(void) {
    // AGENTS.md R1: the worker touches floats (curl/mbedtls); its FPSCR
    // is its own, established here as the first line of the thread.
    mdk::vfpThreadFzDn();
}

void updater_host_log(const char* msg) {
    if (msg) {
        mdk::log3dsPrintf("updater: %s", msg);
    }
}

void updater_host_local_version(int out[3]) {
    // MDK's version triple for the fallback comparison. The archive.org
    // path does not use it (identity by size/mtime); keep it honest.
    out[0] = 1;
    out[1] = 0;
    out[2] = 0;
}

namespace mdk {
namespace {

#ifdef THREEDS_UPDATER
bool g_updaterUp = false;
char g_versionText[24] = "";

const UpdaterHostInfo kHostInfo = {
    "sdmc:/3ds/mdk",                          // cfg_dir
    "sdmc:/3ds/mdk/updater.cfg",              // cfg_path
    "sdmc:/3ds/mdk/updater_ca.pem",           // ca_path
    "sdmc:/3ds/mdk/update_tmp.cia",           // temp_cia_path
    "https://archive.org/metadata/mdk-3ds",   // archive_meta_url
    "https://archive.org/download/mdk-3ds/mdk.cia",  // archive_dl_url
    "mdk.cia",                                // archive_artifact_name
    "https://api.github.com/repos/colbyshores/mdk-3ds/releases/latest",  // github_url
    "User-Agent: MDK-3DS-Updater/1.0 (Nintendo 3DS)",  // user_agent_header
};
#endif

} // namespace

void updaterInitAndCheck() {
#ifdef THREEDS_UPDATER
    if (g_updaterUp) {
        return;
    }
    if (!updater_init(&kHostInfo)) {
        log3dsPrintf("updater: init refused; update checking off");
        return;
    }
    g_updaterUp = true;
    // First boot: enable checking (persisted by the library). A player
    // who opts out edits checked=0 in updater.cfg and it stays off.
    FILE* cfg = fopen(kHostInfo.cfg_path, "rb");
    if (!cfg) {
        updater_set_enabled(1);
    } else {
        fclose(cfg);
    }
    updater_start_check();
    log3dsPrintf("updater: check started (archive.org item mdk-3ds)");
#endif
}

void updaterShutdownNow() {
#ifdef THREEDS_UPDATER
    if (g_updaterUp) {
        updater_shutdown();
        g_updaterUp = false;
    }
#endif
}

UpdaterState updaterState() {
#ifdef THREEDS_UPDATER
    if (!g_updaterUp) {
        return UpdaterState::Unavailable;
    }
    return (UpdaterState)(int32_t)updater_status();
#else
    return UpdaterState::Unavailable;
#endif
}

void updaterStartInstall() {
#ifdef THREEDS_UPDATER
    if (g_updaterUp) {
        UpdaterResult result;
        updater_get_result(&result);
        snprintf(g_versionText, sizeof(g_versionText), "%s", result.version);
        updater_start_install();
    }
#endif
}

void updaterCancel() {
#ifdef THREEDS_UPDATER
    if (g_updaterUp) {
        updater_cancel();
    }
#endif
}

void updaterProgress(uint64_t* done, uint64_t* total) {
#ifdef THREEDS_UPDATER
    if (g_updaterUp) {
        updater_get_progress(done, total);
        return;
    }
#endif
    if (done) *done = 0;
    if (total) *total = 0;
}

const char* updaterVersionText() {
#ifdef THREEDS_UPDATER
    if (g_updaterUp && updater_status() == UpdaterStatus::UpdateAvailable) {
        UpdaterResult result;
        updater_get_result(&result);
        snprintf(g_versionText, sizeof(g_versionText), "%s", result.version);
        return g_versionText;
    }
#endif
    return "";
}

void updaterRelaunchNow() {
#ifdef THREEDS_UPDATER
    if (g_updaterUp) {
        updater_relaunch();
    }
#endif
}

} // namespace mdk
