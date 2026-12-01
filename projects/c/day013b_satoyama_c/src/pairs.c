#include "pairs.h"
#include "rng.h"

#include <stdlib.h>
#include <string.h>

typedef struct {
    int32_t offer_ph;
    int32_t demand_ph;
    int32_t carrying_cap_ph;
    int32_t waitlist_cap_ph;
    int32_t tol_density_bp;
    int32_t noshow_ppm;
    int32_t divert_bp;
    int32_t fragility_bp;
    int32_t permit_prio;
    int32_t eff_density_bp;
    uint16_t eco_id;
    uint8_t season;
    uint8_t category;
} SyEntityScCache;

bool sy_pair_table_build(SyPairTable *pt) {
    memset(pt, 0, sizeof(*pt));
    pt->src = (uint16_t *)malloc((size_t)SY_NUM_PAIRS * sizeof(uint16_t));
    pt->dst = (uint16_t *)malloc((size_t)SY_NUM_PAIRS * sizeof(uint16_t));
    pt->step = (uint16_t *)malloc((size_t)SY_NUM_PAIRS * sizeof(uint16_t));
    if (!pt->src || !pt->dst || !pt->step) {
        sy_pair_table_free(pt);
        return false;
    }

    uint32_t idx = 0;
    for (uint16_t i = 0; i < SY_NUM_ENTITIES; ++i) {
        for (uint16_t j = 0; j < SY_NUM_ENTITIES; ++j) {
            if (i == j) continue;
            pt->src[idx] = i;
            pt->dst[idx] = j;
            pt->step[idx] = (uint16_t)(((uint32_t)i * 41U + (uint32_t)j * 17U) % SY_NUM_STEPS);
            idx++;
        }
    }
    pt->count = idx;
    return (idx == SY_NUM_PAIRS);
}

void sy_pair_table_free(SyPairTable *pt) {
    free(pt->src);
    free(pt->dst);
    free(pt->step);
    memset(pt, 0, sizeof(*pt));
}

void sy_audit_bitmap_counts(const uint64_t *bitmap,
                            uint32_t *covered_off_diag,
                            uint32_t *self_pairs) {
    uint32_t total_ones = 0;
    for (uint32_t w = 0; w < SY_BITMAP_WORDS; ++w) {
        total_ones += sy_popcount64(bitmap[w]);
    }
    uint32_t diag = 0;
    for (uint32_t e = 0; e < SY_NUM_ENTITIES; ++e) {
        uint32_t bit_idx = e * SY_NUM_ENTITIES + e;
        if ((bitmap[bit_idx >> 6] & (1ULL << (bit_idx & 63U))) != 0ULL) {
            diag++;
        }
    }
    *self_pairs = diag;
    *covered_off_diag = (total_ones >= diag) ? (total_ones - diag) : 0U;
}

double sy_compute_gini(const double *vals, uint32_t n) {
    if (n == 0U) return 0.0;
    double sum = 0.0;
    double abs_diff = 0.0;
    for (uint32_t i = 0; i < n; ++i) {
        sum += vals[i];
        for (uint32_t j = 0; j < n; ++j) {
            double d = vals[i] - vals[j];
            abs_diff += (d < 0.0) ? -d : d;
        }
    }
    if (sum <= 1e-12) return 0.0;
    return abs_diff / (2.0 * (double)n * sum);
}

static inline void eval_pair_inline(int32_t offer_ph,
                                    int32_t demand_ph,
                                    int32_t eff_density_bp,
                                    int32_t tol_density_bp,
                                    int32_t noshow_ppm,
                                    int32_t carrying_cap_ph,
                                    int32_t waitlist_cap_ph,
                                    int32_t divert_bp,
                                    int32_t permit_margin,
                                    int32_t service_cost_bp,
                                    int32_t fragility_bp,
                                    int32_t conflict_bp,
                                    int32_t exp_quality_bp,
                                    bool strict_daily_quota,
                                    bool is_cross_eco,
                                    SyQuotaLedger *eco_l,
                                    SyQuotaLedger *tot_l,
                                    int64_t *eco_drej,
                                    int64_t *eco_conf,
                                    SyScenarioEvalOut *out) {
    int64_t offer = (offer_ph > 0) ? (int64_t)offer_ph : 0;
    tot_l->offered_ph += offer;
    eco_l->offered_ph += offer;
    if (is_cross_eco) {
        out->cross_offered_ph += offer;
    } else {
        out->within_offered_ph += offer;
    }
    if (offer == 0) return;

    int64_t noshow = (offer * (int64_t)noshow_ppm) / 1000000LL;
    if (noshow > offer) noshow = offer;
    int64_t avail = offer - noshow;

    int32_t eff_tol = strict_daily_quota ? ((tol_density_bp * 85) / 100) : tol_density_bp;
    bool density_fail = (eff_density_bp > eff_tol);
    bool permit_fail = (permit_margin < -35);

    if (density_fail || permit_fail) {
        int64_t diverted = (avail * (int64_t)divert_bp) / 10000LL;
        int64_t rejected = avail - diverted;

        tot_l->noshow_ph += noshow;
        tot_l->diverted_ph += diverted;
        tot_l->rejected_ph += rejected;
        eco_l->noshow_ph += noshow;
        eco_l->diverted_ph += diverted;
        eco_l->rejected_ph += rejected;

        if (is_cross_eco) {
            out->cross_rejected_ph += rejected;
        } else {
            out->within_rejected_ph += rejected;
        }
        if (density_fail) {
            *eco_drej += rejected;
        }
        if (eff_density_bp > tol_density_bp) {
            out->overcrowding_sum += ((int64_t)(eff_density_bp - tol_density_bp) * avail) / 10000LL;
        }
        int64_t c_imp = ((int64_t)conflict_bp * (permit_fail ? 16 : 9)) / 1000LL;
        out->conflict_sum += c_imp;
        *eco_conf += c_imp;
        out->cost_k_sum += (diverted * (int64_t)service_cost_bp) / 10000LL;
        return;
    }

    int64_t max_srv = (carrying_cap_ph < demand_ph) ? (int64_t)carrying_cap_ph : (int64_t)demand_ph;
    if (max_srv < 0) max_srv = 0;
    int64_t served = (avail < max_srv) ? avail : max_srv;
    int64_t rem = avail - served;
    int64_t waitlisted = (rem < (int64_t)waitlist_cap_ph) ? rem : (int64_t)waitlist_cap_ph;
    if (waitlisted < 0) waitlisted = 0;
    int64_t rem2 = rem - waitlisted;
    int64_t diverted = (rem2 * (int64_t)divert_bp) / 10000LL;
    int64_t rejected = rem2 - diverted;

    tot_l->noshow_ph += noshow;
    tot_l->served_ph += served;
    tot_l->waitlisted_ph += waitlisted;
    tot_l->diverted_ph += diverted;
    tot_l->rejected_ph += rejected;

    eco_l->noshow_ph += noshow;
    eco_l->served_ph += served;
    eco_l->waitlisted_ph += waitlisted;
    eco_l->diverted_ph += diverted;
    eco_l->rejected_ph += rejected;

    if (is_cross_eco) {
        out->cross_rejected_ph += rejected;
    } else {
        out->within_rejected_ph += rejected;
    }

    out->overcrowding_sum += (served * (int64_t)eff_density_bp) / 10000LL;
    out->eco_damage_sum += (served * (int64_t)fragility_bp * (int64_t)eff_density_bp) / 100000000LL;
    int64_t c_imp = ((int64_t)conflict_bp * (served < demand_ph ? 7 : 3)) / 1000LL;
    out->conflict_sum += c_imp;
    *eco_conf += c_imp;
    out->cost_k_sum += ((served + waitlisted) * (int64_t)service_cost_bp) / 10000LL;
    out->exp_quality_sum += (served * (int64_t)exp_quality_bp) / 10000LL;
}

void sy_evaluate_scenario_pairs(const SyRegistry *reg,
                                const SyPairTable *pt,
                                uint32_t sc_id,
                                uint16_t dis_id,
                                uint16_t qual_id,
                                uint16_t prc_id,
                                uint16_t cap_id,
                                uint16_t con_id,
                                uint16_t pol_id,
                                uint64_t *bitmap,
                                SyScenarioEvalOut *out,
                                uint64_t *loop_allocs_out) {
    memset(out, 0, sizeof(*out));
    memset(bitmap, 0, SY_BITMAP_WORDS * sizeof(uint64_t));

    const SyDisruptionSpec *dis = &reg->disruptions[dis_id];
    const SyQualitySpec *qual = &reg->qualities[qual_id];
    const SyPriceSpec *prc = &reg->prices[prc_id];
    const SyCapacitySpec *cap = &reg->capacities[cap_id];
    const SyContractSpec *con = &reg->contracts[con_id];
    const SyPolicySpec *pol = &reg->policies[pol_id];

    SyEntityScCache cache[SY_NUM_ENTITIES];
    int32_t service_cost_bp = prc->unit_price_bp + qual->service_cost_bp;
    int32_t eff_conflict_bp = dis->conflict_bp + con->cross_friction_bp - (pol->conflict_damp_bp / 2);
    if (eff_conflict_bp < 100) eff_conflict_bp = 100;

    int32_t ns_factor_bp = 10000 - pol->noshow_reduce_bp;
    if (ns_factor_bp < 2500) ns_factor_bp = 2500;
    int32_t cap_mult_bp = cap->cap_bp + (pol->divert_boost_bp / 3);
    int32_t wait_mult_bp = cap->wait_bp + (pol->bundle_boost_bp / 3);
    bool strict_daily = (pol_id == 1U || pol_id == 6U);

    uint64_t sc_seed = sy_derive_scenario_seed(sc_id, dis_id, qual_id,
                                               prc_id, cap_id, con_id, pol_id);

    for (uint32_t e = 0; e < SY_NUM_ENTITIES; ++e) {
        const SyEntitySpec *ent = &reg->entities[e];
        SyEntityScCache *c = &cache[e];
        int32_t jitter = (int32_t)(sy_splitmix64_next(&sc_seed) % 15ULL) - 7;

        int32_t sup = (ent->quota_ph * dis->supply_bp) / 10000 + jitter;
        if (sup < 20) sup = 20;

        int32_t dem_damp = prc->demand_damp_bp + (pol->dynamic_price_bp / 3);
        int32_t dem = (ent->demand_ph * (dis->demand_bp - dem_damp)) / 10000;
        if (dem < 20) dem = 20;

        int32_t c_cap = (ent->carrying_cap_ph * dis->cap_bp) / 10000;
        c_cap = (c_cap * cap_mult_bp) / 10000;
        if (c_cap < 10) c_cap = 10;

        int32_t w_cap = (ent->waitlist_cap_ph * wait_mult_bp) / 10000;
        if (w_cap < 5) w_cap = 5;

        int32_t ns_ppm = ((ent->noshow_ppm + dis->noshow_add_ppm) * ns_factor_bp) / 10000;
        if (ns_ppm < 5000) ns_ppm = 5000;
        if (ns_ppm > 450000) ns_ppm = 450000;

        /* Strong seasonal ecosystems spike more sharply in peak/disruption regimes */
        int32_t season_spike = (ent->season == SEASON_STRONG) ? 1450 :
                               ((ent->season == SEASON_MODERATE) ? 550 : 0);
        if (ent->season == SEASON_STRONG && pol_id == 7U) {
            season_spike = (season_spike * 55) / 100; /* Off-season incentive smooths peak */
        }

        int32_t edens = ent->density_base_bp + (qual->density_bp / 2) + (dis->density_add_bp / 2) + season_spike;
        edens = (edens * (10000 - (pol->daily_quota_cap_bp + pol->seasonal_cap_bp) / 4)) / 10000;
        if (edens < 600) edens = 600;

        c->offer_ph = sup;
        c->demand_ph = dem;
        c->carrying_cap_ph = c_cap;
        c->waitlist_cap_ph = w_cap;
        c->tol_density_bp = ent->tol_density_bp;
        c->noshow_ppm = ns_ppm;
        c->divert_bp = (int32_t)sy_clamp_i64(ent->divert_bp + (pol->divert_boost_bp + pol->bundle_boost_bp) / 2, 500, 9000);
        c->fragility_bp = ent->eco_fragility_bp;
        c->permit_prio = ent->permit_prio + (pol->daily_quota_cap_bp / 250);
        c->eff_density_bp = edens;
        c->eco_id = ent->eco_id;
        c->season = ent->season;
        c->category = ent->category;

        if (edens > out->eco_peak_density_bp[ent->eco_id]) {
            out->eco_peak_density_bp[ent->eco_id] = edens;
        }
    }

    int32_t bundle_bonus = (pol->bundle_boost_bp + pol->divert_boost_bp) / 110;
    int32_t strict_pen = con->permit_strict_bp / 75;
    int32_t exp_q = qual->experience_bp;

    uint32_t obs = 0;
    const uint32_t n_pairs = pt->count;
    for (uint32_t k = 0; k < n_pairs; ++k) {
        uint16_t i = pt->src[k];
        uint16_t j = pt->dst[k];

        uint32_t bit_idx = (uint32_t)i * SY_NUM_ENTITIES + (uint32_t)j;
        bitmap[bit_idx >> 6] |= (1ULL << (bit_idx & 63U));
        obs++;

        const SyEntityScCache *src = &cache[i];
        const SyEntityScCache *dst = &cache[j];
        bool is_cross = (src->eco_id != dst->eco_id);

        int32_t permit_margin = (src->permit_prio - dst->permit_prio) + bundle_bonus - strict_pen;
        if (is_cross) {
            permit_margin -= (con->cross_friction_bp / 45);
        }

        eval_pair_inline(src->offer_ph,
                         dst->demand_ph,
                         dst->eff_density_bp,
                         dst->tol_density_bp,
                         src->noshow_ppm,
                         dst->carrying_cap_ph,
                         dst->waitlist_cap_ph,
                         dst->divert_bp,
                         permit_margin,
                         service_cost_bp,
                         dst->fragility_bp,
                         eff_conflict_bp,
                         exp_q,
                         strict_daily,
                         is_cross,
                         &out->eco[dst->eco_id],
                         &out->total,
                         &out->eco_drej_ph[dst->eco_id],
                         &out->eco_conflict[dst->eco_id],
                         out);
    }

    if (loop_allocs_out) *loop_allocs_out = 0ULL;
    out->observed_pairs = obs;

    uint32_t covered = 0;
    uint32_t self_p = 0;
    sy_audit_bitmap_counts(bitmap, &covered, &self_p);
    out->missing_pairs = (SY_NUM_PAIRS >= covered) ? (SY_NUM_PAIRS - covered) : 0U;
    out->self_pairs = self_p;

    double eco_srvs[SY_NUM_ECOSYSTEMS];
    uint32_t unbal = 0;
    for (uint32_t eco = 0; eco < SY_NUM_ECOSYSTEMS; ++eco) {
        if (!sy_ledger_is_balanced(&out->eco[eco])) unbal++;
        eco_srvs[eco] = (out->eco[eco].offered_ph > 0)
                            ? ((double)out->eco[eco].served_ph / (double)out->eco[eco].offered_ph)
                            : 0.0;
    }
    out->unbalanced_eco_count = unbal;
    out->equity_gini = sy_compute_gini(eco_srvs, SY_NUM_ECOSYSTEMS);

    double off_d = (out->total.offered_ph > 0) ? (double)out->total.offered_ph : 1.0;
    double srv_r = (double)out->total.served_ph / off_d;
    double div_r = (double)out->total.diverted_ph / off_d;
    double wait_r = (double)out->total.waitlisted_ph / off_d;
    double exp_r = (out->total.served_ph > 0)
                       ? ((double)out->exp_quality_sum / (double)out->total.served_ph)
                       : 0.0;
    out->satoyama_resilience = (srv_r * 0.44 + div_r * 0.24 + wait_r * 0.12 + exp_r * 0.20) *
                               (1.0 - out->equity_gini * 0.5);
}

bool sy_test_holed_pair_table_negative_control(const SyRegistry *reg,
                                               const SyPairTable *pt,
                                               uint32_t *missing_out) {
    SyPairTable holed = *pt;
    if (holed.count > 0U) {
        holed.count -= 1U;
    }
    uint64_t *bitmap = (uint64_t *)malloc(SY_BITMAP_WORDS * sizeof(uint64_t));
    if (!bitmap) return false;
    SyScenarioEvalOut out;
    sy_evaluate_scenario_pairs(reg, &holed, 0U, 0U, 0U, 0U, 0U, 0U, 0U, bitmap, &out, NULL);
    free(bitmap);
    if (missing_out) *missing_out = out.missing_pairs;
    return (out.missing_pairs == 1U && out.observed_pairs == SY_NUM_PAIRS - 1U);
}
