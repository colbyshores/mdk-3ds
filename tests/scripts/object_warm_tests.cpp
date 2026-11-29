// ============================================================================
// object_warm_tests.cpp -- see object_warm_tests.h.
// ============================================================================

#include "object_warm_tests.h"

#include <stdio.h>
#include <strings.h>

#include <set>
#include <string>
#include <utility>
#include <vector>

#include "formats/arena.h"
#include "formats/cmi.h"
#include "formats/mdk_data.h"
#include "formats/model.h"
#include "game/effects_view.h"
#include "game/level_data.h"
#include "game/object_view.h"
#include "render/material_resolver.h"

namespace mdk {
namespace test {

namespace {

int failures = 0;

#define WARM_CHECK(cond)                                                         \
    do {                                                                          \
        if (!(cond)) {                                                            \
            printf("  FAIL line %d: %s\n", __LINE__, #cond);                      \
            failures++;                                                           \
        }                                                                         \
    } while (0)

typedef std::pair<const formats::Texture*, const formats::Palette*> Key;

// What the warm handed over: the keys, and how many calls carried the wrong
// palette (anything but the look's).
struct Recorded {
    std::set<Key> keys;
    const formats::Palette* palette = nullptr;
    int wrongPalette = 0;
    int calls = 0;
};

void record(void* user, const Surface& surface, const formats::Palette* palette) {
    Recorded* recorded = static_cast<Recorded*>(user);
    recorded->calls++;
    if (palette != recorded->palette) {
        recorded->wrongPalette++;
    }
    if (surface.texture != nullptr) {
        recorded->keys.insert(Key(surface.texture, palette));
    }
}

} // namespace

int runObjectWarmTests(const formats::MdkData& data) {
    failures = 0;
    LevelData level;
    WARM_CHECK(LevelData::load(&level, &data, 7));
    std::vector<uint8_t> bytes;
    formats::Cmi cmi;
    const bool cmiRead = data.read("TRAVERSE/LEVEL7/LEVEL7.CMI", &bytes) &&
                         formats::Cmi::parse(&cmi, std::move(bytes));
    WARM_CHECK(cmiRead);
    if (!cmiRead || level.arenas().empty()) {
        return failures;
    }
    const MaterialResolver resolver(&level.dti(), Shading::Lit);
    int batchesChecked = 0;
    int arenasWithOwnModels = 0;
    // A few arenas: the level's first ones (each look's archives differ).
    for (size_t a = 0; a < level.arenas().size() && a < 4; a++) {
        const formats::Arena* arena = level.arenas()[a];
        ObjectLook look;
        look.palette = &level.paletteOf(arena);
        look.archives = level.archivesOf(arena);

        Recorded recorded;
        recorded.palette = look.palette;
        size_t cursor = 0;
        const size_t total = (size_t)arena->modelCount() + cmi.modelOffsets().size();
        size_t calls = 0;
        bool done = false;
        while (!done && calls < total + 1) {
            done = warmObjectStep(*arena, &cmi, look, resolver, record, &recorded, &cursor);
            calls++;
        }
        WARM_CHECK(done);
        WARM_CHECK(calls == total);           // one model a call
        WARM_CHECK(recorded.wrongPalette == 0);
        const int callsAtEnd = recorded.calls;
        WARM_CHECK(warmObjectStep(*arena, &cmi, look, resolver, record, &recorded, &cursor));
        WARM_CHECK(recorded.calls == callsAtEnd);   // a finished arena hands nothing over
        if (arena->modelCount() > 0) {
            arenasWithOwnModels++;
        }

        // The object pass's own layouts: every textured batch's key was handed
        // over. The arena's models, then the global ones (as the scripts find them).
        ObjectView view(resolver);
        for (int32_t m = 0; m < arena->modelCount(); m++) {
            const formats::Model* model = arena->model(arena->modelName(m));
            const ObjectLayout* layout = model ? view.layoutOf(model, look) : nullptr;
            for (size_t b = 0; layout && b < layout->batches.size(); b++) {
                const Surface& surface = layout->batches[b].surface;
                if (surface.texture != nullptr) {
                    WARM_CHECK(recorded.keys.count(Key(surface.texture, look.palette)) == 1);
                    batchesChecked++;
                }
            }
        }
        std::vector<formats::Model> globals(cmi.modelOffsets().size());
        for (size_t g = 0; g < cmi.modelOffsets().size(); g++) {
            if (!cmi.model(cmi.modelOffsets()[g].first, &globals[g])) {
                continue;
            }
            const ObjectLayout* layout = view.layoutOf(&globals[g], look);
            for (size_t b = 0; layout && b < layout->batches.size(); b++) {
                const Surface& surface = layout->batches[b].surface;
                if (surface.texture != nullptr) {
                    WARM_CHECK(recorded.keys.count(Key(surface.texture, look.palette)) == 1);
                    batchesChecked++;
                }
            }
        }
        view.clear();
    }
    // Not vacuous: real batches were compared, own models included.
    WARM_CHECK(batchesChecked > 0);
    WARM_CHECK(arenasWithOwnModels > 0);

    // ObjectView::forgetPalette (game/play_memory.h; docs/TODO.md item 1): one
    // view, the global models laid out through two arenas' looks; forgetting the
    // first look's palette drops exactly its layouts, keeps the other look's (the
    // same model address answers the same layout), and the next ask lays the
    // model out again with the same batches.
    if (level.arenas().size() >= 2) {
        const formats::Arena* first = nullptr;
        const formats::Arena* other = nullptr;
        for (size_t a = 0; a < level.arenas().size() && other == nullptr; a++) {
            const formats::Arena* arena = level.arenas()[a];
            if (first == nullptr) {
                first = arena;
            } else if (&level.paletteOf(arena) != &level.paletteOf(first)) {
                other = arena;
            }
        }
        WARM_CHECK(other != nullptr);
        if (other != nullptr) {
            ObjectLook lookA;
            lookA.palette = &level.paletteOf(first);
            lookA.archives = level.archivesOf(first);
            ObjectLook lookB;
            lookB.palette = &level.paletteOf(other);
            lookB.archives = level.archivesOf(other);
            std::vector<formats::Model> globals(cmi.modelOffsets().size());
            ObjectView view(resolver);
            std::vector<const ObjectLayout*> keptB(globals.size(), nullptr);
            std::vector<size_t> batchesA(globals.size(), 0);
            int laidOut = 0;
            for (size_t g = 0; g < globals.size(); g++) {
                if (!cmi.model(cmi.modelOffsets()[g].first, &globals[g])) {
                    continue;
                }
                const ObjectLayout* a = view.layoutOf(&globals[g], lookA);
                batchesA[g] = a ? a->batches.size() : 0;
                keptB[g] = view.layoutOf(&globals[g], lookB);
                laidOut++;
            }
            const int32_t before = view.layoutCount();
            WARM_CHECK(laidOut > 0 && before == 2 * laidOut);
            const int32_t dropped = view.forgetPalette(lookA.palette);
            WARM_CHECK(dropped == laidOut);
            WARM_CHECK(view.layoutCount() == before - dropped);
            WARM_CHECK(view.forgetPalette(lookA.palette) == 0);   // nothing left to drop
            for (size_t g = 0; g < globals.size(); g++) {
                if (keptB[g] != nullptr) {
                    WARM_CHECK(view.layoutOf(&globals[g], lookB) == keptB[g]);   // untouched
                }
                const ObjectLayout* again = globals[g].partList.empty() && batchesA[g] == 0
                                                ? nullptr
                                                : view.layoutOf(&globals[g], lookA);
                WARM_CHECK((again ? again->batches.size() : 0) == batchesA[g]);
            }
        }
    }
    return failures;
}

namespace {

// What the effects warm handed over, by callback: the texture names, and the
// calls that broke the draw's key (a palette but the arena's, or a shading but
// the sprites').
struct EffectsRecorded {
    std::set<std::string> asked;
    std::set<std::string> started;
    const formats::Palette* palette = nullptr;
    int wrongKey = 0;
    int calls = 0;
};

void recordEffect(EffectsRecorded* recorded, std::set<std::string>* into, const Surface& surface,
                  const formats::Palette* palette) {
    recorded->calls++;
    if (palette != recorded->palette || surface.shading != Shading::Sprite ||
        surface.texture == nullptr) {
        recorded->wrongKey++;
        return;
    }
    into->insert(surface.texture->name());
}

void askEffect(void* user, const Surface& surface, const formats::Palette* palette) {
    EffectsRecorded* recorded = static_cast<EffectsRecorded*>(user);
    recordEffect(recorded, &recorded->asked, surface, palette);
}

void startEffect(void* user, const Surface& surface, const formats::Palette* palette) {
    EffectsRecorded* recorded = static_cast<EffectsRecorded*>(user);
    recordEffect(recorded, &recorded->started, surface, palette);
}

bool hasName(const std::set<std::string>& names, const char* name) {
    for (std::set<std::string>::const_iterator it = names.begin(); it != names.end(); ++it) {
        if (strcasecmp(it->c_str(), name) == 0) {
            return true;
        }
    }
    return false;
}

} // namespace

int runEffectsWarmTests(const formats::MdkData& data) {
    failures = 0;
    LevelData level;
    WARM_CHECK(LevelData::load(&level, &data, 7));
    const formats::Arena* arena = level.arenaNamed("DANT_1");
    WARM_CHECK(arena != nullptr);
    if (arena == nullptr) {
        return failures;
    }
    const MaterialResolver resolver(&level.dti(), Shading::Lit);
    EffectsView view(resolver, &level, Shading::Sprite);
    EffectsRecorded recorded;
    recorded.palette = &level.paletteOf(arena);
    int steps = 0;
    while (!view.warmStep(arena->name(), askEffect, startEffect, &recorded) && steps < 100) {
        steps++;
    }
    WARM_CHECK(steps > 0 && steps < 100);
    WARM_CHECK(recorded.wrongKey == 0);
    // The first explosion's drops (frame 650 of the level-7 walk): both are
    // under the make's 32768-texel cut, so only the ask reaches them -- the ask
    // is every sprite's, the start only the large ones'.
    WARM_CHECK(hasName(recorded.asked, "SL_MED"));
    WARM_CHECK(hasName(recorded.asked, "SL_SMA"));
    WARM_CHECK(!hasName(recorded.started, "SL_MED"));
    WARM_CHECK(!hasName(recorded.started, "SL_SMA"));
    for (std::set<std::string>::const_iterator it = recorded.started.begin();
         it != recorded.started.end(); ++it) {
        WARM_CHECK(recorded.asked.count(*it) == 1);
    }
    WARM_CHECK(recorded.asked.size() > recorded.started.size());
    // A finished arena hands nothing more over.
    const int callsAtEnd = recorded.calls;
    WARM_CHECK(view.warmStep(arena->name(), askEffect, startEffect, &recorded));
    WARM_CHECK(recorded.calls == callsAtEnd);
    return failures;
}

} // namespace test
} // namespace mdk
