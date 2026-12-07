#pragma once

#include "registry.hpp"
#include <array>
#include <cstdint>
#include <vector>

namespace komorebi {

inline constexpr uint64_t kExpectedPairs = static_cast<uint64_t>(kNumEntities) * static_cast<uint64_t>(kNumEntities - 1);  // 1039380
inline constexpr size_t kBitmapBits = kNumEntities * kNumEntities;
inline constexpr size_t kBitmapWords = (kBitmapBits + 63) / 64;

struct PairAuditResult {
    uint64_t expected_pairs = kExpectedPairs;
    uint64_t observed_pairs = 0;
    uint64_t missing_pairs = 0;
    uint64_t self_pairs = 0;
    double pair_energy_sum = 0.0;
    uint64_t pair_hash = 0;
    std::array<uint64_t, 6> route_counts{};
};

// Struct-of-Arrays (SoA) pra-alokasi per worker untuk hot-loop nol alokasi
struct PairScratch {
    std::vector<uint64_t> bitmap;
    std::vector<uint8_t> cluster;
    std::vector<uint8_t> domain_code;
    std::vector<double> cap;
    std::vector<double> feeder_kw;
    std::vector<double> tariff_sens;
    std::array<uint8_t, 49> route_lut{};

    static PairScratch FromRegistry(const Registry& reg);
};

PairAuditResult EvaluateAllPairs(
    PairScratch& scratch,
    uint32_t scenario_id,
    double policy_scale,
    bool inject_hole);

}  // namespace komorebi
