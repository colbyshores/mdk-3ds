#pragma once

// ============================================================================
// pose_cache.h — dropping the shared object-pose caches.
//
// The C#'s MdkObject.RestPoses and MdkObject.Baked are static caches keyed by
// the Model/ModelAnimation OBJECT (see scripts/object.h's pose_parts()). They
// hold derived data -- rest vertices and baked animation frames -- so dropping
// them is always safe: the next pose is rebuilt from the model. They are only
// unsafe to KEEP across a level change, because a new level's model can land on
// a freed address and inherit the old one's pose.
//
// The C# drops them once per level, in the Viewer's constructor (Viewer.cs:185)
// right after the LevelData is built and before anything is laid out or drawn.
// The C++ calls this from LevelData::load, which is the same moment and covers
// every consumer, including a harness with no viewer at all.
//
// WHY A FREE FUNCTION IN ITS OWN HEADER, when MdkObject::forget_poses() is the
// C#-named API: the game layer must be able to invalidate the caches without
// including the scripts layer (scripts includes game, and a .cpp-level cycle
// would be worse than the two names). forget_poses() calls this; both are the
// same drop.
//
// THE OTHER HALF OF THAT SENTENCE IS A SOURCE FILE. A header only removes the
// INCLUDE; the definition has to leave scripts/object.cpp too, or every caller
// still links the script VM. The caches and both names are therefore defined in
// scripts/pose_cache.cpp, which needs the two formats classes it is keyed by and
// nothing from the runtime. That is not decoration: game/level_data.cpp calls
// this, so a target that links the level loader links whatever this is defined
// in, and while the definition lived in object.cpp that meant the BSP, the
// mixer, Kurt and the player -- which is why `make -C tests/formats` could not
// link at all. See pose_cache.cpp.
// ============================================================================

#include <stdint.h>

#include <vector>

#include "formats/vector_types.h"

namespace mdk {
namespace formats {
class Model;
class ModelAnimation;
} // namespace formats

namespace scripts {

// The C#'s MdkObject.ForgetPoses(): drop every cached rest pose and baked
// animation frame.
void forgetPoseCaches();

// THE CACHES ARE CAPPED IN PLAY, not only dropped with the level. The C# keeps
// every pose it ever made for the level, which is a few MB on a 64 MiB machine:
// measured 2026-11-29 (Linux, LEVEL6, one lap of its 13 arenas) 2.5 MB of baked
// frames and decode buffers, none of it freed before the level ends, on a 3DS
// main heap that ran out in that level (docs/TODO.md item 1). Every entry is
// derived data (see above) and no caller holds a reference past the call that
// got it (ObjectView::addObject, ScriptRuntime::poseBounds/partBounds, the
// bullet holes and sniper rounds all read and return), so any entry can go and
// is rebuilt, frame by frame, if it is asked for again.
//
// THE RULE IS A SIZE CAP, LEAST RECENTLY USED FIRST (the owner, 2026-11-29: an
// idle timer let go of poses that were about to be wanted again; a cap keeps
// everything until memory is actually short). Nothing is freed while the
// caches hold capBytes or less. Over it, trimPoseCaches(capBytes, inUseTicks,
// maxFrees) evicts the entry read longest ago, then the next, until the caches
// are back under the cap or about maxFrees heap blocks are freed (one per part
// list). An entry larger than the budget left is SHRUNK (decode buffers, then
// frames from the last down) and finished on later calls; when nothing was
// freed yet one step is taken whatever its size, so a call frees at most
// max(maxFrees, 3 x parts + 1) blocks, and evicts at most 16 entries (each
// is a scan of the caches). Meant to be called every frame with a small
// budget, never as one big sweep on a doorway frame. inUseTicks 0 is refused.
//
// THE WORKING SET IS NEVER EVICTED: an entry read within inUseTicks is what the
// next frame draws, and evicting it would only rebuild it next frame, every
// frame. If everything left is that recent the caches stay over the cap (the
// census's capBlocked counts it) -- a scene whose live poses alone exceed the
// cap is a budget to raise, not a cache to thrash.
//
// The clock: poseCacheTick() once per simulation step (the frontends call it
// in their step loops, right after the scripts' update; a paused game ages
// nothing). Every read stamps its entry with the current tick. A partly shrunk
// bake read again rebuilds what it lost from the animation's bytes. Returns the
// entries erased whole.
void poseCacheTick();
int32_t trimPoseCaches(int64_t capBytes, uint32_t inUseTicks, int32_t maxFrees);

// The payload one entry holds right now (its frames and decode buffers, or its
// rest pose when `animation` is null); -1 when it is not cached. For the tests.
int64_t poseCacheEntryBytes(const formats::Model* model, const formats::ModelAnimation* animation);

// What the caches hold right now (the memory census: the 3DS logs it at every
// arena change). Bytes are the vertex payload (the vectors' capacity), not the
// allocator's overhead. Kept as running totals: O(1), safe on any frame; the
// cap is measured against restBytes + frameBytes + trackBytes.
struct PoseCacheStats {
    int32_t restPoses = 0;      // models posed at rest
    int32_t bakedPairs = 0;     // (model, animation) pairs with a bake
    int32_t builtFrames = 0;    // frames built across those pairs
    int64_t restBytes = 0;
    int64_t frameBytes = 0;     // the built frames' part lists and each bake's frame table
    int64_t trackBytes = 0;     // the decode buffers of pairs not yet fully built
    int32_t trimmed = 0;        // entries trimPoseCaches has freed since the last forget
    int64_t blocksFreed = 0;    // heap blocks the trim has freed, by its own cost measure
    int32_t framesMade = 0;     // frames and rest poses ever built since the last forget
                                // (rebuilds after a trim included: the trim's CPU price)
    int32_t capBlocked = 0;     // trims (frames) that stopped over the cap because all
                                // that was left was the working set, since the last
                                // forget (the cap is too small for that scene)
};
PoseCacheStats poseCacheStats();
// The same figures counted afresh by walking every entry (the tests' witness
// that the running totals are what the caches hold; `trimmed` is copied).
PoseCacheStats poseCacheStatsCounted();

// Frame `frame` of the model's animation as the shared cache bakes it (what
// MdkObject::pose_parts() hands out; clamped into the animation). For
// MdkObject::frames_at, which draws between two of them (upstream ae746b5d).
const std::vector<std::vector<formats::Vec3f> >& bakedPose(const formats::Model* model,
                                                           const formats::ModelAnimation* animation,
                                                           int32_t frame);

} // namespace scripts
} // namespace mdk
