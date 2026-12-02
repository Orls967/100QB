#include "pairs.h"
#include "rng.h"

#include <stdlib.h>
#include <string.h>

void ph_build_scenario_ctx(const PhModelTables *mt, int32_t scenario_id, double offer_scale,
                           double cost_shift_bps, double cap_scale, PhScenarioCtx *ctx) {
    int d, m, f, k, c, p;
    ph_model_decode_scenario(scenario_id, &d, &m, &f, &k, &c, &p);

    const PhDisruptionProfile *dp = &mt->disruptions[d];
    const PhMixRegime *mr = &mt->mixes[m];
    const PhFuelRegime *fr = &mt->fuels[f];
    const PhGridCapRegime *kr = &mt->caps[k];
    const PhContractRule *cr = &mt->contracts[c];
    const PhPolicySpec *ps = &mt->policies[p];

    ctx->d = d;
    ctx->m = m;
    ctx->f = f;
    ctx->k = k;
    ctx->c = c;
    ctx->p = p;

    double dm = dp->demand_mult * offer_scale * (1.0 - 0.14 * ps->dr_peak_shave);
    ctx->demand_mult_q10 = (int32_t)ph_clamp_i64((int64_t)(dm * 1024.0), 256, 4096);
    ctx->vre_mult_q10 = (int32_t)ph_clamp_i64((int64_t)(dp->vre_mult * 1024.0), 256, 2048);
    ctx->hydro_mult_q10 = (int32_t)ph_clamp_i64((int64_t)(dp->hydro_mult * 1024.0), 256, 2048);

    double lcm = kr->cap_mult * dp->line_cap_mult * cap_scale *
                 (1.0 + 0.22 * ps->interconnector_coord + 0.14 * ps->nodal_relief);
    ctx->line_cap_mult_q10 = (int32_t)ph_clamp_i64((int64_t)(lcm * 1024.0), 200, 3072);

    ctx->fuel_cost_bps = (int32_t)ph_clamp_i64(
        (int64_t)((double)fr->fuel_cost_bps * dp->fuel_mult + cost_shift_bps), 200, 25000);
    ctx->emission_cap_gco2 = (int32_t)ph_clamp_i64(
        (int64_t)((double)mr->emission_cap_gco2 * (1.0 - 0.35 * ps->emission_enforce)), 40, 1200);
    ctx->inertia_floor_bps = mr->inertia_floor_bps;
    ctx->variability_bps = mr->variability_bps;
    ctx->nodal_relief_bps = (int32_t)(ps->nodal_relief * 10000.0);
    ctx->contract_hedge_bps = (int32_t)((cr->price_dampener + ps->contract_hedge * 0.5) * 10000.0);
    ctx->storage_boost_bps = (int32_t)(ps->storage_boost * 10000.0);
    ctx->dr_shave_bps = (int32_t)(ps->dr_peak_shave * 10000.0);
    ctx->reserve_bps = (int32_t)(ps->reserve_margin * 10000.0);
    ctx->interconn_bps = (int32_t)(ps->interconnector_coord * 10000.0);
    ctx->reject_strict_bps = cr->reject_strict_bps;
    ctx->queue_bonus_bps = cr->queue_bonus_bps;
    ctx->scen_seed = ph_mix64((uint64_t)scenario_id ^ PH_DEFAULT_SEED);
}

void ph_eval_single_pair(const PhEntity *src, const PhEntity *dst, const PhScenarioCtx *ctx,
                         PhPairOutcome *out) {
    uint64_t h = ph_mix64((((uint64_t)(uint32_t)src->id << 32) | (uint32_t)dst->id) ^ ctx->scen_seed);
    int32_t noise_bps = (int32_t)(h & 511ULL) - 256; /* -256 .. +255 bps */

    int64_t base_sup = ((int64_t)src->capacity_mw * (int64_t)src->supply_bias_bps) >> 10;
    if (src->profile_type == PROFILE_VARIABLE) {
        base_sup = (base_sup * ctx->vre_mult_q10) >> 10;
    } else if (src->eco_id == 4 || src->eco_id == 5) {
        base_sup = (base_sup * ctx->hydro_mult_q10) >> 10;
    } else if (src->profile_type == PROFILE_BASELOAD) {
        base_sup = (base_sup * (1024 + (ctx->reserve_bps >> 4))) >> 10;
    }
    int64_t offered = 40 + ((base_sup * (int64_t)(10000 + noise_bps)) / 10000);
    if (offered < 20) offered = 20;

    /* Grid-code, emission & cost mismatch check (per-pair attributes) */
    int cross_eco = (src->eco_id != dst->eco_id);
    int32_t tier_diff = (int32_t)src->grid_tier - (int32_t)dst->grid_tier;
    if (tier_diff < 0) tier_diff = -tier_diff;

    int32_t eff_em = src->emission_gco2_kwh;
    int32_t max_allowed_em = ctx->emission_cap_gco2 + (dst->quality_tol_bps / 20);
    int em_fail = (eff_em > max_allowed_em) && (ctx->emission_cap_gco2 < 650);

    int32_t tx_cost = 180 + tier_diff * 240 + (cross_eco ? 220 : 0);
    int32_t eff_cost = src->unit_cost + tx_cost + ((ctx->fuel_cost_bps * (src->profile_type == PROFILE_BASELOAD ? 1 : 0)) >> 3);
    eff_cost -= (int32_t)(((int64_t)eff_cost * ctx->contract_hedge_bps) / 40000);
    int32_t cost_ceiling = dst->unit_cost + 4800 + (ctx->nodal_relief_bps / 4);
    int cost_fail = (eff_cost > cost_ceiling);

    int64_t rej_rule = 0;
    int32_t reason = 0;
    if (em_fail) {
        rej_rule = (offered * (1800 + ctx->reject_strict_bps)) / 10000;
        reason = 1;
    } else if (cost_fail) {
        rej_rule = (offered * (1400 + ctx->reject_strict_bps)) / 10000;
        reason = 2;
    } else if (cross_eco && ((h >> 12) & 31ULL) == 0ULL) {
        rej_rule = (offered * (400 + ctx->reject_strict_bps / 2)) / 10000;
        reason = 1;
    }
    if (rej_rule > offered) rej_rule = offered;

    int64_t rem = offered - rej_rule;

    /* Transmission line loss + VRE curtailment */
    int32_t loss_bps = 120 + tier_diff * 95 + (cross_eco ? 85 : 25);
    if (src->profile_type == PROFILE_VARIABLE) {
        int32_t curt_bps = (ctx->variability_bps / 5) - (ctx->storage_boost_bps / 14);
        if (curt_bps < 40) curt_bps = 40;
        loss_bps += curt_bps;
    }
    if (loss_bps > 2800) loss_bps = 2800;
    int64_t lost = (rem * loss_bps) / 10000;
    if (lost > rem) lost = rem;
    rem -= lost;

    /* Independent line capacity & recipient demand */
    int32_t min_cap = (src->capacity_mw < dst->capacity_mw) ? src->capacity_mw : dst->capacity_mw;
    int64_t line_cap = ((int64_t)min_cap * ctx->line_cap_mult_q10) >> 10;
    if (cross_eco && ctx->interconn_bps < 3000) {
        line_cap = (line_cap * 85) / 100;
    }
    if (line_cap < 15) line_cap = 15;

    int64_t dst_need = (((int64_t)dst->capacity_mw * (int64_t)dst->demand_bias_bps) >> 10);
    dst_need = (dst_need * ctx->demand_mult_q10) >> 10;
    if (dst_need < 12) dst_need = 12;

    int64_t max_deliv = (line_cap < dst_need) ? line_cap : dst_need;
    int64_t delivered = (rem < max_deliv) ? rem : max_deliv;
    rem -= delivered;

    /* Independent storage charging */
    int64_t stor_headroom = (int64_t)dst->storage_cap_mwh / 8;
    if (dst->profile_type == PROFILE_STORAGE || src->profile_type == PROFILE_STORAGE) {
        stor_headroom += 28 + (ctx->storage_boost_bps / 200);
    } else if (ctx->storage_boost_bps > 2000) {
        stor_headroom += 12;
    }
    int64_t stored = (rem < stor_headroom) ? rem : stor_headroom;
    rem -= stored;

    /* Independent capacity/ramp queue deferral */
    int64_t q_cap = (int64_t)dst->queue_cap_mwh / 2 + (ctx->queue_bonus_bps / 40);
    if (q_cap < 4) q_cap = 4;
    int64_t queued = (rem < q_cap) ? rem : q_cap;
    rem -= queued;

    /* Remaining unserved overflow is congestion rejection */
    int64_t rej_cong = rem;
    if (rej_cong > 0 && reason == 0) reason = 3;

    out->offered = offered;
    out->delivered = delivered;
    out->stored = stored;
    out->rejected = rej_rule + rej_cong;
    out->lost = lost;
    out->queued = queued;
    out->rejection_reason = reason;
    out->emission_total_g = delivered * (int64_t)src->emission_gco2_kwh;
    out->cost_total_cents = delivered * (int64_t)eff_cost;
}

int ph_pairs_bitmap_audit(uint64_t *bitmap, int inject_hole, uint64_t *out_observed,
                          uint64_t *out_missing, uint64_t *out_self) {
    memset(bitmap, 0, (size_t)PH_BITMAP_WORDS * sizeof(uint64_t));
    uint64_t self_cnt = 0;

    for (int i = 0; i < PH_NUM_ENTITIES; ++i) {
        uint64_t row_base = (uint64_t)i * (uint64_t)PH_NUM_ENTITIES;
        for (int j = 0; j < PH_NUM_ENTITIES; ++j) {
            if (i == j) continue;
            if (inject_hole && i == 1350 && j == 2025) continue;
            uint64_t bit_idx = row_base + (uint64_t)j;
            bitmap[bit_idx >> 6] |= (1ULL << (bit_idx & 63ULL));
        }
    }

    uint64_t pop = 0;
    for (uint64_t w = 0; w < PH_BITMAP_WORDS; ++w) {
        pop += ph_popcount64(bitmap[w]);
    }

    for (int i = 0; i < PH_NUM_ENTITIES; ++i) {
        uint64_t bit_idx = (uint64_t)i * (uint64_t)PH_NUM_ENTITIES + (uint64_t)i;
        if ((bitmap[bit_idx >> 6] & (1ULL << (bit_idx & 63ULL))) != 0ULL) {
            self_cnt++;
        }
    }

    uint64_t missing = (PH_NUM_PAIRS > pop) ? (PH_NUM_PAIRS - pop) : 0ULL;
    if (out_observed) *out_observed = pop;
    if (out_missing) *out_missing = missing;
    if (out_self) *out_self = self_cnt;
    return (pop == PH_NUM_PAIRS && missing == 0ULL && self_cnt == 0ULL) ? 1 : 0;
}

int ph_pairs_test_entity_sensitivity(const PhRegistry *reg, const PhModelTables *mt, int32_t scenario_id) {
    PhScenarioCtx ctx;
    ph_build_scenario_ctx(mt, scenario_id, 1.0, 0.0, 1.0, &ctx);

    PhEntity src_mod = reg->entities[10];
    const PhEntity *dst = &reg->entities[420];
    const PhEntity *other_src = &reg->entities[11];
    const PhEntity *other_dst = &reg->entities[421];

    PhPairOutcome base_target, mod_target, base_other, mod_other;
    ph_eval_single_pair(&src_mod, dst, &ctx, &base_target);
    ph_eval_single_pair(other_src, other_dst, &ctx, &base_other);

    src_mod.capacity_mw *= 2;
    src_mod.unit_cost += 4000;
    src_mod.emission_gco2_kwh += 500;

    ph_eval_single_pair(&src_mod, dst, &ctx, &mod_target);
    ph_eval_single_pair(other_src, other_dst, &ctx, &mod_other);

    int target_changed = (base_target.offered != mod_target.offered ||
                          base_target.delivered != mod_target.delivered ||
                          base_target.rejected != mod_target.rejected);
    int other_unchanged = (base_other.offered == mod_other.offered &&
                           base_other.delivered == mod_other.delivered &&
                           base_other.rejected == mod_other.rejected);
    return (target_changed && other_unchanged) ? 1 : 0;
}
