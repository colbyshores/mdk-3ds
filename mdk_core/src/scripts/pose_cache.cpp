// ============================================================================
// pose_cache.cpp — the shared object-pose caches, and the drop of them.
//
// WHY THIS IS ITS OWN TRANSLATION UNIT. `scripts/pose_cache.h` exists because
// the game layer has to invalidate the pose caches without including the
// scripts layer (see that header). A header alone does not finish that job:
// the definition sat in `scripts/object.cpp`, so every consumer of the free
// function still had to LINK the whole script VM. `game/level_data.cpp` calls
// `forgetPoseCaches()`, so any target that links the level loader also links
// object.cpp — and object.cpp needs `game/frame_blend.cpp` and
// `ScriptRuntime::kTick`, and the runtime needs the BSP, the mixer, Kurt and
// the player. The handle was dependency-free at INCLUDE time and carried the
// entire game at LINK time. That is what broke `make -C tests/formats`: the
// format tests link the level loader, so they inherited a dependency on the
// script VM, and the target did not link for 25 batches.
//
// Living here, the caches need exactly two things: the two formats classes they
// are keyed by, and the MdkObject fields `pose_parts()` reads. A level loader
// now pulls in two parsed-format translation units instead of a game, which is
// the seam the header has always claimed.
//
// The C#'s static MdkObject.RestPoses and MdkObject.Baked, ported as the same
// two maps. The C# drops them in MdkObject.ForgetPoses(); pose_cache.h states
// the moment the drop happens and scripts/object.h states the fields.
// ============================================================================

#include "scripts/pose_cache.h"

#include <stdint.h>

#include <map>
#include <utility>
#include <vector>

#include "formats/model.h"
#include "formats/model_animation.h"
#include "scripts/object.h"

namespace {

typedef std::vector<std::vector<mdk::formats::Vec3f> > ObjectPose;

// The vertex payload of a pose: what the census counts and the trim gives back.
int64_t poseBytes(const ObjectPose& pose) {
    int64_t bytes = (int64_t)(pose.capacity() * sizeof(std::vector<mdk::formats::Vec3f>));
    for (size_t p = 0; p < pose.size(); p++) {
        bytes += (int64_t)(pose[p].capacity() * sizeof(mdk::formats::Vec3f));
    }
    return bytes;
}

int64_t trackBytes(const std::vector<mdk::formats::ModelAnimation::DecodedTrack>& tracks) {
    int64_t bytes = (int64_t)(tracks.capacity() * sizeof(mdk::formats::ModelAnimation::DecodedTrack));
    for (size_t t = 0; t < tracks.size(); t++) {
        bytes += (int64_t)((tracks[t].vertices.capacity() + tracks[t].current.capacity() +
                            tracks[t].base.capacity()) *
                           sizeof(mdk::formats::Vec3f));
    }
    return bytes;
}

// The trim's clock (pose_cache.h): poseCacheTick() advances it, every read
// stamps its entry with it. Starts at 1 so a stamp of 0 never reads as "now".
uint32_t g_tick = 1;
mdk::scripts::PoseCacheStats g_stats;

// One model's rest pose, and when it was last read.
struct RestPose {
    ObjectPose pose;
    uint32_t used = 0;
};

// The C#'s static RestPoses and Baked, shared by every object because a level
// has a handful of models drawn by many of them. std::map, not std::vector:
// pose_parts() hands out a reference into these, and a map's elements do not
// move when later entries are inserted (nor when OTHER entries are erased: the
// trim runs between reads, never during one, and no reader keeps a reference
// past its call). The C# shares the model's own vertex arrays; the port copies
// them once into the cache, which is the same read-only data. Single-threaded:
// the C#'s lock guards its parallel test runner, and the port ticks one world
// at a time.
std::map<const mdk::formats::Model*, RestPose> g_restPoses;

// One (model, animation) pair's bake, BUILT A FRAME AT A TIME. The C# bakes the
// whole animation at its first use; the port decodes each part's track only as
// far as the frames asked for (ModelAnimation::decodeTo, into one buffer per
// part) and makes a frame's part lists only when that frame is first asked for.
// Measured on the Old 3DS (L7 walk, 2026-11-24): the whole bake of XG's
// 101-frame CMI_e028d was 56.5 ms of one step's object motion -- ~2300
// frame-part vectors made, copied twice and freed -- for an object that stood
// in its frame 0 that tick. A frame built alone is the same frame
// (ModelAnimation::bakeFrame is what bake() runs per frame).
//
// THE TRACKS READ THE ANIMATION'S BYTES AFTER THE FIRST ASK, where the whole
// bake read them once. The bytes live as long as the animation (the CMI's for a
// script animation, the parsed arena's for an arena one -- both until the
// level goes), and the caches are dropped with the level (pose_cache.h), so an
// entry never outlives the animation it decodes. A trimmed entry is rebuilt
// from the same bytes.
//
// `frames` is sized once, at frameCount, and never resized, so the reference
// pose_parts() hands out stays valid as later frames are built. The tracks are
// dropped once every frame is built.
struct BakedAnimation {
    std::vector<mdk::formats::ModelAnimation::DecodedTrack> tracks;
    std::vector<ObjectPose> frames;
    std::vector<uint8_t> built;
    int32_t builtCount = 0;
    uint32_t used = 0;
    int32_t parts = 0;        // the model's part count (the trim's cost; the key is never read)
    int64_t frameBytes = 0;   // this pair's share of g_stats.frameBytes
    int64_t trackBytes = 0;   // and of g_stats.trackBytes
};
typedef std::pair<const mdk::formats::Model*, const mdk::formats::ModelAnimation*> BakedKey;
std::map<BakedKey, BakedAnimation> g_baked;
const ObjectPose g_noPose;

// An entry's own bookkeeping: the frame list and the built flags, sized once at
// the animation's frame count. Counted in frameBytes from the entry's making to
// its erase, so a bake shrunk to nothing still weighs something and goes.
int64_t shellBytes(const BakedAnimation& baked) {
    return (int64_t)(baked.frames.capacity() * sizeof(ObjectPose) + baked.built.capacity());
}

void setTrackBytes(BakedAnimation* baked) {
    const int64_t now = trackBytes(baked->tracks);
    g_stats.trackBytes += now - baked->trackBytes;
    baked->trackBytes = now;
}

// The frame `frame` of the pair's bake, clamped into the animation as the C#'s
// index cannot leave it; g_noPose for an animation with no frames.
const ObjectPose& bakedFrame(const mdk::formats::Model* model,
                             const mdk::formats::ModelAnimation* animation, int32_t frame)
{
    const BakedKey key(model, animation);
    std::map<BakedKey, BakedAnimation>::iterator found = g_baked.find(key);
    if (found == g_baked.end()) {
        found = g_baked.emplace(key, BakedAnimation()).first;
        BakedAnimation& made = found->second;
        const int32_t count = animation->frameCount > 0 ? animation->frameCount : 0;
        made.tracks = animation->beginTracks(*model);
        made.frames.resize((size_t)count);
        made.built.assign((size_t)count, 0);
        made.parts = (int32_t)model->partList.size();
        made.frameBytes = shellBytes(made);
        g_stats.frameBytes += made.frameBytes;
        g_stats.bakedPairs++;
        setTrackBytes(&made);
    }
    BakedAnimation& baked = found->second;
    baked.used = g_tick;
    if (baked.frames.empty()) {
        return g_noPose;
    }
    // The C# indexes with AnimationFrame and would throw out of range; the
    // clamp is the same guard ScriptRuntime::poseBounds already uses, and it
    // cannot be reached from a real animation (the frame counter is taken
    // modulo the frame count).
    if (frame < 0) {
        frame = 0;
    }
    if (frame >= static_cast<int32_t>(baked.frames.size())) {
        frame = static_cast<int32_t>(baked.frames.size()) - 1;
    }
    if (baked.built[(size_t)frame] == 0) {
        // A PARTLY EVICTED BAKE (trimPoseCaches shrinks a large least-recently-
        // used bake a few frames a call, its decode buffers first) is read again: its tracks
        // start over from the animation's bytes, and the frames it still holds
        // stay -- they are the same frames a fresh decode makes. (A bake whose
        // model has no parts has no tracks either; beginning them again is free.)
        if (baked.tracks.empty() && baked.parts > 0) {
            baked.tracks = animation->beginTracks(*model);
            setTrackBytes(&baked);
        }
        animation->bakeFrame(*model, &baked.tracks, frame, &baked.frames[(size_t)frame]);
        baked.built[(size_t)frame] = 1;
        baked.builtCount++;
        g_stats.builtFrames++;
        g_stats.framesMade++;
        const int64_t bytes = poseBytes(baked.frames[(size_t)frame]);
        baked.frameBytes += bytes;
        g_stats.frameBytes += bytes;
        if (baked.builtCount == static_cast<int32_t>(baked.frames.size())) {
            std::vector<mdk::formats::ModelAnimation::DecodedTrack>().swap(baked.tracks);
        }
        setTrackBytes(&baked);
    }
    return baked.frames[(size_t)frame];
}

void eraseBaked(std::map<BakedKey, BakedAnimation>::iterator it) {
    g_stats.bakedPairs--;
    g_stats.builtFrames -= it->second.builtCount;
    g_stats.frameBytes -= it->second.frameBytes;
    g_stats.trackBytes -= it->second.trackBytes;
    g_stats.trimmed++;
    g_baked.erase(it);
}

void eraseRest(std::map<const mdk::formats::Model*, RestPose>::iterator it) {
    g_stats.restPoses--;
    g_stats.restBytes -= poseBytes(it->second.pose);
    g_stats.trimmed++;
    g_restPoses.erase(it);
}

// Ticks since `used`, the clock's wrap included (unsigned subtraction).
uint32_t ageOf(uint32_t used) {
    return g_tick - used;
}

// The payload the caches hold: what the cap is measured against.
int64_t heldBytes() {
    return g_stats.restBytes + g_stats.frameBytes + g_stats.trackBytes;
}

} // namespace

const std::vector<std::vector<mdk::formats::Vec3f> >& mdk::scripts::MdkObject::pose_parts() const {
    if (model == nullptr) {
        return g_noPose;
    }
    if (animation == nullptr) {
        std::map<const mdk::formats::Model*, RestPose>::iterator found = g_restPoses.find(model);
        if (found == g_restPoses.end()) {
            found = g_restPoses.emplace(model, RestPose()).first;
            found->second.pose = model->restPose();
            g_stats.restPoses++;
            g_stats.framesMade++;
            g_stats.restBytes += poseBytes(found->second.pose);
        }
        found->second.used = g_tick;
        return found->second.pose;
    }
    return bakedFrame(model, animation, animation_frame);
}

const std::vector<std::vector<mdk::formats::Vec3f> >& mdk::scripts::bakedPose(
    const mdk::formats::Model* model, const mdk::formats::ModelAnimation* animation, int32_t frame) {
    return bakedFrame(model, animation, frame);
}

void mdk::scripts::forgetPoseCaches() {
    g_restPoses.clear();
    g_baked.clear();
    g_stats = PoseCacheStats();
}

void mdk::scripts::poseCacheTick() {
    g_tick++;
    if (g_tick == 0) {
        g_tick = 1;   // 0 is never a stamp's "now" (an entry made before the first tick)
    }
}

namespace {

// Free part of a bake being evicted within `budget` blocks: its decode buffers first,
// then its built frames from the last down. At least one step is taken when
// `mustProgress` (nothing freed yet this call), so a bake whose single frame
// costs more than the whole budget still shrinks. Returns the blocks freed.
int32_t shrinkBaked(BakedAnimation* baked, int32_t budget, bool mustProgress) {
    int32_t freed = 0;
    const int32_t trackCost = (int32_t)baked->tracks.size() * 3 + 1;
    if (!baked->tracks.empty() && (trackCost <= budget || mustProgress)) {
        std::vector<mdk::formats::ModelAnimation::DecodedTrack>().swap(baked->tracks);
        setTrackBytes(baked);
        freed += trackCost;
    }
    const int32_t frameCost = baked->parts + 1;
    for (int32_t f = (int32_t)baked->frames.size() - 1; f >= 0 && baked->builtCount > 0; f--) {
        if (baked->built[(size_t)f] == 0) {
            continue;
        }
        if (freed + frameCost > budget && !(mustProgress && freed == 0)) {
            break;
        }
        const int64_t bytes = poseBytes(baked->frames[(size_t)f]);
        ObjectPose().swap(baked->frames[(size_t)f]);
        baked->built[(size_t)f] = 0;
        baked->builtCount--;
        baked->frameBytes -= bytes;
        g_stats.frameBytes -= bytes;
        g_stats.builtFrames--;
        freed += frameCost;
    }
    return freed;
}

} // namespace

int32_t mdk::scripts::trimPoseCaches(int64_t capBytes, uint32_t inUseTicks, int32_t maxFrees) {
    if (maxFrees <= 0 || inUseTicks == 0) {
        return 0;   // 0 would make an entry read this very tick evictable
    }
    // LEAST RECENTLY USED FIRST, only while the caches hold more than the cap.
    // The budget is in BLOCKS FREED (one per part list, per decode buffer, per
    // entry), because that is what a free costs on the ARM11, and an entry is
    // anything from one rest pose to a 101-frame, 23-part bake (~2,400 blocks).
    // An entry larger than what is left of the budget is SHRUNK instead
    // (shrinkBaked: decode buffers, then frames from the last down) and the call
    // stops; it is still the least recently used next frame, so the next call
    // carries on with it, and erases it once empty. When nothing was freed yet
    // this call, one step is taken whatever its size: a rest pose, one frame, or
    // a bake's decode buffers (3 a part) -- so a call frees at most
    // max(maxFrees, 3 x parts + 1) blocks, never a whole bake.
    //
    // The scan is a walk of both maps per entry evicted, so a call evicts at
    // most kMaxEvictionsPerCall entries (a few thousand node visits with the
    // ~70 entries a level's play holds uncapped), whatever the block budget: the
    // cheap case -- many one-part rest poses -- would otherwise be a scan per
    // two blocks. The loop only runs while the caches are over the cap.
    static const int32_t kMaxEvictionsPerCall = 16;
    int32_t freed = 0;
    int32_t entries = 0;
    int32_t scans = 0;
    while (freed < maxFrees && scans < kMaxEvictionsPerCall && heldBytes() > capBytes) {
        scans++;
        std::map<const mdk::formats::Model*, RestPose>::iterator oldestRest = g_restPoses.end();
        std::map<BakedKey, BakedAnimation>::iterator oldestBaked = g_baked.end();
        uint32_t oldest = 0;
        bool found = false;
        for (std::map<const mdk::formats::Model*, RestPose>::iterator it = g_restPoses.begin();
             it != g_restPoses.end(); ++it) {
            const uint32_t age = ageOf(it->second.used);
            if (!found || age > oldest) {
                found = true;
                oldest = age;
                oldestRest = it;
            }
        }
        for (std::map<BakedKey, BakedAnimation>::iterator it = g_baked.begin(); it != g_baked.end();
             ++it) {
            const uint32_t age = ageOf(it->second.used);
            if (!found || age > oldest) {
                found = true;
                oldest = age;
                oldestBaked = it;
                oldestRest = g_restPoses.end();
            }
        }
        // Everything left is the working set (read within inUseTicks): the
        // caches stay over the cap rather than evict what the next frame
        // draws and rebuild it every frame. The census reports it.
        if (!found || oldest < inUseTicks) {
            g_stats.capBlocked++;
            break;
        }
        if (oldestRest != g_restPoses.end()) {
            const int32_t cost = (int32_t)oldestRest->second.pose.size() + 1;
            if (freed != 0 && freed + cost > maxFrees) {
                break;
            }
            g_stats.blocksFreed += cost;
            eraseRest(oldestRest);
            freed += cost;
            entries++;
            continue;
        }
        BakedAnimation& baked = oldestBaked->second;
        const int32_t eraseCost = 2;
        const int32_t cost = baked.builtCount * (baked.parts + 1) +
                             (baked.tracks.empty() ? 0 : (int32_t)baked.tracks.size() * 3 + 1) +
                             eraseCost;
        if (freed + cost <= maxFrees ||
            (freed == 0 && baked.builtCount == 0 && baked.tracks.empty())) {
            g_stats.blocksFreed += cost;
            eraseBaked(oldestBaked);
            freed += cost;
            entries++;
            continue;
        }
        // Too big for what is left: shrink it, and stop (it stays the least
        // recently used, so the next call resumes on it).
        const int32_t shrunk = shrinkBaked(&baked, maxFrees - freed, freed == 0);
        freed += shrunk;
        g_stats.blocksFreed += shrunk;
        break;
    }
    return entries;
}

int64_t mdk::scripts::poseCacheEntryBytes(const mdk::formats::Model* model,
                                          const mdk::formats::ModelAnimation* animation) {
    if (animation == nullptr) {
        std::map<const mdk::formats::Model*, RestPose>::const_iterator found = g_restPoses.find(model);
        return found == g_restPoses.end() ? -1 : poseBytes(found->second.pose);
    }
    std::map<BakedKey, BakedAnimation>::const_iterator found =
        g_baked.find(BakedKey(model, animation));
    return found == g_baked.end() ? -1 : found->second.frameBytes + found->second.trackBytes;
}

mdk::scripts::PoseCacheStats mdk::scripts::poseCacheStats() {
    return g_stats;
}

mdk::scripts::PoseCacheStats mdk::scripts::poseCacheStatsCounted() {
    PoseCacheStats counted;
    counted.trimmed = g_stats.trimmed;
    counted.framesMade = g_stats.framesMade;
    counted.blocksFreed = g_stats.blocksFreed;
    counted.capBlocked = g_stats.capBlocked;
    for (std::map<const mdk::formats::Model*, RestPose>::const_iterator it = g_restPoses.begin();
         it != g_restPoses.end(); ++it) {
        counted.restPoses++;
        counted.restBytes += poseBytes(it->second.pose);
    }
    for (std::map<BakedKey, BakedAnimation>::const_iterator it = g_baked.begin(); it != g_baked.end();
         ++it) {
        counted.bakedPairs++;
        counted.frameBytes += shellBytes(it->second);
        for (size_t f = 0; f < it->second.frames.size(); f++) {
            if (it->second.built[f] != 0) {
                counted.builtFrames++;
            }
            counted.frameBytes += poseBytes(it->second.frames[f]);
        }
        counted.trackBytes += trackBytes(it->second.tracks);
    }
    return counted;
}

void mdk::scripts::MdkObject::forget_poses() {
    // The C#'s own name for the drop. The caches live in this translation unit,
    // and scripts/pose_cache.h is the handle the game layer (LevelData::load)
    // calls without pulling in the script VM; both names are the same drop.
    forgetPoseCaches();
}
