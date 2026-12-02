#include "pairs.h"
#include "eco_rules.h"
#include "rng.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    int32_t offer_base;
    int32_t demand_base;
    int32_t meta_eff_bp;
    int32_t clarity_eff_bp;
    int32_t exp_bp;
    int32_t leak_bp;
    int32_t eff_cap;
    int32_t sublic_bp;
    int32_t roy_bp;
    int32_t meta_req_bp;
    uint16_t eco_id;
    uint8_t territory_id;
    uint8_t rights_type;
    uint8_t rights_density;
    uint8_t ter_scope;
    int32_t ter_relax_bp;
} ShEntityScCache;

bool sh_pair_table_build(ShPairTable *pt) {
    memset(pt, 0, sizeof(*pt));
    pt->count = (uint32_t)SH_EXPECTED_PAIRS;
    pt->src = (uint16_t *)malloc((size_t)pt->count * sizeof(uint16_t));
    pt->dst = (uint16_t *)malloc((size_t)pt->count * sizeof(uint16_t));
    pt->step = (uint16_t *)malloc((size_t)pt->count * sizeof(uint16_t));
    if (!pt->src || !pt->dst || !pt->step) {
        sh_pair_table_free(pt);
        return false;
    }

    uint32_t idx = 0;
    for (uint16_t i = 0; i < SH_NUM_ENTITIES; ++i) {
        for (uint16_t j = 0; j < SH_NUM_ENTITIES; ++j) {
            if (i == j) continue;
            pt->src[idx] = i;
            pt->dst[idx] = j;
            pt->step[idx] = (uint16_t)(((uint32_t)i * 131U + (uint32_t)j * 17U) % SH_NUM_STEPS);
            idx++;
        }
    }
    return idx == pt->count;
}

void sh_pair_table_free(ShPairTable *pt) {
    free(pt->src);
    free(pt->dst);
    free(pt->step);
    memset(pt, 0, sizeof(*pt));
}

void sh_audit_bitmap_counts(const uint64_t *bitmap, uint64_t *observed_pairs,
                            uint64_t *missing_pairs, uint64_t *self_pairs) {
    uint64_t total_bits = 0;
    uint64_t self_bits = 0;

    for (size_t w = 0; w < SH_BITMAP_WORDS; ++w) {
        total_bits += (uint64_t)sh_popcount64(bitmap[w]);
    }
    for (uint32_t i = 0; i < SH_NUM_ENTITIES; ++i) {
        uint32_t bit = i * (uint32_t)SH_NUM_ENTITIES + i;
        if ((bitmap[bit >> 6] >> (bit & 63U)) & 1ULL) {
            self_bits++;
        }
    }
    uint64_t off_diag = total_bits - self_bits;
    if (observed_pairs) *observed_pairs = off_diag;
    if (missing_pairs) *missing_pairs = (SH_EXPECTED_PAIRS > off_diag) ? (SH_EXPECTED_PAIRS - off_diag) : 0ULL;
    if (self_pairs) *self_pairs = self_bits;
}

double sh_compute_gini(const int64_t *vals, int n) {
    if (n <= 1) return 0.0;
    int64_t sorted[SH_NUM_ECOSYSTEMS];
    if (n > SH_NUM_ECOSYSTEMS) n = SH_NUM_ECOSYSTEMS;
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
    if (g < 0.0) g = 0.0;
    if (g > 1.0) g = 1.0;
    return g;
}

static inline int32_t clamp32(int32_t v, int32_t lo, int32_t hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

static void build_entity_cache(const ShRegistry *reg, uint8_t dis_id, uint8_t qual_id,
                               uint8_t cost_id, uint8_t cap_id, uint8_t con_id, uint8_t pol_id,
                               ShEntityScCache cache[SH_NUM_ENTITIES]) {
    const ShDisruptionDef *dis = &k_disruptions[dis_id];
    const ShQualityDef *qual = &k_qualities[qual_id];
    const ShCostDef *cost = &k_costs[cost_id];
    const ShCapacityDef *cap = &k_capacities[cap_id];
    const ShContractDef *con = &k_contracts[con_id];
    const ShPolicyDef *pol = &k_policies[pol_id];

    for (uint16_t e = 0; e < SH_NUM_ENTITIES; ++e) {
        const ShEntity *ent = &reg->entities[e];
        const ShEcosystemDef *eco = &k_ecosystems[ent->eco_id];

        int32_t meta_eff = (ent->meta_quality_bp + qual->completeness_bp) / 2 +
                           pol->meta_boost_bp - dis->meta_pen_bp;
        int32_t clarity_eff = (ent->ownership_clarity_bp + qual->clarity_bp) / 2 +
                              (pol->meta_boost_bp * 2) / 3 - dis->meta_pen_bp / 2;

        ShEcoRuleOutcome er = sh_eval_eco_domain_rule(
            ent->eco_id, ent->rights_type, 1, meta_eff, clarity_eff, pol_id);

        cache[e].offer_base = ent->catalog_units;
        cache[e].demand_base = ent->demand_units;
        cache[e].meta_eff_bp = clamp32(meta_eff + er.meta_bonus_bp, 0, 10000);
        cache[e].clarity_eff_bp = clamp32(clarity_eff, 0, 10000);
        cache[e].exp_bp = clamp32(eco->expiry_bp + er.expiry_delta_bp + (con->term_strict_bp / 15) -
                                  (pol_id == 6 ? 180 : 0), 20, 3500);
        cache[e].leak_bp = clamp32(eco->leak_bp + er.leak_delta_bp + dis->piracy_add_bp -
                                   pol->piracy_mit_bp, 10, 4000);

        int64_t bcap = (int64_t)ent->clearance_cap_u + er.clear_cap_delta;
        if (bcap < 0) bcap = 0;
        int64_t ecap = (bcap * cap->cap_mult_bp) / 10000;
        ecap = (ecap * dis->cap_mult_bp) / 10000;
        int32_t cboost = 10000 + pol->clear_boost_bp;
        if (cboost < 1000) cboost = 1000;
        ecap = (ecap * cboost) / 10000;
        if (cap->cap_mult_bp == 0) ecap = 0;
        cache[e].eff_cap = (int32_t)ecap;

        int32_t sbp = eco->sublic_bp + er.sublic_delta_bp + pol->sublic_boost_bp;
        sbp = (int32_t)(((int64_t)sbp * con->sublic_allow_bp) / 10000);
        cache[e].sublic_bp = clamp32(sbp, 0, 8500);

        int32_t rbp = (ent->royalty_expect_bp * cost->royalty_mult_bp) / 10000;
        if (pol_id == 4) rbp = (rbp * 92 + 800 * 8) / 100;
        cache[e].roy_bp = rbp;

        cache[e].meta_req_bp = eco->meta_req_bp;
        cache[e].eco_id = ent->eco_id;
        cache[e].territory_id = ent->territory_id;
        cache[e].rights_type = ent->rights_type;
        cache[e].rights_density = eco->rights_density;
        cache[e].ter_scope = eco->ter_scope;
        cache[e].ter_relax_bp = er.territory_relax_bp;
    }
}

ShScenarioResult sh_evaluate_scenario_pairs(const ShRegistry *reg, const ShPairTable *pt,
                                            uint64_t *worker_bitmap,
                                            uint32_t scenario_id, uint32_t rep_id,
                                            uint8_t dis_id, uint8_t qual_id, uint8_t cost_id,
                                            uint8_t cap_id, uint8_t con_id, uint8_t pol_id,
                                            ShLicenseLedger *eco_ledgers_out,
                                            int64_t *eco_conflict_sum_out,
                                            int64_t *eco_pair_cnt_out) {
    ShScenarioResult out;
    memset(&out, 0, sizeof(out));
    out.scenario_id = scenario_id;
    out.dis_id = dis_id;
    out.qual_id = qual_id;
    out.cost_id = cost_id;
    out.cap_id = cap_id;
    out.con_id = con_id;
    out.pol_id = pol_id;
    out.expected_pairs = SH_EXPECTED_PAIRS;

    memset(worker_bitmap, 0, (size_t)SH_BITMAP_WORDS * sizeof(uint64_t));

    ShEntityScCache cache[SH_NUM_ENTITIES];
    build_entity_cache(reg, dis_id, qual_id, cost_id, cap_id, con_id, pol_id, cache);

    const ShDisruptionDef *dis = &k_disruptions[dis_id];
    const ShCostDef *cost = &k_costs[cost_id];
    const ShContractDef *con = &k_contracts[con_id];
    const ShPolicyDef *pol = &k_policies[pol_id];

    int32_t tx_fee_eff = cost->tx_fee_bp - (pol->cost_red_bp / 4);
    if (tx_fee_eff < 0) tx_fee_eff = 0;
    int32_t pol_dispute_mit = (dis_id == 0 && pol_id == 7) ? 0 : pol->dispute_mit_bp;

    int64_t eco_royalty[SH_NUM_ECOSYSTEMS] = {0};
    ShLicenseLedger eco_ledgers[SH_NUM_ECOSYSTEMS];
    int64_t eco_conf_sum[SH_NUM_ECOSYSTEMS] = {0};
    int64_t eco_cnt[SH_NUM_ECOSYSTEMS] = {0};
    memset(eco_ledgers, 0, sizeof(eco_ledgers));

    int64_t sum_dispute = 0;
    int64_t sum_leak = 0;
    int64_t sum_conflict = 0;
    uint64_t loop_count = 0;

    uint64_t sc_mix = ((uint64_t)scenario_id + 1ULL) * 0xBF58476D1CE4E5B9ULL ^
                      ((uint64_t)rep_id + 1ULL) * 0x94D049BB133111EBULL;

    for (uint32_t k = 0; k < pt->count; ++k) {
        uint16_t s = pt->src[k];
        uint16_t d = pt->dst[k];
        uint32_t bit = (uint32_t)s * (uint32_t)SH_NUM_ENTITIES + (uint32_t)d;
        worker_bitmap[bit >> 6] |= (1ULL << (bit & 63U));
        loop_count++;

        const ShEntityScCache *sc = &cache[s];
        const ShEntityScCache *dc = &cache[d];

        uint64_t x = (((uint64_t)s << 32) | (uint64_t)d) ^ sc_mix;
        x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ULL;
        x = (x ^ (x >> 27)) * 0x94D049BB133111EBULL;
        uint64_t noise = x ^ (x >> 31);

        int32_t noise_offer = (int32_t)(((noise & 255ULL) * 21ULL) >> 8) - 10;
        int32_t noise_meta = (int32_t)((((noise >> 8) & 1023ULL) * 401ULL) >> 10) - 200;
        int32_t noise_disp = (int32_t)((((noise >> 18) & 1023ULL) * 301ULL) >> 10) - 150;

        int64_t base_off = ((int64_t)sc->offer_base + (int64_t)dc->demand_base) / 2 + noise_offer;
        if (base_off < 0) base_off = 0;
        int64_t offered = (base_off * dis->offer_mult_bp) / 10000;
        if (offered <= 0) continue;

        /* 1. Independent loss: expiry + piracy leakage */
        int64_t lost_exp = (offered * sc->exp_bp) / 10000;
        int64_t lost_leak = (offered * dc->leak_bp) / 10000;
        int64_t units_lost = lost_exp + lost_leak;
        if (units_lost > offered) units_lost = offered;
        int64_t avail = offered - units_lost;

        /* 2. Independent rejection: rights conflict + territory mismatch */
        int32_t meta_eff = clamp32(sc->meta_eff_bp + noise_meta, 0, 10000);
        int32_t meta_def = dc->meta_req_bp - meta_eff;
        int32_t clar_def = (dc->meta_req_bp - 400) - sc->clarity_eff_bp;
        int32_t rights_rej_bp = 0;
        if (meta_def > 0) rights_rej_bp += (meta_def * 55) / 100;
        if (clar_def > 0) rights_rej_bp += (clar_def * 45) / 100;
        if (dc->rights_density == 2) rights_rej_bp += 650;
        else if (dc->rights_density == 1) rights_rej_bp += 250;
        if (pol_id == 3) rights_rej_bp -= 700;
        rights_rej_bp = clamp32(rights_rej_bp, 0, 7500);

        int32_t ter_rej_bp = 0;
        if (sc->territory_id != dc->territory_id) {
            if (dc->ter_scope < 2) {
                ter_rej_bp = (con->ter_lock_bp * 45) / 100 - pol->ter_relax_bp - dc->ter_relax_bp;
            } else {
                ter_rej_bp = (con->ter_lock_bp * 18) / 100 - pol->ter_relax_bp / 2;
            }
        }
        if (sc->rights_type != dc->rights_type && ((sc->rights_type + dc->rights_type) % 3 == 0)) {
            ter_rej_bp += 320;
        }
        ter_rej_bp = clamp32(ter_rej_bp, 0, 6000);

        int64_t rej_rights = (avail * rights_rej_bp) / 10000;
        int64_t rej_ter = (avail * ter_rej_bp) / 10000;
        int64_t units_rejected = rej_rights + rej_ter;
        if (units_rejected > avail) {
            if (units_rejected > 0) {
                rej_rights = (avail * rej_rights) / units_rejected;
            }
            units_rejected = avail;
        }
        int64_t clearable = avail - units_rejected;

        /* 3. Independent clearance & sublicense */
        int64_t units_licensed = (clearable < dc->eff_cap) ? clearable : dc->eff_cap;
        int64_t rem = clearable - units_licensed;
        int64_t cap_sublic = (rem * dc->sublic_bp) / 10000;
        int64_t units_sublicensed = (rem < cap_sublic) ? rem : cap_sublic;
        int64_t units_queued = rem - units_sublicensed;

        int64_t cleared = units_licensed + units_sublicensed;
        int64_t tx_k = (cleared * tx_fee_eff) / 100;
        int64_t roy_k = (cleared * sc->roy_bp) / 100;

        int32_t disp_bp = clamp32(450 + dis->dispute_add_bp + (rights_rej_bp / 4) +
                                  (ter_rej_bp / 5) - pol_dispute_mit + noise_disp, 20, 10000);
        int32_t conf_bp = clamp32((disp_bp * 6 + cost->tx_fee_bp * 2 +
                                   (10000 - sc->clarity_eff_bp) * 2) / 10, 0, 10000);

        out.ledger.units_offered += offered;
        out.ledger.units_licensed += units_licensed;
        out.ledger.units_sublicensed += units_sublicensed;
        out.ledger.units_rejected += units_rejected;
        out.ledger.units_lost += units_lost;
        out.ledger.units_queued += units_queued;
        out.rights_conflict_rejected += rej_rights;
        out.tx_cost_k += tx_k;
        out.royalty_earned_k += roy_k;
        sum_dispute += disp_bp;
        sum_leak += dc->leak_bp;
        sum_conflict += conf_bp;

        uint16_t deco = dc->eco_id;
        eco_ledgers[deco].units_offered += offered;
        eco_ledgers[deco].units_licensed += units_licensed;
        eco_ledgers[deco].units_sublicensed += units_sublicensed;
        eco_ledgers[deco].units_rejected += units_rejected;
        eco_ledgers[deco].units_lost += units_lost;
        eco_ledgers[deco].units_queued += units_queued;
        eco_royalty[deco] += roy_k;
        eco_conf_sum[deco] += conf_bp;
        eco_cnt[deco]++;
    }

    uint64_t obs_bm = 0, miss_bm = 0, self_bm = 0;
    sh_audit_bitmap_counts(worker_bitmap, &obs_bm, &miss_bm, &self_bm);
    out.observed_pairs = (obs_bm == loop_count) ? obs_bm : 0ULL;
    out.missing_pairs = miss_bm;
    out.self_pairs = self_bm;

    bool eco_bal = true;
    for (uint16_t e = 0; e < SH_NUM_ECOSYSTEMS; ++e) {
        if (!sh_ledger_is_balanced(&eco_ledgers[e])) {
            eco_bal = false;
            break;
        }
    }
    out.ledger_balanced = sh_ledger_is_balanced(&out.ledger) && eco_bal;

    double off = (out.ledger.units_offered > 0) ? (double)out.ledger.units_offered : 1.0;
    double n_pairs = (loop_count > 0) ? (double)loop_count : 1.0;
    out.licensed_ratio = (double)out.ledger.units_licensed / off;
    out.sublicense_ratio = (double)out.ledger.units_sublicensed / off;
    out.rejection_ratio = (double)out.ledger.units_rejected / off;
    out.loss_ratio = (double)out.ledger.units_lost / off;
    out.queued_ratio = (double)out.ledger.units_queued / off;
    out.rights_conflict_reject_ratio = (double)out.rights_conflict_rejected / off;
    out.royalty_leakage_idx = (double)sum_leak / (n_pairs * 10000.0);
    out.dispute_idx = (double)sum_dispute / (n_pairs * 10000.0);
    out.owner_platform_conflict_idx = (double)sum_conflict / (n_pairs * 10000.0);
    out.transaction_cost_k = (double)out.tx_cost_k / 1000.0;
    out.royalty_gini = sh_compute_gini(eco_royalty, SH_NUM_ECOSYSTEMS);

    double health = 0.45 * (out.licensed_ratio + 0.6 * out.sublicense_ratio)
                  + 0.30 * (1.0 - out.rejection_ratio - out.loss_ratio)
                  + 0.25 * (1.0 - out.dispute_idx) * (1.0 - 0.5 * out.royalty_gini);
    if (health < 0.0) health = 0.0;
    if (health > 1.0) health = 1.0;
    out.federation_health_score = health;

    if (eco_ledgers_out) memcpy(eco_ledgers_out, eco_ledgers, sizeof(eco_ledgers));
    if (eco_conflict_sum_out) memcpy(eco_conflict_sum_out, eco_conf_sum, sizeof(eco_conf_sum));
    if (eco_pair_cnt_out) memcpy(eco_pair_cnt_out, eco_cnt, sizeof(eco_cnt));

    return out;
}

bool sh_test_holed_pair_negative_control(const ShRegistry *reg, const ShPairTable *pt,
                                         uint64_t *missing_out) {
    (void)reg;
    uint64_t *bm = (uint64_t *)calloc(SH_BITMAP_WORDS, sizeof(uint64_t));
    if (!bm) return false;

    for (uint32_t k = 0; k < pt->count; ++k) {
        if (k == 12345U) continue;
        uint32_t bit = (uint32_t)pt->src[k] * (uint32_t)SH_NUM_ENTITIES + (uint32_t)pt->dst[k];
        bm[bit >> 6] |= (1ULL << (bit & 63U));
    }

    uint64_t obs = 0, miss = 0, self = 0;
    sh_audit_bitmap_counts(bm, &obs, &miss, &self);
    free(bm);
    if (missing_out) *missing_out = miss;
    return (miss == 1ULL) && (obs == SH_EXPECTED_PAIRS - 1ULL) && (self == 0ULL);
}

bool sh_test_pair_entity_sensitivity(const ShRegistry *reg) {
    ShEntity a_orig = reg->entities[10];
    ShEntity a_mod = a_orig;
    a_mod.meta_quality_bp = 1200;
    a_mod.catalog_units += 40;

    const ShEntity *b = &reg->entities[25];
    const ShEntity *c = &reg->entities[40];

    uint64_t n1 = sh_pair_noise_u64(10, 25, 42, 0);
    uint64_t n2 = sh_pair_noise_u64(25, 40, 42, 0);

    ShPairEvalResult r_orig = sh_evaluate_license_transfer(&a_orig, b, 1, 5, 2, 2, 1, 0, n1);
    ShPairEvalResult r_mod  = sh_evaluate_license_transfer(&a_mod, b, 1, 5, 2, 2, 1, 0, n1);
    ShPairEvalResult r_other1 = sh_evaluate_license_transfer(b, c, 1, 5, 2, 2, 1, 0, n2);
    ShPairEvalResult r_other2 = sh_evaluate_license_transfer(b, c, 1, 5, 2, 2, 1, 0, n2);

    bool target_changed = (r_orig.ledger.units_offered != r_mod.ledger.units_offered) ||
                          (r_orig.rights_conflict_rejected != r_mod.rights_conflict_rejected);
    bool other_unchanged = (r_other1.ledger.units_offered == r_other2.ledger.units_offered) &&
                           (r_other1.ledger.units_licensed == r_other2.ledger.units_licensed);
    return target_changed && other_unchanged;
}
