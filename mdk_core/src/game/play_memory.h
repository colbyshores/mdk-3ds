#pragma once

// ============================================================================
// play_memory.h -- what a level's play gives back as it goes, and the census
// line that says what it holds.
//
// WHY THIS EXISTS (docs/TODO.md item 1). The 3DS CIA runs in the 64 MiB system
// mode, an Old 3DS's budget: a ~33.4 MB main heap. LEVEL6 ran out of it twice on
// the owner's New 3DS (2026-11-28, OLYM_7 and OLYM_8), because the level's play
// only ever ADDED: every arena first seen left its derived data behind until
// the level ended. Measured on Linux (2026-11-29, `--tour` of LEVEL6's 13
// arenas, valgrind massif, first lap): +7.4 MB, of which
//   - 2.5 MB pose caches (scripts/pose_cache.h: baked animation frames and the
//     decode buffers of bakes never finished) -- shared code, the 3DS's too;
//   - 0.35 MB object layouts (game/object_view.h), one per model per arena
//     look -- shared code;
//   - the rest arena meshes and textures (released with their arena already),
//     index pixels read back from the MTO (the Linux build has no orig pack,
//     the 3DS rarely takes that path), effects scratch, the script decoder.
//
// THE RULE: data derived from the level's files, that no one holds a pointer
// to across a frame, is CAPPED: over its budget the least recently used goes
// first, and is rebuilt on demand. Spread over frames with a small budget (no
// release spikes on core 0, AGENTS.md P3/hot-path rules), never as a sweep at a
// door. The object layouts follow their arena's palette out instead (released
// with it: game/object_view.h forgetPalette).
// Script state (objects, arena states, the decoder's instructions, models and
// animations the scripts hold by address) is NOT released: upstream keeps it
// for the level and save/restore depends on it.
// ============================================================================

#include <stdint.h>

namespace mdk {
namespace play_memory {

// The pose caches' size cap (scripts/pose_cache.h): over it, the least recently
// used entries go. 1 MiB: a single arena's working set measured at 0.08-0.90 MB
// on the Old 3DS LEVEL6 tour (census[ARENA], 2026-11-29), against the 2.5 MB a
// lap held uncapped. The owner's choice of rule (2026-11-29): a cap, not an
// idle timer, so nothing is given back until memory is actually short.
static const int64_t kPoseCacheCapBytes = 1024 * 1024;

// The most simulation steps one frame runs: both frontends clamp the pending
// time to this many steps (the C#'s ten-step ceiling; main_3ds.cpp maxPending,
// mdk_linux main.cpp's pending clamp both use it).
static const int32_t kMaxStepsPerFrame = 10;

// Entries read within this many simulation steps are the working set and are
// never evicted, even over the cap. The trim runs once a frame after the steps
// and before the draw, so an entry read in the last frame's draw is as old as
// this frame's steps (at most kMaxStepsPerFrame); one more covers the reads in
// the steps themselves.
static const uint32_t kPoseInUseSteps = (uint32_t)kMaxStepsPerFrame + 1u;
static_assert(kPoseInUseSteps > (uint32_t)kMaxStepsPerFrame,
              "an entry read in the last frame is never evicted");

// The most heap blocks the pose trim frees per frame (scripts/pose_cache.h's
// trimPoseCaches budget; an entry larger than that is shrunk a budget at a
// time). A 3DS free is a few microseconds; 256 is well under a millisecond of
// core 0.
static const int32_t kPoseTrimFreesPerFrame = 256;

} // namespace play_memory
} // namespace mdk
