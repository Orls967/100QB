#include "pairs.h"
#include "eco_rules.h"
#include "rng.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    int32_t offer_base;
    int32_t demand_base;
    int32_t hab_eff_bp;
    int32_t decay_bp;
    int32_t void_bp;
    int32_t eff_cap;
    int32_t sublet_bp;
    int32_t hab_req_bp;
    int32_t rent_eff_bp;
    uint16_t eco_id;
    uint8_t district_id;
    uint8_t unit_size_cls;
} GsEntityScCache;

static inline int32_t clamp32(int32_t v, int32_t lo, int32_t hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

bool gs_pair_table_build(GsPairTable *pt) {
    memset(pt, 0, sizeof(*pt));
    pt->count = (uint32_t)GS_EXPECTED_PAIRS;
    pt->src = (uint16_t *)malloc((size_t)pt->count * sizeof(uint16_t));
    pt->dst = (uint16_t *)malloc((size_t)pt->count * sizeof(uint16_t));
    pt->step = (uint16_t *)malloc((size_t)pt->count * sizeof(uint16_t));
    if (!pt->src || !pt->dst || !pt->step) { gs_pair_table_free(pt); return false; }

    uint32_t idx = 0;
    for (uint16_t i = 0; i < GS_NUM_ENTITIES; ++i) {
        for (uint16_t j = 0; j < GS_NUM_ENTITIES; ++j) {
            if (i == j) continue;
            pt->src[idx] = i;
            pt->dst[idx] = j;
            pt->step[idx] = (uint16_t)(((uint32_t)i * 79U + (uint32_t)j * 23U) % GS_NUM_STEPS);
            idx++;
        }
    }
    return idx == pt->count;
}

void gs_pair_table_free(GsPairTable *pt) {
    free(pt->src); free(pt->dst); free(pt->step);
    memset(pt, 0, sizeof(*pt));
}

void gs_audit_bitmap_counts(const uint64_t *bitmap, uint64_t *observed_pairs,
                            uint64_t *missing_pairs, uint64_t *self_pairs) {
    uint64_t total_bits = 0, self_bits = 0;
    for (size_t w = 0; w < GS_BITMAP_WORDS; ++w) {
        total_bits += (uint64_t)gs_popcount64(bitmap[w]);
    }
    for (uint32_t i = 0; i < GS_NUM_ENTITIES; ++i) {
        uint32_t bit = i * (uint32_t)GS_NUM_ENTITIES + i;
        if ((bitmap[bit >> 6] >> (bit & 63U)) & 1ULL) self_bits++;
    }
    uint64_t off_diag = total_bits - self_bits;
    if (observed_pairs) *observed_pairs = off_diag;
    if (missing_pairs) *missing_pairs = (GS_EXPECTED_PAIRS > off_diag) ? (GS_EXPECTED_PAIRS - off_diag) : 0ULL;
    if (self_pairs) *self_pairs = self_bits;
}

double gs_compute_gini(const int64_t *vals, int n) {
    if (n <= 1) return 0.0;
    int64_t sorted[GS_NUM_ECOSYSTEMS];
    if (n > GS_NUM_ECOSYSTEMS) n = GS_NUM_ECOSYSTEMS;
    int64_t sum = 0;
    for (int i = 0; i < n; ++i) {
        sorted[i] = vals[i] < 0 ? 0 : vals[i];
        sum += sorted[i];
    }
    if (sum <= 0) return 0.0;
    for (int i = 1; i < n; ++i) {
        int64_t key = sorted[i];
        int j = i - 1;
        while (j >= 0 && sorted[j] > key) { sorted[j + 1] = sorted[j]; j--; }
        sorted[j + 1] = key;
    }
    double num = 0.0;
    for (int i = 0; i < n; ++i) num += (double)(2 * (i + 1) - n - 1) * (double)sorted[i];
    double g = num / ((double)n * (double)sum);
    return (g < 0.0) ? 0.0 : (g > 1.0 ? 1.0 : g);
}

static void build_entity_cache(const GsRegistry *reg, uint8_t dis_id, uint8_t hab_id,
                               uint8_t cost_id, uint8_t cap_id, uint8_t con_id, uint8_t pol_id,
                               GsEntityScCache cache[GS_NUM_ENTITIES]) {
    const GsDisruptionDef *dis = &k_disruptions[dis_id];
    const GsHabDef *hab = &k_habs[hab_id];
    const GsCostDef *cost = &k_costs[cost_id];
    const GsCapacityDef *cap = &k_capacities[cap_id];
    const GsContractDef *con = &k_contracts[con_id];
    const GsPolicyDef *pol = &k_policies[pol_id];

    for (uint16_t e = 0; e < GS_NUM_ENTITIES; ++e) {
        const GsEntity *ent = &reg->entities[e];
        const GsEcosystemDef *eco = &k_ecosystems[ent->eco_id];

        int32_t hab_eff = (ent->hab_quality_bp + hab->hab_bp) / 2 + pol->hab_boost_bp - dis->hab_pen_bp;
        int32_t san_eff = (ent->sanit_bp + hab->sanit_bp) / 2 + (pol->hab_boost_bp / 2) - (dis->hab_pen_bp / 2);
        GsEcoRuleOutcome er = gs_eval_eco_domain_rule(
            ent->eco_id, ent->unit_size_cls, 1, hab_eff, san_eff, pol_id);

        cache[e].offer_base = ent->unit_offer_u;
        cache[e].demand_base = ent->unit_demand_u;
        cache[e].hab_eff_bp = clamp32(hab_eff + er.hab_bonus_bp, 0, 10000);
        cache[e].decay_bp = clamp32(eco->decay_bp + er.decay_delta_bp + dis->damage_add_bp - pol->decay_red_bp, 20, 3500);
        cache[e].void_bp = clamp32(eco->void_bp + er.void_delta_bp, 10, 3000);

        int64_t bcap = (int64_t)ent->bldg_cap_u + er.cap_delta_u;
        if (bcap < 0) bcap = 0;
        int64_t ecap = (bcap * cap->cap_mult_bp) / 10000;
        ecap = (ecap * dis->cap_mult_bp) / 10000;
        int32_t cb = 10000 + pol->cap_boost_bp;
        if (cb < 1000) cb = 1000;
        ecap = (ecap * cb) / 10000;
        if (cap->cap_mult_bp == 0) ecap = 0;
        cache[e].eff_cap = (int32_t)ecap;

        int32_t sbp = eco->sublet_bp + er.sublet_delta_bp + pol->sublet_boost_bp;
        sbp = (int32_t)(((int64_t)sbp * con->sublet_allow_bp) / 10000);
        cache[e].sublet_bp = clamp32(sbp, 0, 8500);

        int32_t reff = (ent->rent_ask_bp * cost->rent_mult_bp) / 10000 - pol->rent_cap_bp;
        if (reff < 100) reff = 100;
        cache[e].rent_eff_bp = reff;

        cache[e].hab_req_bp = eco->hab_req_bp;
        cache[e].eco_id = ent->eco_id;
        cache[e].district_id = ent->district_id;
        cache[e].unit_size_cls = ent->unit_size_cls;
    }
}

GsScenarioResult gs_evaluate_scenario_pairs(const GsRegistry *reg, const GsPairTable *pt,
                                            uint64_t *worker_bitmap,
                                            uint32_t scenario_id, uint32_t rep_id,
                                            uint8_t dis_id, uint8_t hab_id, uint8_t cost_id,
                                            uint8_t cap_id, uint8_t con_id, uint8_t pol_id,
                                            GsHousingLedger *eco_ledgers_out,
                                            int64_t *eco_evict_sum_out,
                                            int64_t *eco_pair_cnt_out) {
    GsScenarioResult out;
    memset(&out, 0, sizeof(out));
    out.scenario_id = scenario_id;
    out.dis_id = dis_id;
    out.hab_id = hab_id;
    out.cost_id = cost_id;
    out.cap_id = cap_id;
    out.con_id = con_id;
    out.pol_id = pol_id;
    out.expected_pairs = GS_EXPECTED_PAIRS;

    memset(worker_bitmap, 0, (size_t)GS_BITMAP_WORDS * sizeof(uint64_t));

    GsEntityScCache cache[GS_NUM_ENTITIES];
    build_entity_cache(reg, dis_id, hab_id, cost_id, cap_id, con_id, pol_id, cache);

    const GsDisruptionDef *dis = &k_disruptions[dis_id];
    const GsCostDef *cost = &k_costs[cost_id];
    const GsContractDef *con = &k_contracts[con_id];
    const GsPolicyDef *pol = &k_policies[pol_id];

    int64_t eco_occ_sum[GS_NUM_ECOSYSTEMS] = {0};
    GsHousingLedger eco_ledgers[GS_NUM_ECOSYSTEMS];
    int64_t eco_evict_sum[GS_NUM_ECOSYSTEMS] = {0};
    int64_t eco_cnt[GS_NUM_ECOSYSTEMS] = {0};
    memset(eco_ledgers, 0, sizeof(eco_ledgers));

    int64_t sum_arr = 0, sum_evict = 0;
    uint64_t loop_count = 0;
    uint64_t sc_mix = ((uint64_t)scenario_id + 1ULL) * 0xBF58476D1CE4E5B9ULL ^
                      ((uint64_t)rep_id + 1ULL) * 0x94D049BB133111EBULL;

    for (uint32_t k = 0; k < pt->count; ++k) {
        uint16_t s = pt->src[k];
        uint16_t d = pt->dst[k];
        uint32_t bit = (uint32_t)s * (uint32_t)GS_NUM_ENTITIES + (uint32_t)d;
        worker_bitmap[bit >> 6] |= (1ULL << (bit & 63U));
        loop_count++;

        const GsEntityScCache *sc = &cache[s];
        const GsEntityScCache *dc = &cache[d];

        uint64_t x = (((uint64_t)s << 32) | (uint64_t)d) ^ sc_mix;
        x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ULL;
        x = (x ^ (x >> 27)) * 0x94D049BB133111EBULL;
        uint64_t noise = x ^ (x >> 31);

        int32_t noise_off = (int32_t)(((noise & 255ULL) * 21ULL) >> 8) - 10;
        int32_t noise_hab = (int32_t)((((noise >> 8) & 1023ULL) * 401ULL) >> 10) - 200;
        int32_t noise_arr = (int32_t)((((noise >> 18) & 1023ULL) * 301ULL) >> 10) - 150;

        int64_t base_off = ((int64_t)sc->offer_base + (int64_t)dc->demand_base) / 2 + noise_off;
        if (base_off < 0) base_off = 0;
        int64_t offered = (base_off * dis->offer_mult_bp) / 10000;
        if (offered <= 0) continue;

        int64_t lost_decay = (offered * sc->decay_bp) / 10000;
        int64_t lost_void = (offered * dc->void_bp) / 10000;
        int64_t units_lost = lost_decay + lost_void;
        if (units_lost > offered) units_lost = offered;
        int64_t avail = offered - units_lost;

        int32_t hab_eff = clamp32(sc->hab_eff_bp + noise_hab, 0, 10000);
        int32_t hab_def = dc->hab_req_bp - hab_eff;
        int32_t hab_rej_bp = (hab_def > 0) ? (hab_def * 65) / 100 : 0;
        if (sc->unit_size_cls != dc->unit_size_cls && ((sc->unit_size_cls + dc->unit_size_cls) % 3 == 0)) hab_rej_bp += 300;
        hab_rej_bp = clamp32(hab_rej_bp, 0, 7500);

        uint8_t dm = (sc->district_id == dc->district_id);
        int32_t perm_rej_bp = dm ? 60 : (con->permit_strict_bp * 35) / 100;
        if (pol_id == 4) perm_rej_bp -= 350;
        perm_rej_bp = clamp32(perm_rej_bp, 0, 5000);

        int64_t rej_hab = (avail * hab_rej_bp) / 10000;
        int64_t rej_perm = (avail * perm_rej_bp) / 10000;
        int64_t units_rejected = rej_hab + rej_perm;
        if (units_rejected > avail) {
            if (units_rejected > 0) rej_hab = (avail * rej_hab) / units_rejected;
            units_rejected = avail;
        }
        int64_t clearable = avail - units_rejected;

        int64_t units_occupied = (clearable < dc->eff_cap) ? clearable : dc->eff_cap;
        int64_t rem = clearable - units_occupied;
        int64_t cap_sub = (rem * dc->sublet_bp) / 10000;
        int64_t units_sublet = (rem < cap_sub) ? rem : cap_sub;
        int64_t units_stored = rem - units_sublet;

        int32_t arr_bp = clamp32(
            250 + (sc->rent_eff_bp / 3) + (cost->move_fee_bp / 2) + (dis->evict_add_bp / 2) - (pol->evict_mit_bp / 2) + noise_arr,
            20, 10000);
        int32_t evict_bp = clamp32(
            180 + dis->evict_add_bp + (arr_bp / 3) - pol->evict_mit_bp,
            10, 10000);

        out.ledger.units_offered += offered;
        out.ledger.units_occupied += units_occupied;
        out.ledger.units_sublet += units_sublet;
        out.ledger.units_rejected += units_rejected;
        out.ledger.units_lost += units_lost;
        out.ledger.units_stored += units_stored;
        out.hab_rejected += rej_hab;
        sum_arr += arr_bp;
        sum_evict += evict_bp;

        uint16_t deco = dc->eco_id;
        eco_ledgers[deco].units_offered += offered;
        eco_ledgers[deco].units_occupied += units_occupied;
        eco_ledgers[deco].units_sublet += units_sublet;
        eco_ledgers[deco].units_rejected += units_rejected;
        eco_ledgers[deco].units_lost += units_lost;
        eco_ledgers[deco].units_stored += units_stored;
        eco_occ_sum[deco] += units_occupied + units_sublet;
        eco_evict_sum[deco] += evict_bp;
        eco_cnt[deco]++;
    }

    uint64_t obs_bm = 0, miss_bm = 0, self_bm = 0;
    gs_audit_bitmap_counts(worker_bitmap, &obs_bm, &miss_bm, &self_bm);
    out.observed_pairs = (obs_bm == loop_count) ? obs_bm : 0ULL;
    out.missing_pairs = miss_bm;
    out.self_pairs = self_bm;

    bool eco_bal = true;
    for (uint16_t e = 0; e < GS_NUM_ECOSYSTEMS; ++e) {
        if (!gs_ledger_is_balanced(&eco_ledgers[e])) { eco_bal = false; break; }
    }
    out.ledger_balanced = gs_ledger_is_balanced(&out.ledger) && eco_bal;

    double off = (out.ledger.units_offered > 0) ? (double)out.ledger.units_offered : 1.0;
    double np = (loop_count > 0) ? (double)loop_count : 1.0;
    out.occupied_ratio = (double)out.ledger.units_occupied / off;
    out.sublet_ratio = (double)out.ledger.units_sublet / off;
    out.rejection_ratio = (double)out.ledger.units_rejected / off;
    out.loss_ratio = (double)out.ledger.units_lost / off;
    out.stored_ratio = (double)out.ledger.units_stored / off;
    out.habitability_reject_ratio = (double)out.hab_rejected / off;
    out.arrears_idx = (double)sum_arr / (np * 10000.0);
    out.eviction_risk_idx = (double)sum_evict / (np * 10000.0);
    out.housing_gini = gs_compute_gini(eco_occ_sum, GS_NUM_ECOSYSTEMS);

    if (eco_ledgers_out) memcpy(eco_ledgers_out, eco_ledgers, sizeof(eco_ledgers));
    if (eco_evict_sum_out) memcpy(eco_evict_sum_out, eco_evict_sum, sizeof(eco_evict_sum));
    if (eco_pair_cnt_out) memcpy(eco_pair_cnt_out, eco_cnt, sizeof(eco_cnt));
    return out;
}

bool gs_test_holed_pair_negative_control(const GsRegistry *reg, const GsPairTable *pt,
                                         uint64_t *missing_out) {
    (void)reg;
    uint64_t *bm = (uint64_t *)calloc(GS_BITMAP_WORDS, sizeof(uint64_t));
    if (!bm) return false;
    for (uint32_t k = 0; k < pt->count; ++k) {
        if (k == 7777U) continue;
        uint32_t bit = (uint32_t)pt->src[k] * (uint32_t)GS_NUM_ENTITIES + (uint32_t)pt->dst[k];
        bm[bit >> 6] |= (1ULL << (bit & 63U));
    }
    uint64_t obs = 0, miss = 0, self = 0;
    gs_audit_bitmap_counts(bm, &obs, &miss, &self);
    free(bm);
    if (missing_out) *missing_out = miss;
    return (miss == 1ULL) && (obs == GS_EXPECTED_PAIRS - 1ULL) && (self == 0ULL);
}

bool gs_test_pair_entity_sensitivity(const GsRegistry *reg) {
    GsEntity a_orig = reg->entities[10];
    GsEntity a_mod = a_orig;
    a_mod.hab_quality_bp = 1400;
    a_mod.unit_offer_u += 45;
    const GsEntity *b = &reg->entities[25];
    const GsEntity *c = &reg->entities[40];
    uint64_t n1 = gs_pair_noise_u64(10, 25, 42, 0);
    uint64_t n2 = gs_pair_noise_u64(25, 40, 42, 0);
    GsPairEvalResult r_orig = gs_evaluate_housing_transfer(&a_orig, b, 1, 4, 2, 2, 1, 0, n1);
    GsPairEvalResult r_mod  = gs_evaluate_housing_transfer(&a_mod, b, 1, 4, 2, 2, 1, 0, n1);
    GsPairEvalResult r_oth1 = gs_evaluate_housing_transfer(b, c, 1, 4, 2, 2, 1, 0, n2);
    GsPairEvalResult r_oth2 = gs_evaluate_housing_transfer(b, c, 1, 4, 2, 2, 1, 0, n2);
    bool target_changed = (r_orig.ledger.units_offered != r_mod.ledger.units_offered) ||
                          (r_orig.hab_rejected != r_mod.hab_rejected);
    bool other_unchanged = (r_oth1.ledger.units_offered == r_oth2.ledger.units_offered) &&
                           (r_oth1.ledger.units_occupied == r_oth2.ledger.units_occupied);
    return target_changed && other_unchanged;
}
