#ifndef PH_PAIRS_H
#define PH_PAIRS_H

#include "model.h"
#include "pingheng.h"
#include "registry.h"

typedef struct {
    int64_t offered;
    int64_t delivered;
    int64_t stored;
    int64_t rejected;
    int64_t lost;
    int64_t queued;
    int32_t rejection_reason; /* 0=none, 1=emission/gridcode, 2=cost/contract, 3=congestion */
    int64_t emission_total_g;
    int64_t cost_total_cents;
} PhPairOutcome;

typedef struct {
    int32_t d, m, f, k, c, p;
    int32_t demand_mult_q10;
    int32_t vre_mult_q10;
    int32_t hydro_mult_q10;
    int32_t line_cap_mult_q10;
    int32_t fuel_cost_bps;
    int32_t emission_cap_gco2;
    int32_t inertia_floor_bps;
    int32_t variability_bps;
    int32_t nodal_relief_bps;
    int32_t contract_hedge_bps;
    int32_t storage_boost_bps;
    int32_t dr_shave_bps;
    int32_t reserve_bps;
    int32_t interconn_bps;
    int32_t reject_strict_bps;
    int32_t queue_bonus_bps;
    uint64_t scen_seed;
} PhScenarioCtx;

void ph_build_scenario_ctx(const PhModelTables *mt, int32_t scenario_id, double offer_scale,
                           double cost_shift_bps, double cap_scale, PhScenarioCtx *ctx);

void ph_eval_single_pair(const PhEntity *src, const PhEntity *dst, const PhScenarioCtx *ctx,
                         PhPairOutcome *out);

int ph_pairs_bitmap_audit(uint64_t *bitmap, int inject_hole, uint64_t *out_observed,
                          uint64_t *out_missing, uint64_t *out_self);

int ph_pairs_test_entity_sensitivity(const PhRegistry *reg, const PhModelTables *mt, int32_t scenario_id);

#endif /* PH_PAIRS_H */
