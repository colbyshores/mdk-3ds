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

// THE CACHES ARE TRIMMED IN PLAY, not only dropped with the level. The C# keeps
// every pose it ever made for the level, which is a few MB on a 64 MiB machine:
// measured 2026-11-29 (Linux, LEVEL6, one lap of its 13 arenas) 2.5 MB of baked
// frames and decode buffers, none of it freed before the level ends, on a 3DS
// main heap that ran out in that level (docs/TODO.md item 1). Every entry is
// derived data (see above) and no caller holds a reference past the call that
// got it (ObjectView::addObject, ScriptRuntime::poseBounds/partBounds, the
// bullet holes and sniper rounds all read and return), so an entry not asked
// for in a while can go and is rebuilt, frame by frame, if it is asked for
// again.
//
// The clock: poseCacheTick() once per simulation step (the frontends call it
// in their step loops, right after the scripts' update; a paused game ages
// nothing). Every read stamps its entry with the current tick.
// trimPoseCaches(idleTicks, maxFrees) frees entries not read for idleTicks ticks
// or more, walking on from where the last call stopped, until about maxFrees
// heap blocks are freed (one per part list) or 64 entries were looked at. An
// idle bake larger than the budget left is SHRUNK (decode buffers, then frames
// from the last down) and finished on later calls. When nothing was freed yet
// one step is taken whatever its size (a rest pose, a frame, or a bake's decode
// buffers), so a call frees at most max(maxFrees, 3 x parts + 1) blocks. Meant to be called
// every frame with a small budget, never as one big sweep on a doorway frame.
// A trim never touches an entry read in the current tick, and a frontend keeps
// idleTicks >= 2 (game/play_memory.h) so an entry read this frame is kept even
// though a tick fell between its read and the trim. A partly shrunk bake read
// again rebuilds what it lost from the animation's bytes. Returns the entries
// erased whole.
void poseCacheTick();
int32_t trimPoseCaches(uint32_t idleTicks, int32_t maxFrees);

// What the caches hold right now (the memory census: the 3DS logs it at every
// arena change). Bytes are the vertex payload (the vectors' capacity), not the
// allocator's overhead. Kept as running totals: O(1), safe on any frame.
struct PoseCacheStats {
    int32_t restPoses = 0;      // models posed at rest
    int32_t bakedPairs = 0;     // (model, animation) pairs with a bake
    int32_t builtFrames = 0;    // frames built across those pairs
    int64_t restBytes = 0;
    int64_t frameBytes = 0;     // the built frames' part lists
    int64_t trackBytes = 0;     // the decode buffers of pairs not yet fully built
    int32_t trimmed = 0;        // entries trimPoseCaches has freed since the last forget
    int64_t blocksFreed = 0;    // heap blocks the trim has freed, by its own cost measure
    int32_t framesMade = 0;     // frames and rest poses ever built since the last forget
                                // (rebuilds after a trim included: the trim's CPU price)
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
