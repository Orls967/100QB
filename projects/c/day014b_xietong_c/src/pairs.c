#include "pairs.h"
#include "eco_rules.h"
#include "rng.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    int32_t offer_base;
    int32_t demand_base;
    int32_t sir_eff_bp;
    int32_t guard_bp;
    int32_t atten_bp;
    int32_t eff_cap;
    int32_t share_bp;
    int32_t sir_req_bp;
    uint16_t eco_id;
    uint8_t band_zone;
    uint8_t service_class;
} XtEntityScCache;

static inline int32_t clamp32(int32_t v, int32_t lo, int32_t hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

bool xt_pair_table_build(XtPairTable *pt) {
    memset(pt, 0, sizeof(*pt));
    pt->count = (uint32_t)XT_EXPECTED_PAIRS;
    pt->src = (uint16_t *)malloc((size_t)pt->count * sizeof(uint16_t));
    pt->dst = (uint16_t *)malloc((size_t)pt->count * sizeof(uint16_t));
    pt->step = (uint16_t *)malloc((size_t)pt->count * sizeof(uint16_t));
    if (!pt->src || !pt->dst || !pt->step) {
        xt_pair_table_free(pt);
        return false;
    }

    uint32_t idx = 0;
    for (uint16_t i = 0; i < XT_NUM_ENTITIES; ++i) {
        for (uint16_t j = 0; j < XT_NUM_ENTITIES; ++j) {
            if (i == j) continue;
            pt->src[idx] = i;
            pt->dst[idx] = j;
            pt->step[idx] = (uint16_t)(((uint32_t)i * 73U + (uint32_t)j * 19U) % XT_NUM_STEPS);
            idx++;
        }
    }
    return idx == pt->count;
}

void xt_pair_table_free(XtPairTable *pt) {
    free(pt->src);
    free(pt->dst);
    free(pt->step);
    memset(pt, 0, sizeof(*pt));
}

void xt_audit_bitmap_counts(const uint64_t *bitmap, uint64_t *observed_pairs,
                            uint64_t *missing_pairs, uint64_t *self_pairs) {
    uint64_t total_bits = 0, self_bits = 0;
    for (size_t w = 0; w < XT_BITMAP_WORDS; ++w) {
        total_bits += (uint64_t)xt_popcount64(bitmap[w]);
    }
    for (uint32_t i = 0; i < XT_NUM_ENTITIES; ++i) {
        uint32_t bit = i * (uint32_t)XT_NUM_ENTITIES + i;
        if ((bitmap[bit >> 6] >> (bit & 63U)) & 1ULL) self_bits++;
    }
    uint64_t off_diag = total_bits - self_bits;
    if (observed_pairs) *observed_pairs = off_diag;
    if (missing_pairs) *missing_pairs = (XT_EXPECTED_PAIRS > off_diag) ? (XT_EXPECTED_PAIRS - off_diag) : 0ULL;
    if (self_pairs) *self_pairs = self_bits;
}

double xt_compute_gini(const int64_t *vals, int n) {
    if (n <= 1) return 0.0;
    int64_t sorted[XT_NUM_ECOSYSTEMS];
    if (n > XT_NUM_ECOSYSTEMS) n = XT_NUM_ECOSYSTEMS;
    int64_t sum = 0;
    for (int i = 0; i < n; ++i) {
        sorted[i] = vals[i] < 0 ? 0 : vals[i];
        sum += sorted[i];
    }
    if (sum <= 0) return 0.0;
    for (int i = 1; i < n; ++i) {
        int64_t key = sorted[i];
        int j = i - 1;
        while (j >= 0 && sorted[j] > key) {
            sorted[j + 1] = sorted[j];
            j--;
        }
        sorted[j + 1] = key;
    }
    double num = 0.0;
    for (int i = 0; i < n; ++i) {
        num += (double)(2 * (i + 1) - n - 1) * (double)sorted[i];
    }
    double g = num / ((double)n * (double)sum);
    return (g < 0.0) ? 0.0 : (g > 1.0 ? 1.0 : g);
}

static void build_entity_cache(const XtRegistry *reg, uint8_t dis_id, uint8_t sig_id,
                               uint8_t cap_id, uint8_t con_id, uint8_t pol_id,
                               XtEntityScCache cache[XT_NUM_ENTITIES]) {
    const XtDisruptionDef *dis = &k_disruptions[dis_id];
    const XtSignalDef *sig = &k_signals[sig_id];
    const XtCapacityDef *cap = &k_capacities[cap_id];
    const XtContractDef *con = &k_contracts[con_id];
    const XtPolicyDef *pol = &k_policies[pol_id];

    int32_t cap_boost = (dis_id == 0 && pol_id == 5) ? 0 : pol->cap_boost_bp;
    int32_t sir_boost = (dis_id == 0 && pol_id == 5) ? 0 : pol->sir_boost_bp;
    int32_t guard_add = (dis_id == 0 && pol_id == 5) ? 0 : pol->guard_add_bp;
    int32_t share_boost = (dis_id == 0 && pol_id == 5) ? 0 : pol->share_boost_bp;

    for (uint16_t e = 0; e < XT_NUM_ENTITIES; ++e) {
        const XtEntity *ent = &reg->entities[e];
        const XtEcosystemDef *eco = &k_ecosystems[ent->eco_id];

        int32_t sir_eff = (ent->sir_quality_bp + sig->sir_bp) / 2 + sir_boost - dis->sir_pen_bp;
        int32_t pwr_eff = ent->tx_power_bp - (pol->power_cap_bp / 3);
        XtEcoRuleOutcome er = xt_eval_eco_domain_rule(
            ent->eco_id, ent->service_class, 1, sir_eff, pwr_eff, pol_id);

        cache[e].offer_base = ent->slot_offer_u;
        cache[e].demand_base = ent->slot_demand_u;
        cache[e].sir_eff_bp = clamp32(sir_eff + er.sir_bonus_bp, 0, 10000);
        cache[e].guard_bp = clamp32(eco->guard_bp + er.guard_delta_bp + guard_add, 20, 3500);
        cache[e].atten_bp = clamp32(eco->atten_bp + er.atten_delta_bp + dis->noise_add_bp - (sir_boost / 4), 20, 4000);

        int64_t bcap = (int64_t)ent->band_cap_u + er.cap_delta_u;
        if (bcap < 0) bcap = 0;
        int64_t ecap = (bcap * cap->cap_mult_bp) / 10000;
        ecap = (ecap * dis->cap_mult_bp) / 10000;
        int32_t cb = 10000 + cap_boost;
        if (cb < 1000) cb = 1000;
        ecap = (ecap * cb) / 10000;
        if (cap->cap_mult_bp == 0) ecap = 0;
        cache[e].eff_cap = (int32_t)ecap;

        int32_t sbp = eco->share_bp + er.share_delta_bp + share_boost;
        sbp = (int32_t)(((int64_t)sbp * con->share_allow_bp) / 10000);
        cache[e].share_bp = clamp32(sbp, 0, 8500);

        cache[e].sir_req_bp = eco->sir_req_bp;
        cache[e].eco_id = ent->eco_id;
        cache[e].band_zone = ent->band_zone;
        cache[e].service_class = ent->service_class;
    }
}

XtScenarioResult xt_evaluate_scenario_pairs(const XtRegistry *reg, const XtPairTable *pt,
                                            uint64_t *worker_bitmap,
                                            uint32_t scenario_id, uint32_t rep_id,
                                            uint8_t dis_id, uint8_t sig_id, uint8_t cost_id,
                                            uint8_t cap_id, uint8_t con_id, uint8_t pol_id,
                                            XtChannelLedger *eco_ledgers_out,
                                            int64_t *eco_interf_sum_out,
                                            int64_t *eco_pair_cnt_out) {
    XtScenarioResult out;
    memset(&out, 0, sizeof(out));
    out.scenario_id = scenario_id;
    out.dis_id = dis_id;
    out.sig_id = sig_id;
    out.cost_id = cost_id;
    out.cap_id = cap_id;
    out.con_id = con_id;
    out.pol_id = pol_id;
    out.expected_pairs = XT_EXPECTED_PAIRS;

    memset(worker_bitmap, 0, (size_t)XT_BITMAP_WORDS * sizeof(uint64_t));

    XtEntityScCache cache[XT_NUM_ENTITIES];
    build_entity_cache(reg, dis_id, sig_id, cap_id, con_id, pol_id, cache);

    const XtDisruptionDef *dis = &k_disruptions[dis_id];
    const XtSignalDef *sig = &k_signals[sig_id];
    const XtCostDef *cost = &k_costs[cost_id];
    const XtContractDef *con = &k_contracts[con_id];
    const XtPolicyDef *pol = &k_policies[pol_id];

    int32_t sir_boost = (dis_id == 0 && pol_id == 5) ? 0 : pol->sir_boost_bp;
    int32_t guard_add = (dis_id == 0 && pol_id == 5) ? 0 : pol->guard_add_bp;

    int64_t eco_used_sum[XT_NUM_ECOSYSTEMS] = {0};
    XtChannelLedger eco_ledgers[XT_NUM_ECOSYSTEMS];
    int64_t eco_interf_sum[XT_NUM_ECOSYSTEMS] = {0};
    int64_t eco_cnt[XT_NUM_ECOSYSTEMS] = {0};
    memset(eco_ledgers, 0, sizeof(eco_ledgers));

    int64_t sum_interf = 0, sum_dispute = 0;
    uint64_t loop_count = 0;
    uint64_t sc_mix = ((uint64_t)scenario_id + 1ULL) * 0xBF58476D1CE4E5B9ULL ^
                      ((uint64_t)rep_id + 1ULL) * 0x94D049BB133111EBULL;

    for (uint32_t k = 0; k < pt->count; ++k) {
        uint16_t s = pt->src[k];
        uint16_t d = pt->dst[k];
        uint32_t bit = (uint32_t)s * (uint32_t)XT_NUM_ENTITIES + (uint32_t)d;
        worker_bitmap[bit >> 6] |= (1ULL << (bit & 63U));
        loop_count++;

        const XtEntityScCache *sc = &cache[s];
        const XtEntityScCache *dc = &cache[d];

        uint64_t x = (((uint64_t)s << 32) | (uint64_t)d) ^ sc_mix;
        x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ULL;
        x = (x ^ (x >> 27)) * 0x94D049BB133111EBULL;
        uint64_t noise = x ^ (x >> 31);

        int32_t noise_off = (int32_t)(((noise & 255ULL) * 21ULL) >> 8) - 10;
        int32_t noise_sir = (int32_t)((((noise >> 8) & 1023ULL) * 401ULL) >> 10) - 200;
        int32_t noise_disp = (int32_t)((((noise >> 18) & 1023ULL) * 301ULL) >> 10) - 150;

        int64_t base_off = ((int64_t)sc->offer_base + (int64_t)dc->demand_base) / 2 + noise_off;
        if (base_off < 0) base_off = 0;
        int64_t offered = (base_off * dis->offer_mult_bp) / 10000;
        if (offered <= 0) continue;

        int64_t lost_guard = (offered * sc->guard_bp) / 10000;
        int64_t lost_atten = (offered * dc->atten_bp) / 10000;
        int64_t units_lost = lost_guard + lost_atten;
        if (units_lost > offered) units_lost = offered;
        int64_t avail = offered - units_lost;

        int32_t sir_eff = clamp32(sc->sir_eff_bp + noise_sir, 0, 10000);
        int32_t sir_def = dc->sir_req_bp - sir_eff;
        int32_t interf_rej_bp = (sir_def > 0) ? (sir_def * 65) / 100 : 0;
        uint8_t zm = (sc->band_zone == dc->band_zone);
        if (zm && sc->service_class != dc->service_class) interf_rej_bp += 380;
        if (pol_id == 7) interf_rej_bp -= 600;
        interf_rej_bp = clamp32(interf_rej_bp, 0, 7500);

        int32_t rights_rej_bp = zm ? 80 : (con->excl_lock_bp * 35) / 100;
        rights_rej_bp = clamp32(rights_rej_bp, 0, 5000);

        int64_t rej_interf = (avail * interf_rej_bp) / 10000;
        int64_t rej_rights = (avail * rights_rej_bp) / 10000;
        int64_t units_rejected = rej_interf + rej_rights;
        if (units_rejected > avail) {
            if (units_rejected > 0) rej_interf = (avail * rej_interf) / units_rejected;
            units_rejected = avail;
        }
        int64_t clearable = avail - units_rejected;

        int64_t units_used = (clearable < dc->eff_cap) ? clearable : dc->eff_cap;
        int64_t rem = clearable - units_used;
        int64_t cap_share = (rem * dc->share_bp) / 10000;
        int64_t units_shared = (rem < cap_share) ? rem : cap_share;
        int64_t units_stored = rem - units_shared;

        int32_t interf_bp = clamp32(
            sig->noise_floor_bp + dis->noise_add_bp + (interf_rej_bp / 2) - (sir_boost / 2) - (guard_add / 2),
            50, 10000);
        int32_t disp_bp = clamp32(
            400 + dis->dispute_add_bp + (interf_bp / 4) + pol->dispute_delta_bp + noise_disp,
            20, 10000);

        out.ledger.units_offered += offered;
        out.ledger.units_used += units_used;
        out.ledger.units_shared += units_shared;
        out.ledger.units_rejected += units_rejected;
        out.ledger.units_lost += units_lost;
        out.ledger.units_stored += units_stored;
        out.interference_rejected += rej_interf;
        out.coord_cost_k += ((units_used + units_shared) * cost->coord_fee_bp) / 100;
        sum_interf += interf_bp;
        sum_dispute += disp_bp;

        uint16_t deco = dc->eco_id;
        eco_ledgers[deco].units_offered += offered;
        eco_ledgers[deco].units_used += units_used;
        eco_ledgers[deco].units_shared += units_shared;
        eco_ledgers[deco].units_rejected += units_rejected;
        eco_ledgers[deco].units_lost += units_lost;
        eco_ledgers[deco].units_stored += units_stored;
        eco_used_sum[deco] += units_used + units_shared;
        eco_interf_sum[deco] += interf_bp;
        eco_cnt[deco]++;
    }

    uint64_t obs_bm = 0, miss_bm = 0, self_bm = 0;
    xt_audit_bitmap_counts(worker_bitmap, &obs_bm, &miss_bm, &self_bm);
    out.observed_pairs = (obs_bm == loop_count) ? obs_bm : 0ULL;
    out.missing_pairs = miss_bm;
    out.self_pairs = self_bm;

    bool eco_bal = true;
    for (uint16_t e = 0; e < XT_NUM_ECOSYSTEMS; ++e) {
        if (!xt_ledger_is_balanced(&eco_ledgers[e])) { eco_bal = false; break; }
    }
    out.ledger_balanced = xt_ledger_is_balanced(&out.ledger) && eco_bal;

    double off = (out.ledger.units_offered > 0) ? (double)out.ledger.units_offered : 1.0;
    double np = (loop_count > 0) ? (double)loop_count : 1.0;
    out.used_ratio = (double)out.ledger.units_used / off;
    out.shared_ratio = (double)out.ledger.units_shared / off;
    out.rejection_ratio = (double)out.ledger.units_rejected / off;
    out.loss_ratio = (double)out.ledger.units_lost / off;
    out.stored_ratio = (double)out.ledger.units_stored / off;
    out.interference_reject_ratio = (double)out.interference_rejected / off;
    out.interference_idx = (double)sum_interf / (np * 10000.0);
    out.dispute_idx = (double)sum_dispute / (np * 10000.0);
    out.spectrum_gini = xt_compute_gini(eco_used_sum, XT_NUM_ECOSYSTEMS);

    if (eco_ledgers_out) memcpy(eco_ledgers_out, eco_ledgers, sizeof(eco_ledgers));
    if (eco_interf_sum_out) memcpy(eco_interf_sum_out, eco_interf_sum, sizeof(eco_interf_sum));
    if (eco_pair_cnt_out) memcpy(eco_pair_cnt_out, eco_cnt, sizeof(eco_cnt));
    return out;
}

bool xt_test_holed_pair_negative_control(const XtRegistry *reg, const XtPairTable *pt,
                                         uint64_t *missing_out) {
    (void)reg;
    uint64_t *bm = (uint64_t *)calloc(XT_BITMAP_WORDS, sizeof(uint64_t));
    if (!bm) return false;
    for (uint32_t k = 0; k < pt->count; ++k) {
        if (k == 5432U) continue;
        uint32_t bit = (uint32_t)pt->src[k] * (uint32_t)XT_NUM_ENTITIES + (uint32_t)pt->dst[k];
        bm[bit >> 6] |= (1ULL << (bit & 63U));
    }
    uint64_t obs = 0, miss = 0, self = 0;
    xt_audit_bitmap_counts(bm, &obs, &miss, &self);
    free(bm);
    if (missing_out) *missing_out = miss;
    return (miss == 1ULL) && (obs == XT_EXPECTED_PAIRS - 1ULL) && (self == 0ULL);
}

bool xt_test_pair_entity_sensitivity(const XtRegistry *reg) {
    XtEntity a_orig = reg->entities[10];
    XtEntity a_mod = a_orig;
    a_mod.sir_quality_bp = 1500;
    a_mod.slot_offer_u += 45;
    const XtEntity *b = &reg->entities[25];
    const XtEntity *c = &reg->entities[40];
    uint64_t n1 = xt_pair_noise_u64(10, 25, 42, 0);
    uint64_t n2 = xt_pair_noise_u64(25, 40, 42, 0);
    XtPairEvalResult r_orig = xt_evaluate_channel_transfer(&a_orig, b, 1, 4, 2, 2, 1, 0, n1);
    XtPairEvalResult r_mod  = xt_evaluate_channel_transfer(&a_mod, b, 1, 4, 2, 2, 1, 0, n1);
    XtPairEvalResult r_oth1 = xt_evaluate_channel_transfer(b, c, 1, 4, 2, 2, 1, 0, n2);
    XtPairEvalResult r_oth2 = xt_evaluate_channel_transfer(b, c, 1, 4, 2, 2, 1, 0, n2);
    bool target_changed = (r_orig.ledger.units_offered != r_mod.ledger.units_offered) ||
                          (r_orig.interference_rejected != r_mod.interference_rejected);
    bool other_unchanged = (r_oth1.ledger.units_offered == r_oth2.ledger.units_offered) &&
                           (r_oth1.ledger.units_used == r_oth2.ledger.units_used);
    return target_changed && other_unchanged;
}
