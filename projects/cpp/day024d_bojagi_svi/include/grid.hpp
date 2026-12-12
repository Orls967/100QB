#pragma once

#include "atlas.hpp"
#include "calib.hpp"
#include "mc_density.hpp"
#include "ssvi.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace bojagi {

struct FullRunBundle {
    LayerAResult layer_a;
    LayerBResult layer_b;
    CalibSuiteResult calib;
    MCConvResult mc;
    uint64_t layer_c_digest{0};
    uint64_t grid_checksum{0};
    std::vector<SSVISliceSpec> s_free;
    std::vector<SSVISliceSpec> s12;
    std::vector<SSVISliceSpec> s64;
};

// Compute canonical Layer C digest over noiseless + noisy calibrations + MC convergence records.
uint64_t compute_layer_c_digest(const CalibSuiteResult& calib, const MCConvResult& mc) noexcept;

// Run full or small Bojagi bundle (Layers A, B, C) deterministically across workers.
FullRunBundle run_bojagi_bundle(
    bool full_mode,
    uint64_t seed,
    int workers,
    const std::vector<int>* layer_a_block_order = nullptr,
    const std::string& dump_series_path = "");

// Run mini/small bundle and return combined grid_checksum_fnv1a (used for parity 1/2/4/8 and A9).
uint64_t run_mini_checksum(uint64_t seed, int workers, const std::vector<int>* block_order = nullptr);

// Verify worker parity across workers in {1, 2, 4, 8} on mini grid.
bool check_worker_parity_1248(uint64_t seed, uint64_t& hash_out);

}  // namespace bojagi
