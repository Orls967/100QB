#pragma once

#include "registry.hpp"
#include "types.hpp"
#include <array>
#include <cstdint>

namespace stoa {

struct PairNetwork {
    std::array<int32_t, NUM_ENTITIES> eco_id{};
    std::array<int32_t, NUM_ENTITIES> role_id{};
    std::array<int32_t, NUM_ENTITIES> tier_affinity{};
    std::array<int32_t, NUM_ENTITIES> cap_q10{};
    std::array<int32_t, NUM_ENTITIES> wear_q10{};
    std::array<int32_t, NUM_ENTITIES> rel_q10{};
    std::array<uint8_t, NUM_ECOSYSTEMS * NUM_ECOSYSTEMS> eco_adj{};
    std::array<int32_t, NUM_ECOSYSTEMS * NUM_ECOSYSTEMS> eco_dist{};

    void init_from_registry(const Registry& reg);
};

struct PairScratch {
    std::array<uint64_t, BITMAP_WORDS> bitmap{};
};

AllPairsResult eval_all_pairs(
    const PairNetwork& net,
    PairScratch& scratch,
    const ScenarioParams& params,
    double effective_cap_mult,
    int32_t hole_i,
    int32_t hole_j,
    int32_t sens_toggle_edge);

} // namespace stoa
