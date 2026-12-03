#pragma once

// ============================================================================
// heap_probe_3ds.h -- the boot log's memory lines, and the out-of-memory handler.
// ============================================================================

#include <stddef.h>
#include <stdint.h>

namespace mdk {

// One `mem[tag]:` line: the newlib heap (arena, used, free, the run's peak, and
// `big`, the largest single block an allocation could get now) and the GPU
// heap's free bytes. Leaves the heap as it found it (heapLargestFree's probe
// frees what it takes).
void heapProbe(const char* tag);
// The main heap's bytes in use now (mallinfo's uordblks, the probe's `used`).
uint32_t heapUsedNow();
// THE LARGEST BLOCK THE MAIN HEAP CAN HAND OUT NOW, to 4 KiB: free space inside
// the arena (the largest hole, the top chunk) and what sbrk can still grow by.
// `free` alone cannot say this: 25 MB free in a fragmented arena can refuse a
// 2 MB request (CIA 1.0.5, the briefing after level 3, 2026-12-02). Found by a
// bisection of malloc/free pairs under the allocator's own (recursive) lock, so
// no other thread allocates between a trial and its free; ~13 pairs.
uint32_t heapLargestFree();
// The one line a refused allocation leaves in the log: what was asked for, by
// whom, and what the heap could have given. `what` is a short noun phrase.
void heapLogRefusal(const char* what, size_t bytes);
// NEWLIB'S NUMBER-FORMATTING CACHE, MADE NOW (2026-12-02). The first float a
// thread formats (any %f/%g/%e) makes that thread's dtoa cache -- a freelist
// array and Bigints, via _calloc_r -- which then lives as long as the thread.
// Made mid-level it sat in the main heap's middle for the session (the chain
// harness's allocation map: the streaming worker's, from its first `10.0 s`
// line). Called at each float-formatting thread's start (the main thread at
// boot, the streaming worker at its entry), so the cache is made at the heap's
// bottom. Conversions of several sizes, and two with exponents near +-300 for
// dtoa's power-of-5 cache (kept for the thread's life too).
void heapPrimeFloatFormatting();

// THE EMERGENCY RESERVE (2026-12-02). 256 KB of the main heap held from boot (at
// the heap's base) and given back the first time operator new is refused, which
// then tries again before it aborts. Why: the owner's level 8 (CIA, 64 MiB mode)
// ended with the main heap full -- its ending (the arena breaking up, Kurt rising)
// asked 199 KB more and the game aborted to HOME. heapRearmReserve() takes it
// again before each level (main_3ds.cpp), only where it would sit near the base (never as an
// island in the middle of the next level's room).
void heapHoldReserve();
void heapRearmReserve();
// The reserve's bytes while it is held (0 once given back): the pre-level budget
// leaves it out, as it leaves out Kurt's sprite archive.
uint32_t heapReserveHeld();
// std::set_new_handler's target (the aligned operator new still reaches it):
// names the exhausted heap in the log, then aborts.
void onHeapExhausted();
// The replaced operator new's failure (heap_probe_3ds.cpp): the same, with the
// size that was refused.
[[noreturn]] void onHeapExhaustedSized(size_t bytes);

} // namespace mdk
