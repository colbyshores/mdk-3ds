#pragma once

// ============================================================================
// heap_probe_3ds.h -- the boot log's memory lines, and the out-of-memory handler.
// ============================================================================

#include <stdint.h>

namespace mdk {

// One `mem[tag]:` line: the newlib heap (arena, used, free, the run's peak) and
// the GPU heap's free bytes. Allocates nothing.
void heapProbe(const char* tag);
// The main heap's bytes in use now (mallinfo's uordblks, the probe's `used`).
uint32_t heapUsedNow();
// std::set_new_handler's target: names the exhausted heap in the log, then aborts.
void onHeapExhausted();

} // namespace mdk
