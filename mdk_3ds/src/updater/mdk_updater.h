#pragma once
// ============================================================================
// mdk_updater.h -- MDK's seam to the 3DS self-updater (the submodule
// mdk_3ds/third_party/3ds-updater, include/3ds_updater).
//
// The updater is compiled only when the build finds 3ds-curl and
// 3ds-mbedtls (the Makefile defines THREEDS_UPDATER); without them every
// function here is inert and the game is unchanged. No network, SD or
// install work happens on the frame path: the library's worker does it,
// the game only reads its published status (its header says so).
//
// Distribution: the CIA lives on archive.org, item `mdk-3ds`, file
// `mdk.cia` (https://archive.org/download/mdk-3ds/mdk.cia); the updater
// takes size/mtime from https://archive.org/metadata/mdk-3ds and only
// prompts when the hosted artifact differs from the one this install
// was built from (the library records that baseline in updater.cfg).
// ============================================================================
#include <stdint.h>

namespace mdk {

// Mirrors of the library's UpdaterStatus values (its header for meaning).
enum class UpdaterState : int32_t {
    Unavailable = -1,
    Idle = 0, Checking, UpToDate, UpdateAvailable, Downloading, Installing, ReadyToRelaunch, Failed,
    Cancelled
};

// Bring the updater up and start one check (both no-ops without the
// portlibs, or when init fails: the game boots regardless). First boot
// enables checking (the library's opt-in is the host's choice; the
// player can turn it off in sdmc:/3ds/mdk/updater.cfg, checked=0).
void updaterInitAndCheck();

// This build's version triple: the one the updater reports, bumped with
// cia/VERSION (the CIA's title version) every release. main_3ds.cpp logs it
// at boot, so a pulled log says which build ran (owner, 2026-12-01).
void buildVersion(int out[3]);
// Join the worker before networking/music teardown. Idempotent.
void updaterShutdownNow();

// Give the updater's memory back to the game: the same teardown as
// updaterShutdownNow (worker joined, soc/AM/curl closed), logged with the
// reason and the state it was in. The updater is a main-menu feature and
// holds ~4.4 MB of the MAIN heap while up (mem[renderer] 0.71 MB before
// it, 5.12 MB with it) -- the 4 MiB socket buffer
// (memalign'd at init, given to socInit) and its 128 KiB worker stack --
// which the 64 MiB mode (the CIA, and every Old 3DS) cannot spare in a
// level: with it resident the owner's CIA ran out of main heap in LEVEL4
// at spawn and in LEVEL7 at CDANT_5 (2026-12-01). Called before every
// level load (main_3ds.cpp) and from the main menu once a check has
// settled with nothing to offer. Idempotent; once released it is not
// brought back this session (one check per boot, as before).
void updaterRelease(const char* why);

// True from the moment an update is taken until the game restarts into it:
// downloading, installing, and ready to relaunch. The menu starts no game in
// any of them (owner, 2026-12-01): a level load releases the updater, which
// would cancel the download or stop an install mid-write, and once installed
// the only way on is A, the restart into the new version. A cancel (B during
// the download) or a failure ends it.
bool updaterBusy();

UpdaterState updaterState();
void updaterStartInstall();
void updaterCancel();
// Progress in bytes (total 0 until known).
void updaterProgress(uint64_t* done, uint64_t* total);
// The remote version text when an update is available ("" otherwise).
const char* updaterVersionText();
// The library's failure detail ("" when not failed): the menu logs it
// once on entering Failed, so a hardware log says WHY, not just that.
const char* updaterErrorText();
// The library's UpdaterError code for the same failure (0 when none):
// distinguishes TLS from HTTP from a short read when the text cannot.
int32_t updaterErrorCode();

// Set the chainloader to this title; returns true when the game
// should now quit normally so the freshly installed build starts.
bool updaterRelaunchNow();

} // namespace mdk
