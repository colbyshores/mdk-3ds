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
// to across a frame, is RELEASED when it has not been used for a while, and
// rebuilt on demand. Spread over frames with a small budget (no release
// spikes on core 0, AGENTS.md P3/hot-path rules), never as a sweep at a door.
// Script state (objects, arena states, the decoder's instructions, models and
// animations the scripts hold by address) is NOT released: upstream keeps it
// for the level and save/restore depends on it.
// ============================================================================

#include <stdint.h>

namespace mdk {
namespace play_memory {

// A pose cache entry not read for this many SIMULATION STEPS is freed: ten
// seconds of play at the 60 Hz step both frontends run (GameFlow::stepFor). The
// clock (poseCacheTick) is advanced once per step in the step loop, so a paused
// game, a strike scene or a menu ages nothing. Long enough that an object
// standing behind a door one is about to open keeps its pose, short enough that
// an arena left behind gives its bakes back before the next one fills up.
static const uint32_t kPoseIdleSteps = 600;
// The frontends tick after each step's reads and trim once a frame, so an entry
// read in this frame's steps is as many ticks old as steps ran since: the span
// must exceed the most steps one frame can run (the catch-up cap, a fraction
// of a second) for "read this frame" to mean "kept". 600 is far above it; the
// assert only keeps it from being set to a handful.
static_assert(kPoseIdleSteps >= 60, "an entry read this frame must survive the frame's trim");

// The most heap blocks the pose trim frees per frame (scripts/pose_cache.h's
// trimPoseCaches budget; an idle bake larger than that is shrunk a budget at a
// time). A 3DS free is a few microseconds; 256 is well under a millisecond of
// core 0, and a lap's 2.5 MB is given back within seconds.
static const int32_t kPoseTrimFreesPerFrame = 256;

} // namespace play_memory
} // namespace mdk
