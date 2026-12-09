#pragma once
#include "registry.hpp"
#include <cstdint>

namespace allmend {

struct PastureState {
    double cluster_biomass[NUM_CLUSTERS]{};
    double cluster_rest_score[NUM_CLUSTERS]{};
    int recovery_streak[NUM_CLUSTERS]{};
};

struct PastureStepInput {
    int tick;
    uint8_t disruption;
    uint8_t graz_regime;
    uint8_t grow_regime;
    uint8_t capacity;
    uint8_t policy;
    bool placebo_zero;
    int64_t forage_stock;
    int64_t max_forage_cap;
    int64_t admitted_herds;
    int64_t trespass_herds;
    double weather_shock;
    double noise_u;
};

struct PastureStepOutput {
    int64_t regrown_forage;
    int64_t grazed_forage;
    int64_t trampled_lost_forage;
    int64_t new_forage_stock;
    double depletion_ratio;
    bool is_summer;
};

PastureStepOutput GrowAndGrazePasture(const PastureStepInput& in, PastureState& st);

} // namespace allmend
