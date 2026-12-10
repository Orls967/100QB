#pragma once

#include "cells.hpp"

#include <cstdint>
#include <vector>

namespace utsuroi {

struct GridRunOutput {
    std::vector<CellStats> cells;
    double elapsed_seconds = 0.0;
    uint64_t grid_checksum_fnv1a = 0;
};

GridRunOutput run_grid_parallel(
    const std::vector<CellSpec>& specs,
    uint64_t base_seed,
    int num_workers,
    int a11_cell_id);

uint64_t compute_grid_checksum(const std::vector<CellStats>& cells);

}  // namespace utsuroi
