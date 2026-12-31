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
    // Moves with cia/VERSION (build_cia.sh packs the same numbers
    // into the title version). Bump both, per release.
    out[0] = 1;
    out[1] = 0;
    out[2] = 12;
}

namespace mdk {
namespace {

#ifdef THREEDS_UPDATER
bool g_updaterUp = false;
// Set when the player takes an offered update: the library flips its status
// to Downloading only on its worker's next poll (25 ms), so updaterBusy()
// counts the request itself, closing that window for the menu's lock.
bool g_installAsked = false;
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

namespace {
// The seeded default config (updater_default.cfg beside this file):
// written once, before the library reads it, so the card always has a
// readable config naming the repos. An existing file is the player's
// and is never rewritten here.
void seedDefaultConfig() {
#ifdef THREEDS_UPDATER
    FILE* probe = fopen(kHostInfo.cfg_path, "rb");
    if (probe) {
        fclose(probe);
        return;
    }
    FILE* cfg = fopen(kHostInfo.cfg_path, "wb");
    if (!cfg) {
        return;
    }
    static const char kDefault[] =
        "# MDK updater settings (seeded on first boot; edit by hand)\n"
        "# checked=1 opts in to update checking on boot.\n"
        "checked=1\n"
        "timeout_sec=30\n"
        "# archive.org is primary; GitHub only when it cannot answer.\n"
        "archive_url=https://archive.org/metadata/mdk-3ds\n"
        "archive_download_url=https://archive.org/download/mdk-3ds/mdk.cia\n"
        "github_url=https://api.github.com/repos/colbyshores/mdk-3ds/releases/latest\n"
        "ca_path=sdmc:/3ds/mdk/updater_ca.pem\n"
        "# identity of the installed artifact (set on install).\n"
        "installed_size=0\n"
        "installed_mtime=0\n";
    fwrite(kDefault, 1, sizeof(kDefault) - 1, cfg);
    fclose(cfg);
    log3dsPrintf("updater: seeded default updater.cfg (repos included)");
#endif
}
} // namespace

void buildVersion(int out[3]) {
    updater_host_local_version(out);
}

void updaterInitAndCheck() {
#ifdef THREEDS_UPDATER
    if (g_updaterUp) {
        return;
    }
    seedDefaultConfig();
    if (!updater_init(&kHostInfo)) {
        log3dsPrintf("updater: init refused; update checking off");
        return;
    }
    g_updaterUp = true;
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

void updaterRelease(const char* why) {
#ifdef THREEDS_UPDATER
    if (!g_updaterUp) {
        return;
    }
    const int32_t was = (int32_t)updater_status();
    updater_shutdown();
    g_updaterUp = false;
    g_installAsked = false;
    log3dsPrintf("updater: released (%s; was state %d)", why ? why : "-", (int)was);
#else
    (void)why;
#endif
}

bool updaterBusy() {
#ifdef THREEDS_UPDATER
    if (!g_updaterUp) {
        return false;
    }
    const UpdaterStatus status = updater_status();
    if (status == UpdaterStatus::Downloading || status == UpdaterStatus::Installing ||
        status == UpdaterStatus::ReadyToRelaunch) {
        return true;
    }
    // Taken, not yet picked up by the worker.
    return g_installAsked && status == UpdaterStatus::UpdateAvailable;
#else
    return false;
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
        g_installAsked = true;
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

const char* updaterErrorText() {
#ifdef THREEDS_UPDATER
    static char text[80] = "";
    if (g_updaterUp) {
        UpdaterResult result;
        updater_get_result(&result);
        snprintf(text, sizeof(text), "%s", result.error_text);
        return text;
    }
#endif
    return "";
}

int32_t updaterErrorCode() {
#ifdef THREEDS_UPDATER
    if (g_updaterUp) {
        UpdaterResult result;
        updater_get_result(&result);
        return (int32_t)result.error;
    }
#endif
    return 0;
}

bool updaterRelaunchNow() {
#ifdef THREEDS_UPDATER
    if (g_updaterUp) {
        updater_relaunch();
        return true;
    }
#endif
    return false;
}

} // namespace mdk
