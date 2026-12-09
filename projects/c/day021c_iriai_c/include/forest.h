#ifndef IRIAI_FOREST_H
#define IRIAI_FOREST_H

#include "registry.h"
#include <stdint.h>

typedef struct {
    int64_t init_wood_unit;
    int64_t max_wood_cap;
    int64_t depot_quota_cap;
    int64_t base_ranger_slot;
} IriaiCapProfile;

typedef struct {
    double cluster_stock[IRIAI_NUM_CLUSTERS];
    int recovery_streak[IRIAI_NUM_CLUSTERS];
} IriaiForestState;

typedef struct {
    int tick;
    uint8_t disruption;
    uint8_t fuel_regime;
    uint8_t regen_regime;
    uint8_t capacity;
    uint8_t policy;
    int placebo_zero;
    int64_t standing_wood;
    int64_t max_wood_cap;
    int64_t supplied_fuel;
    int64_t replant_boost;
    double weather_shock;
    double noise_u;
} IriaiForestIn;

typedef struct {
    int64_t regrown_wood;
    int64_t harvested_wood;
    int64_t poached_lost_wood;
    int64_t new_standing_wood;
    double canopy_depletion;
    double watershed_risk;
    int is_peak_season;
} IriaiForestOut;

IriaiCapProfile iriai_cap_profile(uint8_t cap_level, uint8_t policy, int placebo_zero);
int iriai_disruption_active(uint8_t disr, int tick);
IriaiForestOut iriai_regenerate_and_harvest_wood(const IriaiForestIn* in, IriaiForestState* st);

#endif
