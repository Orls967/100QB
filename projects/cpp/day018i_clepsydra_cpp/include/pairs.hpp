#pragma once

#include "desal.hpp"
#include "registry.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace clepsydra {

inline constexpr std::size_t BITMAP_WORDS = (NUM_ENTITIES * NUM_ENTITIES + 63) / 64;

enum class PairRouteReason : std::uint8_t {
    SharedMain = 0,
    EnergyLink = 1,
    BrineLink = 2,
    ReuseLoop = 3,
    TariffDependency = 4,
    NoProcessRoute = 5
};

struct WorkerScratch {
    std::vector<std::uint64_t> bitmap;
    FederationState fed_state;

    WorkerScratch();
    void clear_bitmap();
    void set_pair(std::size_t i, std::size_t j);
    bool has_pair(std::size_t i, std::size_t j) const;
};

struct AllPairsResult {
    std::size_t expected_pairs = DIRECTED_PAIRS;
    std::size_t observed_pairs = 0;
    std::size_t missing_pairs = 0;
    std::size_t self_pairs = 0;
    double total_flux_index = 0.0;
    std::array<std::size_t, 6> route_counts{};
};

AllPairsResult EvaluateAllPairs(
    const EntitySoA& soa,
    const Registry& reg,
    std::size_t scenario_id,
    WorkerScratch& scratch,
    bool has_hole = false,
    std::size_t hole_i = 0,
    std::size_t hole_j = 0);

} // namespace clepsydra
