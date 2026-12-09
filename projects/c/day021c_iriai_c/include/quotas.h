#ifndef IRIAI_QUOTAS_H
#define IRIAI_QUOTAS_H

#include "forest.h"
#include <stdint.h>

typedef struct {
    int64_t hearth_unmet;
    int64_t commercial_unmet;
    int64_t hearth_wait_accum;
    int64_t permit_wait_accum;
} IriaiQuotaState;

typedef struct {
    int tick;
    uint8_t disruption;
    uint8_t fuel_regime;
    uint8_t capacity;
    uint8_t rule;
    uint8_t policy;
    int placebo_zero;
    int poisson_orders;
    double gamma_proc;
    int is_peak_season;
    int64_t avail_slots;
} IriaiQuotaIn;

typedef struct {
    int64_t requested_fuel;
    int64_t supplied_fuel;
    int64_t deferred_fuel;
    int64_t slots_used_quota;
    double access_gap_ratio;
    double priority_score;
} IriaiQuotaOut;

double iriai_compute_quota_priority(uint8_t rule, const IriaiForestState* st, int tick);
IriaiQuotaOut iriai_allocate_fuelwood_quotas(const IriaiQuotaIn* in, IriaiQuotaState* q, const IriaiForestState* st);

#endif
