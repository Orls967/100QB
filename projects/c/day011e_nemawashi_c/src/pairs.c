#include "pairs.h"
#include "rng.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

AllPairsTables *alloc_all_pairs_tables(const EntitySpec ents[NUM_ENTITIES], const int32_t role_compat[NUM_ROLES][NUM_ROLES]) {
    AllPairsTables *t = (AllPairsTables *)calloc(1, sizeof(AllPairsTables));
    size_t n = (size_t)EXPECTED_DIRECTED_PAIRS;
    t->pair_from        = (int16_t *)malloc(n * sizeof(int16_t));
    t->pair_to          = (int16_t *)malloc(n * sizeof(int16_t));
    t->pair_step        = (int16_t *)malloc(n * sizeof(int16_t));
    t->eco_from         = (int16_t *)malloc(n * sizeof(int16_t));
    t->eco_to           = (int16_t *)malloc(n * sizeof(int16_t));
    t->same_eco         = (uint8_t *)malloc(n * sizeof(uint8_t));
    t->compat_bp        = (int32_t *)malloc(n * sizeof(int32_t));
    t->base_offer       = (int32_t *)malloc(n * sizeof(int32_t));
    t->base_noise_ppm   = (int32_t *)malloc(n * sizeof(int32_t));
    t->tol_ppm          = (int32_t *)malloc(n * sizeof(int32_t));
    t->yield_bp         = (int32_t *)malloc(n * sizeof(int32_t));
    t->degrade_bp       = (int32_t *)malloc(n * sizeof(int32_t));
    t->cap_units        = (int32_t *)malloc(n * sizeof(int32_t));
    t->direct_align_bp  = (int32_t *)malloc(n * sizeof(int32_t));
    t->trans_cost       = (int32_t *)malloc(n * sizeof(int32_t));
    t->sec_impact_per_k = (int32_t *)malloc(n * sizeof(int32_t));
    t->pair_jitter_bp   = (int32_t *)malloc(n * sizeof(int32_t));

    size_t idx = 0;
    for (int i = 0; i < NUM_ENTITIES; i++) {
        for (int j = 0; j < NUM_ENTITIES; j++) {
            if (i == j) continue;
            int ef = ents[i].eco_id;
            int et = ents[j].eco_id;
            int same = (ef == et) ? 1 : 0;

            t->pair_from[idx] = (int16_t)i;
            t->pair_to[idx]   = (int16_t)j;
            t->pair_step[idx] = (int16_t)(((int64_t)i * 41LL + (int64_t)j * 17LL + (int64_t)idx) % NUM_STEPS);
            t->eco_from[idx]  = (int16_t)ef;
            t->eco_to[idx]    = (int16_t)et;
            t->same_eco[idx]  = (uint8_t)same;

            int32_t c = role_compat[ents[i].role_idx][ents[j].role_idx];
            int syn = ((ECOSYSTEMS[ef].synergy_mask >> et) & 1U) ? 1 : 0;
            if (same) c += 1200;
            else if (syn) c += 450;
            else c -= 1600;
            if (c < 1500) c = 1500;
            if (c > 9950) c = 9950;
            t->compat_bp[idx] = c;

            uint64_t h = ((uint64_t)i * 0x9E3779B97F4A7C15ULL) ^ ((uint64_t)j * 0xBF58476D1CE4E5B9ULL);
            h ^= (h >> 29);

            t->pair_jitter_bp[idx]   = (int32_t)(h % 1401ULL) - 700;
            t->base_offer[idx]       = 210 + (int32_t)((h >> 12) % 440ULL);
            int32_t nc = (int32_t)(ECOSYSTEMS[ef].base_reject_thresh_ppm * 0.36) + (int32_t)((h >> 20) % 850ULL) - 320;
            t->base_noise_ppm[idx]   = nc < 100 ? 100 : nc;
            t->tol_ppm[idx]          = ents[j].qual_tol_ppm;
            t->yield_bp[idx]         = ECOSYSTEMS[ef].base_yield_bp;
            t->degrade_bp[idx]       = ECOSYSTEMS[ef].base_degrade_bp;
            /* Calibrated capacity slice so tight capacity triggers buffering/stored > 0 */
            t->cap_units[idx]        = 190 + (ents[j].capacity_units / 6) + (int32_t)((h >> 28) % 210ULL);
            int32_t da               = (same ? 3900 : 2300) + ((ents[j].role_idx % 10) * 160);
            t->direct_align_bp[idx]  = da > 7500 ? 7500 : da;
            int32_t dist_pen         = same ? 16 : (48 + abs(ef - et) * 3);
            t->trans_cost[idx]       = (ents[i].unit_cost + ents[j].unit_cost) / 2 + dist_pen;
            t->sec_impact_per_k[idx] = ECOSYSTEMS[ef].base_impact_per_k;

            idx++;
        }
    }
    return t;
}

void free_all_pairs_tables(AllPairsTables *t) {
    if (!t) return;
    free(t->pair_from); free(t->pair_to); free(t->pair_step);
    free(t->eco_from); free(t->eco_to); free(t->same_eco);
    free(t->compat_bp); free(t->base_offer); free(t->base_noise_ppm);
    free(t->tol_ppm); free(t->yield_bp); free(t->degrade_bp);
    free(t->cap_units); free(t->direct_align_bp); free(t->trans_cost);
    free(t->sec_impact_per_k); free(t->pair_jitter_bp);
    free(t);
}

BitmapAudit audit_pairs_bitmap(const AllPairsTables *t) {
    size_t n_bits = (size_t)NUM_ENTITIES * (size_t)NUM_ENTITIES;
    size_t n_words = (n_bits + 63U) / 64U;
    uint64_t *bits = (uint64_t *)calloc(n_words, sizeof(uint64_t));
    int32_t self_p = 0;

    for (int32_t idx = 0; idx < EXPECTED_DIRECTED_PAIRS; idx++) {
        int32_t i = t->pair_from[idx];
        int32_t j = t->pair_to[idx];
        if (i == j) self_p++;
        size_t flat = (size_t)i * (size_t)NUM_ENTITIES + (size_t)j;
        bits[flat >> 6] |= (1ULL << (flat & 63U));
    }

    int32_t obs = 0;
    for (size_t w = 0; w < n_words; w++) {
        obs += __builtin_popcountll(bits[w]);
    }
    free(bits);

    BitmapAudit a;
    a.expected_pairs = EXPECTED_DIRECTED_PAIRS;
    a.observed_pairs = obs;
    a.missing_pairs = EXPECTED_DIRECTED_PAIRS - obs;
    a.self_pairs = self_p;
    return a;
}

ScenarioResult evaluate_scenario_pairs(
    const AllPairsTables *t,
    uint32_t sc_id,
    int dis_id,
    int qual_id,
    int cost_id,
    int cap_id,
    int cont_id,
    int pol_id
) {
    ScenarioResult res;
    memset(&res, 0, sizeof(res));
    res.sc_id = sc_id;
    res.dis_id = dis_id;
    res.qual_id = qual_id;
    res.cost_id = cost_id;
    res.cap_id = cap_id;
    res.cont_id = cont_id;
    res.pol_id = pol_id;
    res.expected_pairs = EXPECTED_DIRECTED_PAIRS;
    res.observed_pairs = EXPECTED_DIRECTED_PAIRS;

    int32_t dis_drop_bp = DISRUPTIONS[dis_id].drop_bp;
    int32_t dis_cap_bp  = DISRUPTIONS[dis_id].cap_bp;
    int32_t q_add_ppm   = QUALITIES[qual_id].contam_add_ppm;
    int32_t q_yield_bp  = QUALITIES[qual_id].yield_bp;
    int32_t cost_mult   = COSTS[cost_id].cost_mult_bp;
    int32_t cap_mult    = CAPACITIES[cap_id].cap_mult_bp;
    int32_t c_fric      = CONTRACTS[cont_id].friction_cost;
    int32_t c_match_bp  = CONTRACTS[cont_id].match_bonus_bp;
    const PolicyConfig *pol = &POLICIES[pol_id];

    uint64_t s_seed = derive_scenario_seed(MASTER_SEED, sc_id);
    int32_t sc_shift_bp = (int32_t)(s_seed % 301ULL) - 150;
    int32_t offer_scale_bp = 10000 - (dis_drop_bp / 2) + sc_shift_bp;
    if (offer_scale_bp < 5500) offer_scale_bp = 5500;

    int32_t cap_scale_bp = (int32_t)(((int64_t)dis_cap_bp * (int64_t)(cap_mult + pol->cap_coord_bp)) / 10000LL);
    int32_t fric_eff = (int32_t)(((int64_t)c_fric * (int64_t)(10000 - pol->friction_red_bp)) / 10000LL);

    int64_t cost_sum = 0;
    int64_t impact_sum = 0;
    int64_t cap_fit_sum = 0;
    int64_t cap_tot_sum = 0;
    int64_t step_acc_sum = 0;

    for (int32_t idx = 0; idx < EXPECTED_DIRECTED_PAIRS; idx++) {
        int ef = t->eco_from[idx];
        int32_t m_in = (int32_t)(((int64_t)t->base_offer[idx] * (int64_t)offer_scale_bp) / 10000LL);
        if (m_in < 50) m_in = 50;

        int32_t eff_noise = t->base_noise_ppm[idx] + q_add_ppm - pol->contam_mitigation_bp + (dis_drop_bp / 3);
        if (eff_noise < 50) eff_noise = 50;

        int32_t eff_compat = t->compat_bp[idx] + pol->compat_boost_bp + (c_match_bp - 10000) + (t->pair_jitter_bp[idx] / 2);
        int32_t eff_cap = (int32_t)(((int64_t)t->cap_units[idx] * (int64_t)cap_scale_bp) / 10000LL);
        if (eff_cap < 0) eff_cap = 0;

        int32_t ref_bench_cost = (int32_t)(((int64_t)(t->trans_cost[idx] + 145) * (int64_t)cost_mult) / 10000LL);
        int32_t net_cost = t->trans_cost[idx] + fric_eff - pol->incentive_bonus - (pol->penalty_fee / 2);

        int accepted = (eff_compat >= 5100) && (eff_noise <= t->tol_ppm[idx]) && (net_cost <= ref_bench_cost + 60);

        int32_t fit = m_in < eff_cap ? m_in : eff_cap;
        cap_tot_sum += (int64_t)eff_cap;

        int32_t st = 0, rej = 0, u = 0, lost = 0, reu = 0, rec = 0;
        if (accepted) {
            res.accepted_pairs++;
            cap_fit_sum += (int64_t)fit;
            step_acc_sum += (int64_t)t->pair_step[idx];
            if (!t->same_eco[idx]) res.eco_cross_cnt[ef]++;

            st = m_in - fit;
            if (st > 0) res.stored_pairs++;

            int32_t pen = (int32_t)(((int64_t)eff_noise * 1150LL) / (t->tol_ppm[idx] > 0 ? t->tol_ppm[idx] : 1));
            int32_t ey = (int32_t)(((int64_t)t->yield_bp[idx] * (int64_t)q_yield_bp) / 10000LL) - pen - (t->degrade_bp[idx] / 3) + (pol->contam_mitigation_bp / 4);
            if (ey < 2500) ey = 2500;
            if (ey > 9900) ey = 9900;

            u = (int32_t)(((int64_t)fit * (int64_t)ey) / 10000LL);
            lost = fit - u;

            int32_t da = t->direct_align_bp[idx] + pol->direct_align_boost_bp;
            if (da < 500) da = 500;
            if (da > 8500) da = 8500;
            reu = (int32_t)(((int64_t)u * (int64_t)da) / 10000LL);
            rec = u - reu;

            int32_t nc = net_cost < 20 ? 20 : net_cost;
            cost_sum += ((int64_t)u * (int64_t)nc) / 1000LL;
            impact_sum += ((int64_t)u * (int64_t)t->sec_impact_per_k[idx]) / 1000LL;
        } else {
            res.rejected_pairs++;
            rej = m_in;
            cost_sum += ((int64_t)m_in * (int64_t)(36 + pol->penalty_fee)) / 1000LL;
            impact_sum += ((int64_t)m_in * (int64_t)t->sec_impact_per_k[idx] * 3LL) / 2000LL;
        }

        res.flow_in        += (int64_t)m_in;
        res.aligned_reused += (int64_t)reu;
        res.recovered      += (int64_t)rec;
        res.rejected       += (int64_t)rej;
        res.rule_lost      += (int64_t)lost;
        res.stored         += (int64_t)st;

        res.eco_in[ef]        += (int64_t)m_in;
        res.eco_reused[ef]    += (int64_t)reu;
        res.eco_recovered[ef] += (int64_t)rec;
        res.eco_rejected[ef]  += (int64_t)rej;
        res.eco_lost[ef]      += (int64_t)lost;
        res.eco_stored[ef]    += (int64_t)st;
        res.eco_noise_sum[ef] += (int64_t)eff_noise;
    }

    res.balance_residual = res.flow_in - (res.aligned_reused + res.recovered + res.rejected + res.rule_lost + res.stored);
    double fin = res.flow_in > 0 ? (double)res.flow_in : 1.0;
    res.align_ratio = (double)(res.aligned_reused + res.recovered) / fin;
    res.reject_ratio = (double)res.rejected / fin;
    res.quality_loss_ratio = (double)res.rule_lost / fin;
    res.total_cost_k = ((double)cost_sum + (double)pol->admin_cost) / 1000.0;
    res.cap_util_ratio = cap_tot_sum > 0 ? ((double)cap_fit_sum / (double)cap_tot_sum) : 0.0;
    if (res.cap_util_ratio > 1.0) res.cap_util_ratio = 1.0;
    res.synth_impact = (double)impact_sum / 1000.0;
    res.avg_consensus_steps = res.accepted_pairs > 0 ? ((double)step_acc_sum / (double)res.accepted_pairs) : (double)NUM_STEPS;

    /* Gini across 20 ecosystems */
    double er[NUM_ECOSYSTEMS];
    double er_sum = 0.0;
    for (int e = 0; e < NUM_ECOSYSTEMS; e++) {
        double d = res.eco_in[e] > 0 ? (double)res.eco_in[e] : 1.0;
        er[e] = (double)(res.eco_reused[e] + res.eco_recovered[e]) / d;
        er_sum += er[e];
    }
    for (int a = 0; a < NUM_ECOSYSTEMS - 1; a++) {
        for (int b = a + 1; b < NUM_ECOSYSTEMS; b++) {
            if (er[b] < er[a]) { double tmp = er[a]; er[a] = er[b]; er[b] = tmp; }
        }
    }
    double g_num = 0.0;
    for (int e = 0; e < NUM_ECOSYSTEMS; e++) {
        g_num += (2.0 * (double)(e + 1) - (double)NUM_ECOSYSTEMS - 1.0) * er[e];
    }
    res.equity_gini = er_sum > 1e-9 ? fabs(g_num / ((double)NUM_ECOSYSTEMS * er_sum)) : 0.0;

    return res;
}
