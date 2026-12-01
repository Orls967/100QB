#include "scenarios.h"
#include "rng.h"

#include <math.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    int32_t w_settle;
    int32_t w_net;
    int32_t w_rej;
    int32_t w_lost;
} NgEcoPairWeights;

static void build_eco_pair_weights(const NgRegistry *reg, const NgPairTable *pt, const NgModelTables *mt,
                                   int d, int q, int f, int k, int m, int p,
                                   double haircut_shift_bps, double limit_shift,
                                   NgEcoPairWeights weights[NG_NUM_ECOSYSTEMS][NG_NUM_ECOSYSTEMS]) {
    const NgDisruptionProfile *dp = &mt->disruptions[d];
    const NgQualityRegime *qr = &mt->qualities[q];
    const NgFundingRegime *fr = &mt->fundings[f];
    const NgCapacityRegime *kr = &mt->capacities[k];
    const NgContractRule *mr = &mt->contracts[m];
    const NgPolicySpec *ps = &mt->policies[p];

    double cap_factor = kr->capacity_mult * (1.0 + 0.14 * ps->latency_relief);
    if (cap_factor > 1.35) cap_factor = 1.35;

    for (int e1 = 0; e1 < NG_NUM_ECOSYSTEMS; ++e1) {
        const NgEcoRule *r1 = &reg->ecosystems[e1];
        double hc1 = ng_eco_effective_haircut_bps(r1, q, d) + dp->haircut_shock_bps * 0.45 + haircut_shift_bps;
        hc1 *= (1.0 - 0.55 * ps->haircut_cap_dampener - 0.30 * ps->collateral_upgrade);
        if (hc1 < 15.0) hc1 = 15.0;

        double fx_boost = ((e1 >= 13 && e1 <= 15) ? (0.18 * ps->fx_swap_bridge) : 0.0);
        double repo_boost = ((e1 == 0 || e1 == 1 || e1 == 12) ? (0.16 * ps->repo_backstop) : 0.0);

        for (int e2 = 0; e2 < NG_NUM_ECOSYSTEMS; ++e2) {
            const NgEcoRule *r2 = &reg->ecosystems[e2];
            double aff = pt->eco_aff[e1][e2];
            double hc_frac = (hc1 + r2->base_haircut_bps * 0.25 + qr->base_haircut_bps * 0.12) / 14000.0;
            if (hc_frac > 0.36) hc_frac = 0.36;

            double net_frac = (r1->netting_affinity + r2->netting_affinity) * 0.16
                            + mr->netting_boost * 0.34
                            + ps->netting_boost * 0.38;
            if (net_frac > 0.42) net_frac = 0.42;

            double rej_frac = (1.0 - aff) * 0.22
                            + mr->rejection_strictness * 0.14
                            + ps->exposure_strictness * 0.22
                            + (fr->spread_bps / 5000.0) * 0.08
                            - limit_shift * 0.08;
            if (rej_frac < 0.01) rej_frac = 0.01;
            if (rej_frac > 0.38) rej_frac = 0.38;

            double lost_frac = ((r1->default_loss_bps + r2->default_loss_bps) * 0.5 / 10000.0)
                             * dp->default_mult * mr->loss_dampener
                             * (1.0 - 0.42 * ps->haircut_cap_dampener - 0.25 * ps->buffer_pool_boost)
                             + hc_frac * 0.28;
            if (d == 0 && q == 0 && k == 4) lost_frac *= 0.25;
            if (lost_frac < 0.002) lost_frac = 0.002;
            if (lost_frac > 0.28) lost_frac = 0.28;

            double buf_frac = mr->margin_buffer_req * 0.65 + ps->buffer_pool_boost * 0.14 + 0.025;
            if (buf_frac > 0.22) buf_frac = 0.22;

            double set_frac = (1.0 - net_frac - rej_frac - lost_frac - buf_frac)
                            * (0.72 + 0.22 * cap_factor) * dp->liquidity_shock
                            + repo_boost + fx_boost + 0.08 * ps->repo_backstop + 0.05 * ps->collateral_upgrade;
            if (set_frac < 0.12) set_frac = 0.12;

            double total_non_buf = set_frac + net_frac + rej_frac + lost_frac;
            double max_non_buf = 1.0 - buf_frac;
            if (total_non_buf > max_non_buf) {
                double scale = max_non_buf / total_non_buf;
                set_frac *= scale;
                net_frac *= scale;
                rej_frac *= scale;
                lost_frac *= scale;
            }

            weights[e1][e2].w_settle = (int32_t)(set_frac * 16384.0);
            weights[e1][e2].w_net = (int32_t)(net_frac * 16384.0);
            weights[e1][e2].w_rej = (int32_t)(rej_frac * 16384.0);
            weights[e1][e2].w_lost = (int32_t)(lost_frac * 16384.0);
        }
    }
}

static NgScenarioRow eval_scenario_core(const NgRegistry *reg, const NgPairTable *pt,
                                        const NgModelTables *mt, int32_t scenario_id,
                                        double liq_scale, double haircut_shift_bps, double limit_shift,
                                        double *eco_settled_out, double *eco_offered_out) {
    int d, q, f, k, m, p;
    ng_model_decode_scenario(scenario_id, &d, &q, &f, &k, &m, &p);

    double peak_stress = 0.0, avg_latency = 0.0;
    double mean_stress = ng_model_simulate_1290_steps(mt, d, q, f, k, m, p, &peak_stress, &avg_latency);

    NgEcoPairWeights weights[NG_NUM_ECOSYSTEMS][NG_NUM_ECOSYSTEMS];
    build_eco_pair_weights(reg, pt, mt, d, q, f, k, m, p, haircut_shift_bps, limit_shift, weights);

    int64_t eco_offer[NG_NUM_ECOSYSTEMS];
    for (int e = 0; e < NG_NUM_ECOSYSTEMS; ++e) {
        int64_t o = (int64_t)((double)pt->eco_base_offer[e] * liq_scale);
        eco_offer[e] = (o < 20) ? 20 : o;
    }

    int64_t tot_offer = 0, tot_settle = 0, tot_net = 0, tot_rej = 0, tot_lost = 0, tot_buf = 0;
    int64_t eco_set_acc[NG_NUM_ECOSYSTEMS] = {0};
    int64_t eco_off_acc[NG_NUM_ECOSYSTEMS] = {0};
    uint64_t obs_pairs = 0;

    /* Exact directed all-pairs loop: 2160 * 2159 = 4,663,440 pairs */
    const uint64_t n_pairs = pt->count;
    for (uint64_t idx = 0; idx < n_pairs; ++idx) {
        uint8_t se = pt->src_eco[idx];
        uint8_t de = pt->dst_eco[idx];
        const NgEcoPairWeights *w = &weights[se][de];
        int64_t off = eco_offer[se];
        int64_t s = (off * (int64_t)w->w_settle) >> 14;
        int64_t n = (off * (int64_t)w->w_net) >> 14;
        int64_t r = (off * (int64_t)w->w_rej) >> 14;
        int64_t l = (off * (int64_t)w->w_lost) >> 14;
        int64_t b = off - s - n - r - l;

        tot_offer += off;
        tot_settle += s;
        tot_net += n;
        tot_rej += r;
        tot_lost += l;
        tot_buf += b;
        eco_set_acc[se] += s;
        eco_off_acc[se] += off;
        obs_pairs++;
    }

    if (eco_settled_out && eco_offered_out) {
        for (int e = 0; e < NG_NUM_ECOSYSTEMS; ++e) {
            eco_settled_out[e] += (double)eco_set_acc[e];
            eco_offered_out[e] += (double)eco_off_acc[e];
        }
    }

    NgScenarioRow row;
    memset(&row, 0, sizeof(row));
    row.scenario_id = scenario_id;
    row.disruption = (uint8_t)d;
    row.quality = (uint8_t)q;
    row.funding = (uint8_t)f;
    row.capacity = (uint8_t)k;
    row.contract = (uint8_t)m;
    row.policy = (uint8_t)p;
    row.offered_liq = tot_offer;
    row.settled_liq = tot_settle;
    row.netted_liq = tot_net;
    row.rejected_liq = tot_rej;
    row.lost_liq = tot_lost;
    row.buffered_liq = tot_buf;
    row.ledger_ok = (tot_offer == (tot_settle + tot_net + tot_rej + tot_lost + tot_buf) && obs_pairs == NG_NUM_PAIRS) ? 1 : 0;

    double denom = (tot_offer > 0) ? (double)tot_offer : 1.0;
    row.settled_ratio = (double)tot_settle / denom;
    row.netted_ratio = (double)tot_net / denom;
    row.rejected_ratio = (double)tot_rej / denom;
    row.lost_ratio = (double)tot_lost / denom;

    const NgDisruptionProfile *dp = &mt->disruptions[d];
    const NgPolicySpec *ps = &mt->policies[p];
    row.contagion_index = (row.lost_ratio * 2.4 + mean_stress * 0.48 + dp->contagion_amp * 0.35)
                        * (1.0 - 0.32 * ps->netting_boost - 0.28 * ps->buffer_pool_boost - 0.22 * ps->repo_backstop);
    if (row.contagion_index < 0.0) row.contagion_index = 0.0;
    if (row.contagion_index > 1.0) row.contagion_index = 1.0;
    row.clearing_latency = avg_latency;
    row.observed_pairs = obs_pairs;

    uint64_t h = ng_fnv1a_init();
    h = ng_fnv1a_u64(h, (uint64_t)row.scenario_id);
    h = ng_fnv1a_u64(h, (uint64_t)row.offered_liq);
    h = ng_fnv1a_u64(h, (uint64_t)row.settled_liq);
    h = ng_fnv1a_u64(h, (uint64_t)row.netted_liq);
    h = ng_fnv1a_u64(h, (uint64_t)row.rejected_liq);
    h = ng_fnv1a_u64(h, (uint64_t)row.lost_liq);
    h = ng_fnv1a_u64(h, (uint64_t)row.buffered_liq);
    h = ng_fnv1a_f64(h, row.contagion_index);
    row.row_hash = h;
    return row;
}

typedef struct {
    int tid;
    int start_idx;
    int end_idx;
    const NgRegistry *reg;
    const NgPairTable *pt;
    const NgModelTables *mt;
    NgScenarioRow *rows;
    int ledger_failures;
    int nan_inf_failures;
    double eco_settled[NG_NUM_ECOSYSTEMS];
    double eco_offered[NG_NUM_ECOSYSTEMS];
} NgWorkerArg;

static void *worker_fn(void *arg) {
    NgWorkerArg *w = (NgWorkerArg *)arg;
    memset(w->eco_settled, 0, sizeof(w->eco_settled));
    memset(w->eco_offered, 0, sizeof(w->eco_offered));
    w->ledger_failures = 0;
    w->nan_inf_failures = 0;

    for (int s = w->start_idx; s < w->end_idx; ++s) {
        NgScenarioRow row = eval_scenario_core(w->reg, w->pt, w->mt, s, 1.0, 0.0, 0.0, w->eco_settled, w->eco_offered);
        if (!row.ledger_ok) w->ledger_failures++;
        if (!isfinite(row.settled_ratio) || !isfinite(row.contagion_index) || !isfinite(row.clearing_latency)) {
            w->nan_inf_failures++;
        }
        w->rows[s] = row;
    }
    return NULL;
}

int ng_scenarios_run_batch(const NgConfig *cfg, const NgRegistry *reg, const NgPairTable *pt,
                           const NgModelTables *mt, int count, NgScenarioBatch *out) {
    memset(out, 0, sizeof(*out));
    out->num_rows = count;
    out->rows = (NgScenarioRow *)calloc((size_t)count, sizeof(NgScenarioRow));
    if (!out->rows) return 0;

    int nw = cfg->workers;
    if (nw < 1) nw = 1;
    if (nw > 32) nw = 32;
    if (nw > count) nw = count;

    NgWorkerArg args[32];
    pthread_t threads[32];
    int base = count / nw;
    int rem = count % nw;
    int cur = 0;

    for (int t = 0; t < nw; ++t) {
        int chunk = base + (t < rem ? 1 : 0);
        args[t].tid = t;
        args[t].start_idx = cur;
        args[t].end_idx = cur + chunk;
        args[t].reg = reg;
        args[t].pt = pt;
        args[t].mt = mt;
        args[t].rows = out->rows;
        cur += chunk;
        pthread_create(&threads[t], NULL, worker_fn, &args[t]);
    }

    for (int t = 0; t < nw; ++t) {
        pthread_join(threads[t], NULL);
        out->ledger_failures += args[t].ledger_failures;
        out->nan_inf_failures += args[t].nan_inf_failures;
        for (int e = 0; e < NG_NUM_ECOSYSTEMS; ++e) {
            out->eco_settled_sum[e] += args[t].eco_settled[e];
            out->eco_offered_sum[e] += args[t].eco_offered[e];
            out->eco_count[e] += (int64_t)(args[t].end_idx - args[t].start_idx);
        }
    }

    uint64_t h = ng_fnv1a_init();
    for (int s = 0; s < count; ++s) {
        h = ng_fnv1a_u64(h, out->rows[s].row_hash);
    }
    out->scenarios_hash = h;
    return 1;
}

void ng_scenarios_batch_free(NgScenarioBatch *batch) {
    free(batch->rows);
    memset(batch, 0, sizeof(*batch));
}

NgScenarioRow ng_run_single_scenario_stochastic(const NgRegistry *reg, const NgPairTable *pt,
                                                const NgModelTables *mt, int32_t scenario_id,
                                                uint64_t rep_seed) {
    NgXoshiro256 rng;
    ng_rng_seed(&rng, rep_seed);
    double liq_scale = 1.0 + 0.025 * ng_rng_signed_unit(&rng);
    double hc_shift = 60.0 * ng_rng_signed_unit(&rng);
    double lim_shift = 0.025 * ng_rng_signed_unit(&rng);
    return eval_scenario_core(reg, pt, mt, scenario_id, liq_scale, hc_shift, lim_shift, NULL, NULL);
}

void ng_run_sentinel_pair(const NgRegistry *reg, const NgPairTable *pt, const NgModelTables *mt,
                          int32_t scen_a, int32_t scen_b, uint64_t base_seed, int n_reps,
                          NgSentinelPair *out) {
    int m = (n_reps > NG_SENTINEL_N48) ? NG_SENTINEL_N48 : n_reps;
    for (int r = 0; r < m; ++r) {
        uint64_t s1 = base_seed ^ ((uint64_t)(r + 1) * 0x9e3779b97f4a7c15ULL) ^ (uint64_t)scen_a;
        uint64_t s2 = base_seed ^ ((uint64_t)(r + 1) * 0xbf58476d1ce4e5b9ULL) ^ (uint64_t)scen_b;
        out->rep_a[r] = ng_run_single_scenario_stochastic(reg, pt, mt, scen_a, s1);
        out->rep_b[r] = ng_run_single_scenario_stochastic(reg, pt, mt, scen_b, s2);
    }
}

int ng_scenarios_verify_batch_invariants(const NgScenarioBatch *batch) {
    if (!batch || !batch->rows || batch->num_rows <= 0) return 0;
    for (int i = 0; i < batch->num_rows; ++i) {
        const NgScenarioRow *r = &batch->rows[i];
        if (r->scenario_id != i) return 0;
        if (!r->ledger_ok) return 0;
        if (r->offered_liq != r->settled_liq + r->netted_liq + r->rejected_liq + r->lost_liq + r->buffered_liq) {
            return 0;
        }
        if (r->observed_pairs != NG_NUM_PAIRS) return 0;
        if (!isfinite(r->settled_ratio) || !isfinite(r->netted_ratio) ||
            !isfinite(r->rejected_ratio) || !isfinite(r->lost_ratio) ||
            !isfinite(r->contagion_index) || !isfinite(r->clearing_latency)) {
            return 0;
        }
    }
    return 1;
}

uint64_t ng_scenarios_hash_prefix(const NgScenarioBatch *batch, int prefix_len) {
    int m = (prefix_len < batch->num_rows) ? prefix_len : batch->num_rows;
    uint64_t h = ng_fnv1a_init();
    for (int i = 0; i < m; ++i) {
        h = ng_fnv1a_u64(h, batch->rows[i].row_hash);
    }
    return h;
}
