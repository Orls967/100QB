#pragma once

#include <cstdint>

namespace bojagi {

// Begin counting global heap allocations (operator new / new[]).
void alloc_probe_begin() noexcept;

// Stop counting and return total heap allocations observed since begin().
uint64_t alloc_probe_end() noexcept;

// Returns true when this binary was built with the real operator new hook active.
bool alloc_probe_supported() noexcept;

}  // namespace bojagi
