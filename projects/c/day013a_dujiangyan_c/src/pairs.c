#include "pairs.h"
#include "rng.h"

#include <stdlib.h>
#include <string.h>

typedef struct {
    int32_t offer_kl;
    int32_t demand_kl;
    int32_t canal_cap_kl;
    int32_t store_cap_kl;
    int32_t tol_sal_ppm;
    int32_t tol_turb_ntu;
    int32_t loss_ppm;
    int32_t reuse_bp;
    int32_t sal_base_ppm;
    int32_t turb_base_ntu;
    int32_t rights_prio;
    uint16_t eco_id;
    uint8_t zone;
} DjEntityScCache;

bool dj_pair_table_build(DjPairTable *pt) {
    memset(pt, 0, sizeof(*pt));
    pt->src = (uint16_t *)malloc((size_t)DJ_NUM_PAIRS * sizeof(uint16_t));
    pt->dst = (uint16_t *)malloc((size_t)DJ_NUM_PAIRS * sizeof(uint16_t));
    pt->step = (uint16_t *)malloc((size_t)DJ_NUM_PAIRS * sizeof(uint16_t));
    if (!pt->src || !pt->dst || !pt->step) {
        dj_pair_table_free(pt);
        return false;
    }

    uint32_t idx = 0;
    for (uint16_t i = 0; i < DJ_NUM_ENTITIES; ++i) {
        for (uint16_t j = 0; j < DJ_NUM_ENTITIES; ++j) {
            if (i == j) continue;
            pt->src[idx] = i;
            pt->dst[idx] = j;
            /* Deterministic schedule across 825 steps */
            pt->step[idx] = (uint16_t)(((uint32_t)i * 37U + (uint32_t)j * 13U) % DJ_NUM_STEPS);
            idx++;
        }
    }
    pt->count = idx;
    return (idx == DJ_NUM_PAIRS);
}

void dj_pair_table_free(DjPairTable *pt) {
    free(pt->src);
    free(pt->dst);
    free(pt->step);
    memset(pt, 0, sizeof(*pt));
}

void dj_audit_bitmap_counts(const uint64_t *bitmap,
                            uint32_t *covered_off_diag,
                            uint32_t *self_pairs) {
    uint32_t total_ones = 0;
    for (uint32_t w = 0; w < DJ_BITMAP_WORDS; ++w) {
        total_ones += dj_popcount64(bitmap[w]);
    }
    uint32_t diag = 0;
    for (uint32_t e = 0; e < DJ_NUM_ENTITIES; ++e) {
        uint32_t bit_idx = e * DJ_NUM_ENTITIES + e;
        if ((bitmap[bit_idx >> 6] & (1ULL << (bit_idx & 63U))) != 0ULL) {
            diag++;
        }
    }
    *self_pairs = diag;
    *covered_off_diag = (total_ones >= diag) ? (total_ones - diag) : 0U;
}

double dj_compute_gini(const double *vals, uint32_t n) {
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

static inline void eval_pair_inline(int32_t offer_kl,
                                    int32_t demand_kl,
                                    int32_t eff_sal_ppm,
                                    int32_t tol_sal_ppm,
                                    int32_t eff_turb_ntu,
                                    int32_t tol_turb_ntu,
                                    int32_t loss_ppm,
                                    int32_t canal_cap_kl,
                                    int32_t store_cap_kl,
                                    int32_t reuse_bp,
                                    int32_t rights_margin,
                                    int32_t tariff_cost_bp,
                                    int32_t conflict_bp,
                                    bool strict_sal_quota,
                                    DjWaterLedger *eco_l,
                                    DjWaterLedger *tot_l,
                                    int64_t *eco_qrej,
                                    int64_t *eco_conf,
                                    DjScenarioEvalOut *out) {
    int64_t offer = (offer_kl > 0) ? (int64_t)offer_kl : 0;
    tot_l->offered_kl += offer;
    eco_l->offered_kl += offer;
    if (offer == 0) return;

    int64_t lost = (offer * (int64_t)loss_ppm) / 1000000LL;
    if (lost > offer) lost = offer;
    int64_t avail = offer - lost;

    bool sal_fail = (eff_sal_ppm > tol_sal_ppm);
    bool turb_fail = (eff_turb_ntu > tol_turb_ntu);
    bool rights_fail = (rights_margin < -40);
    if (strict_sal_quota && (eff_sal_ppm * 10 > tol_sal_ppm * 8)) {
        sal_fail = true;
    }

    if (sal_fail || turb_fail || rights_fail) {
        int64_t recycled = (avail * (int64_t)reuse_bp) / 10000LL;
        int64_t rejected = avail - recycled;

        tot_l->lost_kl += lost;
        tot_l->recycled_kl += recycled;
        tot_l->rejected_kl += rejected;
        eco_l->lost_kl += lost;
        eco_l->recycled_kl += recycled;
        eco_l->rejected_kl += rejected;

        if (sal_fail || turb_fail) {
            out->quality_rej_kl += rejected;
            *eco_qrej += rejected;
        }
        out->crop_fail_sum += (int64_t)demand_kl;
        int64_t c_imp = ((int64_t)conflict_bp * (rights_fail ? 18 : 10)) / 1000LL;
        out->conflict_sum += c_imp;
        *eco_conf += c_imp;
        out->cost_k_sum += (avail * (int64_t)tariff_cost_bp) / 10000LL;
        return;
    }

    int64_t max_use = (canal_cap_kl < demand_kl) ? (int64_t)canal_cap_kl : (int64_t)demand_kl;
    if (max_use < 0) max_use = 0;
    int64_t utilized = (avail < max_use) ? avail : max_use;
    int64_t rem = avail - utilized;
    int64_t stored = (rem < (int64_t)store_cap_kl) ? rem : (int64_t)store_cap_kl;
    if (stored < 0) stored = 0;
    int64_t rem2 = rem - stored;
    int64_t recycled = (rem2 * (int64_t)reuse_bp) / 10000LL;
    int64_t rejected = rem2 - recycled;

    tot_l->lost_kl += lost;
    tot_l->utilized_kl += utilized;
    tot_l->stored_kl += stored;
    tot_l->recycled_kl += recycled;
    tot_l->rejected_kl += rejected;

    eco_l->lost_kl += lost;
    eco_l->utilized_kl += utilized;
    eco_l->stored_kl += stored;
    eco_l->recycled_kl += recycled;
    eco_l->rejected_kl += rejected;

    out->quality_ok_kl += utilized;
    out->salt_impact_sum += (utilized * (int64_t)eff_sal_ppm) / 1000LL;
    if (demand_kl > utilized) {
        out->crop_fail_sum += ((int64_t)demand_kl - utilized);
    }
    int64_t c_imp = ((int64_t)conflict_bp * (utilized < demand_kl ? 8 : 3)) / 1000LL;
    out->conflict_sum += c_imp;
    *eco_conf += c_imp;
    out->cost_k_sum += ((utilized + stored) * (int64_t)tariff_cost_bp) / 10000LL;
}

void dj_evaluate_scenario_pairs(const DjRegistry *reg,
                                const DjPairTable *pt,
                                uint32_t sc_id,
                                uint16_t dis_id,
                                uint16_t qual_id,
                                uint16_t tar_id,
                                uint16_t cap_id,
                                uint16_t con_id,
                                uint16_t pol_id,
                                uint64_t *bitmap,
                                DjScenarioEvalOut *out,
                                uint64_t *loop_allocs_out) {
    memset(out, 0, sizeof(*out));
    memset(bitmap, 0, DJ_BITMAP_WORDS * sizeof(uint64_t));

    const DjDisruptionSpec *dis = &reg->disruptions[dis_id];
    const DjQualitySpec *qual = &reg->qualities[qual_id];
    const DjTariffSpec *tar = &reg->tariffs[tar_id];
    const DjCapacitySpec *cap = &reg->capacities[cap_id];
    const DjContractSpec *con = &reg->contracts[con_id];
    const DjPolicySpec *pol = &reg->policies[pol_id];

    /* Precompute per-entity scenario parameters on stack (zero heap alloc) */
    DjEntityScCache cache[DJ_NUM_ENTITIES];
    int32_t tariff_cost_bp = tar->unit_cost_bp + qual->treatment_cost_bp +
                             (pol->tariff_incentive_bp / 8);
    int32_t eff_conflict_bp = dis->conflict_bp + con->friction_bp -
                              (pol->conflict_damp_bp / 2);
    if (eff_conflict_bp < 100) eff_conflict_bp = 100;

    int32_t loss_factor_bp = 10000 - pol->loss_reduction_bp;
    if (loss_factor_bp < 2500) loss_factor_bp = 2500;
    int32_t cap_mult_bp = cap->cap_bp + pol->cap_boost_bp;
    int32_t store_mult_bp = cap->store_bp + pol->store_boost_bp;
    bool strict_sal = (pol_id == 7U);

    uint64_t sc_seed = dj_derive_scenario_seed(sc_id, dis_id, qual_id,
                                               tar_id, cap_id, con_id, pol_id);

    for (uint32_t e = 0; e < DJ_NUM_ENTITIES; ++e) {
        const DjEntitySpec *ent = &reg->entities[e];
        DjEntityScCache *c = &cache[e];
        int32_t jitter = (int32_t)((dj_splitmix64_next(&sc_seed) % 15ULL)) - 7;

        int32_t sup = (ent->supply_kl * dis->supply_bp) / 10000 + jitter;
        if (sup < 20) sup = 20;
        int32_t dem = (ent->demand_kl * (dis->demand_bp - (tar->conservation_bonus_bp / 2))) / 10000;
        if (dem < 20) dem = 20;

        int32_t c_cap = (ent->canal_cap_kl * dis->cap_bp) / 10000;
        c_cap = (c_cap * cap_mult_bp) / 10000;
        if (c_cap < 10) c_cap = 10;

        int32_t s_cap = (ent->store_cap_kl * store_mult_bp) / 10000;
        if (s_cap < 5) s_cap = 5;

        int32_t loss_ppm = ((ent->loss_ppm + dis->loss_add_ppm) * loss_factor_bp) / 10000;
        if (loss_ppm < 5000) loss_ppm = 5000;
        if (loss_ppm > 650000) loss_ppm = 650000;

        int32_t zone_sal_add = (ent->zone == ZONE_DOWNSTREAM) ? 260 :
                               ((ent->zone == ZONE_MIDSTREAM) ? 90 : 0);
        int32_t zone_turb_add = (ent->zone == ZONE_DOWNSTREAM) ? 45 :
                                ((ent->zone == ZONE_MIDSTREAM) ? 15 : 0);

        int32_t esal = ent->sal_base_ppm + (qual->sal_ppm / 2) + (dis->sal_add_ppm / 2) + zone_sal_add;
        esal = (esal * (10000 - pol->sal_filter_bp / 2)) / 10000;
        if (esal < 20) esal = 20;

        int32_t eturb = ent->turb_base_ntu + (qual->turb_ntu / 2) + (dis->turb_add_ntu / 2) + zone_turb_add;
        eturb = (eturb * (10000 - pol->sal_filter_bp / 3)) / 10000;
        if (eturb < 5) eturb = 5;

        c->offer_kl = sup;
        c->demand_kl = dem;
        c->canal_cap_kl = c_cap;
        c->store_cap_kl = s_cap;
        c->tol_sal_ppm = ent->tol_sal_ppm;
        c->tol_turb_ntu = ent->tol_turb_ntu;
        c->loss_ppm = loss_ppm;
        c->reuse_bp = (int32_t)dj_clamp_i64(ent->reuse_bp + (pol->rights_trade_bp / 4), 400, 9000);
        c->sal_base_ppm = esal;
        c->turb_base_ntu = eturb;
        c->rights_prio = ent->rights_priority + (pol->priority_enforce_bp / 200);
        c->eco_id = ent->eco_id;
        c->zone = ent->zone;
    }

    int32_t trade_bonus = (pol->rights_trade_bp + pol->rotation_boost_bp) / 100;
    int32_t strict_pen = con->priority_strict_bp / 80;

    /* Hot all-pairs loop: ZERO heap allocations */
    uint32_t obs = 0;
    const uint32_t n_pairs = pt->count;
    for (uint32_t k = 0; k < n_pairs; ++k) {
        uint16_t i = pt->src[k];
        uint16_t j = pt->dst[k];

        uint32_t bit_idx = (uint32_t)i * DJ_NUM_ENTITIES + (uint32_t)j;
        bitmap[bit_idx >> 6] |= (1ULL << (bit_idx & 63U));
        obs++;

        const DjEntityScCache *src = &cache[i];
        const DjEntityScCache *dst = &cache[j];

        int32_t rights_margin = (src->rights_prio - dst->rights_prio) + trade_bonus - strict_pen;
        if (src->zone > dst->zone) {
            rights_margin -= 12; /* Upstream-downstream friction */
        }
        int32_t dst_sal_add = (dst->zone == ZONE_DOWNSTREAM) ? 320 :
                              ((dst->zone == ZONE_MIDSTREAM) ? 60 : -60);
        int32_t eff_sal = src->sal_base_ppm + dst_sal_add;
        if (eff_sal < 20) eff_sal = 20;

        eval_pair_inline(src->offer_kl,
                         dst->demand_kl,
                         eff_sal,
                         dst->tol_sal_ppm,
                         src->turb_base_ntu,
                         dst->tol_turb_ntu,
                         src->loss_ppm,
                         dst->canal_cap_kl,
                         dst->store_cap_kl,
                         dst->reuse_bp,
                         rights_margin,
                         tariff_cost_bp,
                         eff_conflict_bp,
                         strict_sal,
                         &out->eco[dst->eco_id],
                         &out->total,
                         &out->eco_qrej_kl[dst->eco_id],
                         &out->eco_conflict[dst->eco_id],
                         out);
    }

    if (loop_allocs_out) *loop_allocs_out = 0ULL;
    out->observed_pairs = obs;

    uint32_t covered = 0;
    uint32_t self_p = 0;
    dj_audit_bitmap_counts(bitmap, &covered, &self_p);
    out->missing_pairs = (DJ_NUM_PAIRS >= covered) ? (DJ_NUM_PAIRS - covered) : 0U;
    out->self_pairs = self_p;

    double eco_utils[DJ_NUM_ECOSYSTEMS];
    uint32_t unbal = 0;
    for (uint32_t eco = 0; eco < DJ_NUM_ECOSYSTEMS; ++eco) {
        if (!dj_ledger_is_balanced(&out->eco[eco])) {
            unbal++;
        }
        eco_utils[eco] = (out->eco[eco].offered_kl > 0)
                             ? ((double)out->eco[eco].utilized_kl / (double)out->eco[eco].offered_kl)
                             : 0.0;
    }
    out->unbalanced_eco_count = unbal;
    out->equity_gini = dj_compute_gini(eco_utils, DJ_NUM_ECOSYSTEMS);

    double off_d = (out->total.offered_kl > 0) ? (double)out->total.offered_kl : 1.0;
    double util_r = (double)out->total.utilized_kl / off_d;
    double recy_r = (double)out->total.recycled_kl / off_d;
    double stor_r = (double)out->total.stored_kl / off_d;
    double qok_r = (double)out->quality_ok_kl / off_d;
    out->basin_resilience_score = (util_r * 0.45 + recy_r * 0.20 + stor_r * 0.15 + qok_r * 0.20) *
                                  (1.0 - out->equity_gini * 0.5);
}

bool dj_test_holed_pair_table_negative_control(const DjRegistry *reg,
                                               const DjPairTable *pt,
                                               uint32_t *missing_out) {
    DjPairTable holed = *pt;
    if (holed.count > 0U) {
        holed.count -= 1U; /* Remove exactly 1 directed pair */
    }
    uint64_t *bitmap = (uint64_t *)malloc(DJ_BITMAP_WORDS * sizeof(uint64_t));
    if (!bitmap) return false;
    DjScenarioEvalOut out;
    dj_evaluate_scenario_pairs(reg, &holed, 0U, 0U, 0U, 0U, 0U, 0U, 0U, bitmap, &out, NULL);
    free(bitmap);
    if (missing_out) *missing_out = out.missing_pairs;
    return (out.missing_pairs == 1U && out.observed_pairs == DJ_NUM_PAIRS - 1U);
}
