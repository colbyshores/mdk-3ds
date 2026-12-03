// ============================================================================
// heap_probe_3ds.cpp -- see heap_probe_3ds.h.
// ============================================================================

#include "platform/heap_probe_3ds.h"

#include <3ds.h>
#include <malloc.h>
#include <new>
#include <stdio.h>
#include <stdlib.h>

#include "platform/bottom_screen_3ds.h"
#include "platform/log_3ds.h"

namespace mdk {

namespace {

// PHASE 0 HEAP PROBE (arena streaming). The number that matters is the
// newlib heap's, not the application region's: libctru allocates the whole
// application region at boot (heap_split.cpp explains the split), so
// osGetMemRegionFree(APPLICATION) reads 0 at every point in the run. That is
// a statement about the reservation, not about headroom. mallinfo() reports
// the allocator itself:
//   arena    bytes sbrk'd from the heap reservation so far
//   used     bytes currently handed out (uordblks)
//   free     free space inside that arena (fordblks)
//   big      the largest single block an allocation could get now
//            (heapLargestFree: a hole, the top chunk, or sbrk's headroom)
// `peak` is the run's high-water mark of `used`, which is what an arena
// budget has to fit under. `lin` is the GPU heap's free bytes
// (linearSpaceFree), the other half of the split: a texture allocation fails
// with invisible geometry, not an abort, so it is logged beside the malloc
// numbers on every probe. log3dsPrintf writes through a static FILE buffer,
// not newlib's heap; the `big` bisection frees every block it takes.
static uint32_t g_heapPeak = 0;

// The bisection's resolution: 4 KiB, ~13 trials over a 32 MB heap.
const uint32_t kLargestStep = 4096u;

} // namespace

uint32_t heapLargestFree() {
    // The allocator's lock is recursive (newlib mlock.c over libctru's recursive
    // lock): held across the trials, the streaming worker on core 1 cannot
    // allocate between a trial and its free -- a trial that took the last big
    // block must not be what refuses somebody else's allocation.
    //
    // _malloc_r/_free_r, NOT malloc/free: GCC knows malloc and free as builtins
    // and deletes a malloc whose result is only freed -- at -O2 every trial
    // "succeeded" and `big` read the whole heap (review, 2026-12-02). The
    // reentrant entry points are plain calls it cannot fold away.
    struct _reent* const r = _REENT;
    __malloc_lock(r);
    uint32_t lo = 0;
    uint32_t hi = (uint32_t)envGetHeapSize();
    while (hi - lo > kLargestStep) {
        const uint32_t mid = lo + (hi - lo) / 2u;
        void* trial = _malloc_r(r, mid);
        if (trial) {
            _free_r(r, trial);
            lo = mid;
        } else {
            hi = mid;
        }
    }
    __malloc_unlock(r);
    return lo;
}

void heapProbe(const char* tag) {
    struct mallinfo mi = mallinfo();
    const uint32_t used = (uint32_t)mi.uordblks;
    if (used > g_heapPeak) {
        g_heapPeak = used;
    }
    const uint32_t big = heapLargestFree();
    mdk::log3dsPrintf("mem[%s]: cap=%u arena=%u used=%u free=%u big=%u peak=%u lin=%u",
                      tag, (unsigned)envGetHeapSize(), (unsigned)mi.arena, (unsigned)used,
                      (unsigned)mi.fordblks, (unsigned)big, (unsigned)g_heapPeak,
                      (unsigned)linearSpaceFree());
}

uint32_t heapUsedNow() {
    struct mallinfo mi = mallinfo();
    return (uint32_t)mi.uordblks;
}

void heapPrimeFloatFormatting() {
    char text[160];
    snprintf(text, sizeof(text), "%.1f %.3f %f %g %e %.17g %f", 58.3, 1234.5678, 0.000123,
             1.0e-7, 123456789.123, 3.141592653589793, 25051104.0);
    // And dtoa's power-of-5 cache (pow5mult's _p5s, never freed): only an exponent
    // far from 0 builds it, and 1e+-300 builds the whole chain (review, 2026-12-02).
    snprintf(text, sizeof(text), "%.20e %.20e", 1.0e300, 1.0e-300);
    // Read back, so the conversion is kept.
    volatile char first = text[0];
    (void)first;
}

void heapLogRefusal(const char* what, size_t bytes) {
    struct mallinfo mi = mallinfo();
    mdk::log3dsPrintf("heap: %s REFUSED: %u bytes asked, largest block %u, free %u in an "
                      "arena of %u (cap %u)",
                      what, (unsigned)bytes, (unsigned)heapLargestFree(), (unsigned)mi.fordblks,
                      (unsigned)mi.arena, (unsigned)envGetHeapSize());
}

// With -fno-exceptions libstdc++'s aligned operator new calls this and then
// aborts, so the handler is the only place that can name the allocation that
// ran the heap dry. Without it an OOM is a silent exit with no last line.
void onHeapExhausted() {
    // The run is over: write what is queued first, so the lines below fit.
    mdk::log3dsDrain();
    heapProbe("OOM");
    mdk::log3dsPrintf("FATAL: operator new failed -- the main heap is exhausted");
    mdk::log3dsClose();
    bottomScreenRestore();   // HOME must not inherit a dark bottom screen
    abort();
}

// THE EMERGENCY RESERVE (heap_probe_3ds.h).
extern "C" {
extern char* fake_heap_start;   // newlib's sbrk window (heap_split.cpp)
}

namespace {

const size_t kReserveBytes = 256u * 1024u;
const size_t kReserveBaseWindowBytes = 8u * 1024u * 1024u;
void* volatile g_reserve = nullptr;   // read and written under malloc's lock

} // namespace

void heapHoldReserve() {
    g_reserve = malloc(kReserveBytes);
}

uint32_t heapReserveHeld() {
    __malloc_lock(_REENT);
    const uint32_t held = g_reserve ? (uint32_t)kReserveBytes : 0u;
    __malloc_unlock(_REENT);
    return held;
}

void heapRearmReserve() {
    if (heapReserveHeld()) {
        return;
    }
    void* p = malloc(kReserveBytes);
    const bool refused = p == nullptr;
    if (p && (char*)p - fake_heap_start > (ptrdiff_t)kReserveBaseWindowBytes) {
        free(p);
        p = nullptr;
    }
    __malloc_lock(_REENT);
    if (p && g_reserve) {   // a race already re-armed it: keep one
        __malloc_unlock(_REENT);
        free(p);
        return;
    }
    g_reserve = p;
    __malloc_unlock(_REENT);
    mdk::log3dsPrintf("heap: the emergency reserve %s",
                      p ? "is held again"
                        : (refused ? "was refused; not held for this level"
                                   : "could not be placed near the base; not held for this level"));
}

namespace {

// The reserve given back, under malloc's lock so two threads refused at once give
// it back once. True when there was one to give.
bool releaseReserve() {
    __malloc_lock(_REENT);
    void* p = g_reserve;
    g_reserve = nullptr;
    __malloc_unlock(_REENT);
    if (!p) {
        return false;
    }
    free(p);
    return true;
}

} // namespace

void onHeapExhaustedSized(size_t bytes) {
    mdk::log3dsDrain();
    heapProbe("OOM");
    heapLogRefusal("operator new", bytes);
    mdk::log3dsPrintf("FATAL: operator new failed -- the main heap is exhausted");
    mdk::log3dsClose();
    bottomScreenRestore();   // HOME must not inherit a dark bottom screen
    abort();
}

} // namespace mdk

// THE REPLACED operator new (C++ [replacement.functions]): libstdc++'s own takes
// the same malloc and, on failure, calls the new handler without the size -- so
// the 1.0.5 abort said "exhausted" with 25.7 MB free and could not say what was
// asked for. This one asks malloc and, on failure, logs the size and the largest
// block before it aborts -- after giving back the emergency reserve and trying
// once more (heap_probe_3ds.h). The array form forwards here; libstdc++'s operator
// delete (free) pairs with both. libsupc++'s nothrow forms call this one too --
// std::stable_sort's temporary buffer (texture_archive, arena_scene, end_level)
// is the tree's only user -- so a refused buffer there aborts with this line,
// as it aborted through the new handler before.
void* operator new(std::size_t size) {
    if (size == 0) {
        size = 1;
    }
    void* p = malloc(size);
    if (!p && mdk::releaseReserve()) {
        p = malloc(size);
        mdk::log3dsPrintf("heap: the main heap refused %u bytes; the emergency reserve given "
                          "back (%s)", (unsigned)size, p ? "served" : "still refused");
    }
    if (!p) {
        mdk::onHeapExhaustedSized(size);
    }
    return p;
}

void* operator new[](std::size_t size) {
    return operator new(size);
}
