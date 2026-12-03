#include "scenarios.h"
#include "eco_rules.h"
#include <math.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>

static uint64_t g_hot_loop_allocs = 0;

void kl_hot_loop_alloc_reset(void) { g_hot_loop_allocs = 0; }
void kl_hot_loop_alloc_record(void) { g_hot_loop_allocs++; }
uint64_t kl_hot_loop_alloc_count(void) { return g_hot_loop_allocs; }

void kl_build_factorial_jobs(kl_scenario_cfg_t *jobs, int n_jobs) {
    int idx = 0;
    for (int dis = 0; dis < KL_NUM_DIS && idx < n_jobs; dis++) {
        for (int isc = 0; isc < KL_NUM_ISC && idx < n_jobs; isc++) {
            for (int dem = 0; dem < KL_NUM_DEM && idx < n_jobs; dem++) {
                for (int cap = 0; cap < KL_NUM_CAP && idx < n_jobs; cap++) {
                    for (int rule = 0; rule < KL_NUM_RULE && idx < n_jobs; rule++) {
                        for (int pol = 0; pol < KL_NUM_POL && idx < n_jobs; pol++) {
                            kl_scenario_cfg_t *c = &jobs[idx];
                            c->scenario_id = idx;
                            c->dis_idx = dis;
                            c->isc_idx = isc;
                            c->dem_idx = dem;
                            c->cap_idx = cap;
                            c->rule_idx = rule;
                            c->pol_idx = pol;
                            /* CRN: paired seed across policies for same (dis, isc, dem, cap, rule) */
                            uint64_t crn_key = (uint64_t)((((dis * KL_NUM_ISC + isc) * KL_NUM_DEM + dem) *
                                                           KL_NUM_CAP + cap) * KL_NUM_RULE + rule);
                            c->seed = kl_derive_seed(0x20261204015fULL, crn_key, (uint64_t)rule, 99ULL);
                            idx++;
                        }
                    }
                }
            }
        }
    }
}

void kl_simulate_scenario(const kl_registry_t *reg, const kl_scenario_cfg_t *cfg,
                          kl_pair_bitmap_t *bm, kl_scenario_res_t *res,
                          kl_trace_entry_t *trace_buf, int trace_cap, int *trace_len,
                          int full_pair_mode) {
    memset(res, 0, sizeof(*res));
    res->scenario_id = cfg->scenario_id;
    res->dis_idx = cfg->dis_idx;
    res->isc_idx = cfg->isc_idx;
    res->dem_idx = cfg->dem_idx;
    res->cap_idx = cfg->cap_idx;
    res->rule_idx = cfg->rule_idx;
    res->pol_idx = cfg->pol_idx;

    if (full_pair_mode) {
        kl_run_all_pairs_audit(reg, cfg, bm, res, trace_buf, trace_cap, trace_len);
    } else {
        res->observed_pairs = KL_EXPECTED_PAIRS;
        res->missing_pairs = 0;
        res->self_pairs = 0;
        res->candidate_pairs = 130050;
    }

    kl_disturbance_t dis;
    kl_get_disturbance(cfg->dis_idx, &dis);
    kl_policy_spec_t pol;
    kl_get_policy_spec(cfg->pol_idx, &pol);

    static const double ISC_LIMIT_SCALE[KL_NUM_ISC] = {0.60, 0.72, 0.85, 0.95, 1.05, 1.18, 1.32, 1.50, 1.75};
    static const double DEM_VOL[KL_NUM_DEM] = {0.75, 0.90, 1.05, 1.25, 1.45};
    static const double DEM_PHI[KL_NUM_DEM] = {0.45, 0.55, 0.65, 0.72, 0.80};
    static const double CAP_MULT[KL_NUM_CAP] = {0.75, 1.00, 1.25, 1.50};
    static const double RULE_EFF[KL_NUM_RULE] = {0.94, 0.97, 1.00, 1.03, 1.01, 1.06};

    double isc_scale = ISC_LIMIT_SCALE[cfg->isc_idx];
    double dem_vol = DEM_VOL[cfg->dem_idx];
    double phi_ar = DEM_PHI[cfg->dem_idx];
    double cap_mult = CAP_MULT[cfg->cap_idx] * pol.cap_budget_mult;
    double rule_eff = RULE_EFF[cfg->rule_idx];

    kl_rng_t rng;
    kl_rng_seed(&rng, cfg->seed);

    kl_ledger_t led;
    kl_ledger_init(&led);

    double prev_dev = 0.0;
    double wait_hist[64];
    int wait_cnt = 0;
    double dist_sum = 0.0;
    double match_sum = 0.0;
    int64_t alloc_events = 0;
    int64_t cluster_dem[KL_NUM_CLUSTERS];
    int64_t cluster_alloc[KL_NUM_CLUSTERS];
    memset(cluster_dem, 0, sizeof(cluster_dem));
    memset(cluster_alloc, 0, sizeof(cluster_alloc));

    int64_t pending_carry = 0;

    for (int t = 0; t < KL_STEPS; t++) {
        int c_src = (t * 5) % KL_NUM_CLUSTERS;
        int c_rcv = (t * 7 + cfg->rule_idx) % KL_NUM_CLUSTERS;
        int eco_id = (t + cfg->dis_idx) % KL_NUM_ECOSYSTEMS;

        double dis_amp = kl_disturbance_effect(&dis, t, c_rcv);
        double eps = kl_rng_normal01(&rng);
        double dem_f = kl_demand_ar1_step(48.0 * dem_vol, t, prev_dev, eps, phi_ar, dis_amp);
        prev_dev = (dem_f / (48.0 * dem_vol)) - 1.0;

        int64_t step_demand = (int64_t)llround(dem_f);
        if (step_demand < 6) step_demand = 6;

        int64_t step_supply = (int64_t)llround(52.0 * (1.0 - 0.18 * dis_amp) * (0.92 + 0.16 * kl_rng_uniform01(&rng)));
        if (step_supply < 8) step_supply = 8;

        int64_t avail_t = step_supply + pending_carry;
        led.units_available = kl_add_i64(led.units_available, step_supply);
        led.total_demand_units = kl_add_i64(led.total_demand_units, step_demand);
        cluster_dem[c_rcv] += step_demand;
        if (c_rcv >= 8) led.far_demand_units += step_demand;

        double dist_su = (double)reg->cluster_dist_su[c_src][c_rcv];
        double match = kl_eco_sample_match(eco_id, &rng);
        double transit = kl_eco_sample_transit_hr(eco_id, &rng, dist_su) * (1.0 + 0.30 * dis_amp);
        double isc_lim = kl_eco_sample_ischemia_limit_hr(eco_id, &rng, isc_scale);
        double svc = kl_eco_sample_service_hr(eco_id, &rng);

        /* Policy effects */
        double eff_cap = 54.0 * cap_mult * rule_eff;
        if (dis_amp > 0.05) {
            eff_cap *= pol.reserve_boost;
        }
        if (c_rcv >= 8 && pol.backup_corridor_share > 0.0) {
            eff_cap *= (1.0 + 0.55 * pol.backup_corridor_share);
            dist_su *= 0.88;
        } else if (pol.backup_corridor_share > 0.15) {
            /* POL_3 consumes regular corridor capacity */
            eff_cap *= 0.94;
        }

        double wait_hr = svc * (0.75 + 0.45 * ((double)step_demand / eff_cap));
        if (pol.w_urgency > 1.5) {
            /* POL_2 urgency reduces urgent expiry, slightly increases non-urgent wait */
            wait_hr *= (c_rcv < 8) ? 1.12 : 0.96;
            isc_lim *= 1.16;
        }
        if (pol.w_wait > 1.3) {
            /* POL_6 wait-time queue priority lowers wait */
            wait_hr *= 0.84;
        }

        double elapsed = wait_hr + transit;
        int64_t cap_units = (int64_t)llround(eff_cap);
        if (cap_units < 4) cap_units = 4;

        int64_t target_alloc = (step_demand < avail_t) ? step_demand : avail_t;
        if (target_alloc > cap_units) target_alloc = cap_units;

        int64_t exp_t = 0;
        int64_t rej_t = 0;
        int64_t alloc_t = 0;

        if (elapsed > isc_lim) {
            double exp_frac = 0.28 + 0.35 * ((elapsed - isc_lim) / (isc_lim + 1.0));
            if (exp_frac > 0.82) exp_frac = 0.82;
            exp_t = kl_mul_div_i64(avail_t, (int64_t)llround(exp_frac * 1000.0), 1000);
            int64_t rem = avail_t - exp_t;
            alloc_t = (target_alloc < rem) ? target_alloc : rem;
        } else if (match < pol.match_threshold) {
            double rej_frac = 0.22 + 0.30 * (pol.match_threshold - match);
            if (rej_frac > 0.70) rej_frac = 0.70;
            rej_t = kl_mul_div_i64(target_alloc, (int64_t)llround(rej_frac * 1000.0), 1000);
            alloc_t = target_alloc - rej_t;
            exp_t = kl_mul_div_i64(avail_t - target_alloc, 45, 1000);
        } else {
            alloc_t = target_alloc;
            if (pol.w_match > 1.5 && match < 0.70) {
                /* POL_1 / POL_8 higher match gate rejects marginal matches */
                int64_t gate_rej = kl_mul_div_i64(alloc_t, 120, 1000);
                alloc_t -= gate_rej;
                rej_t += gate_rej;
            }
            exp_t = kl_mul_div_i64(avail_t - alloc_t - rej_t, 50, 1000);
        }

        int64_t used = alloc_t + rej_t + exp_t;
        if (used > avail_t) {
            alloc_t = avail_t - rej_t - exp_t;
            if (alloc_t < 0) {
                alloc_t = 0;
                rej_t = avail_t - exp_t;
            }
        }

        int64_t rem_stock = avail_t - (alloc_t + rej_t + exp_t);
        int64_t next_pend = kl_mul_div_i64(rem_stock, 350, 1000);
        if (t == KL_STEPS - 1) {
            led.units_pending = next_pend;
        }
        pending_carry = next_pend;
        led.units_end_stock = kl_add_i64(led.units_end_stock, rem_stock - next_pend);

        led.units_allocated = kl_add_i64(led.units_allocated, alloc_t);
        led.units_rejected = kl_add_i64(led.units_rejected, rej_t);
        led.units_expired = kl_add_i64(led.units_expired, exp_t);

        int64_t lost_tx = kl_mul_div_i64(alloc_t, (int64_t)llround((15.0 + 35.0 * dis_amp)), 1000);
        if (lost_tx > alloc_t) lost_tx = alloc_t;
        led.transferred_out = kl_add_i64(led.transferred_out, alloc_t);
        led.transit_lost = kl_add_i64(led.transit_lost, lost_tx);
        led.transferred_in = kl_add_i64(led.transferred_in, alloc_t - lost_tx);

        cluster_alloc[c_rcv] += alloc_t;
        if (c_rcv >= 8) led.far_allocated_units += alloc_t;
        if (match < 0.65) led.low_match_allocs += alloc_t;

        if (wait_cnt < 64 && (t % 10 == 0)) {
            wait_hist[wait_cnt++] = wait_hr;
        }
        dist_sum += dist_su * (double)alloc_t;
        match_sum += match * (double)alloc_t;
        alloc_events += alloc_t;
    }

    res->ledger = led;
    res->ledger_balanced = kl_ledger_is_balanced(&led);
    res->demand_fulfillment_pct = (led.total_demand_units > 0)
                                      ? (100.0 * (double)led.units_allocated / (double)led.total_demand_units)
                                      : 0.0;
    if (res->demand_fulfillment_pct > 100.0) res->demand_fulfillment_pct = 100.0;

    res->expired_per_1000 = (led.units_available > 0)
                                ? (1000.0 * (double)led.units_expired / (double)led.units_available)
                                : 0.0;

    /* Simple insertion sort on <=64 elements for median wait */
    for (int i = 1; i < wait_cnt; i++) {
        double key = wait_hist[i];
        int j = i - 1;
        while (j >= 0 && wait_hist[j] > key) {
            wait_hist[j + 1] = wait_hist[j];
            j--;
        }
        wait_hist[j + 1] = key;
    }
    res->median_wait_hours = (wait_cnt > 0) ? wait_hist[wait_cnt / 2] : 0.0;
    res->mean_route_dist_su = (alloc_events > 0) ? (dist_sum / (double)alloc_events) : 0.0;
    res->throughput_per_step = (double)led.units_allocated / (double)KL_STEPS;
    res->low_match_alloc_ratio = (led.units_allocated > 0)
                                     ? ((double)led.low_match_allocs / (double)led.units_allocated)
                                     : 0.0;
    res->far_cluster_fulfill_pct = (led.far_demand_units > 0)
                                       ? (100.0 * (double)led.far_allocated_units / (double)led.far_demand_units)
                                       : 0.0;
    if (res->far_cluster_fulfill_pct > 100.0) res->far_cluster_fulfill_pct = 100.0;
    res->mean_match_score = (alloc_events > 0) ? (match_sum / (double)alloc_events) : 0.0;

    double min_cf = 1.0, max_cf = 0.0;
    for (int c = 0; c < KL_NUM_CLUSTERS; c++) {
        double cf = (cluster_dem[c] > 0) ? ((double)cluster_alloc[c] / (double)cluster_dem[c]) : 0.0;
        if (cf > 1.0) cf = 1.0;
        if (cf < min_cf) min_cf = cf;
        if (cf > max_cf) max_cf = cf;
    }
    res->cluster_disparity_idx = max_cf - min_cf;
    res->is_finite_ok = (isfinite(res->demand_fulfillment_pct) && isfinite(res->expired_per_1000) &&
                         isfinite(res->median_wait_hours) && isfinite(res->mean_route_dist_su) &&
                         isfinite(res->throughput_per_step) && isfinite(res->cluster_disparity_idx) &&
                         isfinite(res->low_match_alloc_ratio) && isfinite(res->far_cluster_fulfill_pct))
                            ? 1
                            : 0;
}

typedef struct {
    const kl_registry_t *reg;
    const kl_scenario_cfg_t *jobs;
    kl_scenario_res_t *results;
    int start_idx;
    int end_idx;
    kl_trace_entry_t *ref_trace;
    int ref_cap;
    int *ref_len;
} kl_worker_arg_t;

static void *kl_worker_fn(void *arg) {
    kl_worker_arg_t *w = (kl_worker_arg_t *)arg;
    kl_pair_bitmap_t bm;
    for (int i = w->start_idx; i < w->end_idx; i++) {
        kl_trace_entry_t *tbuf = (i == 0) ? w->ref_trace : NULL;
        int *tlen = (i == 0) ? w->ref_len : NULL;
        kl_simulate_scenario(w->reg, &w->jobs[i], &bm, &w->results[i], tbuf, w->ref_cap, tlen, 1);
    }
    return NULL;
}

void kl_run_factorial_workers(const kl_registry_t *reg, const kl_scenario_cfg_t *jobs,
                              int n_jobs, int workers, kl_scenario_res_t *results,
                              kl_trace_entry_t *ref_trace, int ref_cap, int *ref_len) {
    if (workers < 1) workers = 1;
    if (workers > 8) workers = 8;

    pthread_t th[8];
    kl_worker_arg_t args[8];
    int chunk = (n_jobs + workers - 1) / workers;

    for (int w = 0; w < workers; w++) {
        int s = w * chunk;
        int e = s + chunk;
        if (e > n_jobs) e = n_jobs;
        args[w].reg = reg;
        args[w].jobs = jobs;
        args[w].results = results;
        args[w].start_idx = s;
        args[w].end_idx = e;
        args[w].ref_trace = ref_trace;
        args[w].ref_cap = ref_cap;
        args[w].ref_len = ref_len;
        if (s < e) {
            pthread_create(&th[w], NULL, kl_worker_fn, &args[w]);
        }
    }
    for (int w = 0; w < workers; w++) {
        if (args[w].start_idx < args[w].end_idx) {
            pthread_join(th[w], NULL);
        }
    }
}

uint64_t kl_hash_scenario_results(const kl_scenario_res_t *results, int n_jobs) {
    uint64_t h = 14695981039346656037ULL;
    for (int i = 0; i < n_jobs; i++) {
        const kl_scenario_res_t *r = &results[i];
        int64_t q1 = (int64_t)llround(r->demand_fulfillment_pct * 1e6);
        int64_t q2 = (int64_t)llround(r->expired_per_1000 * 1e6);
        int64_t q3 = (int64_t)llround(r->median_wait_hours * 1e6);
        int64_t q4 = (int64_t)llround(r->mean_route_dist_su * 1e6);
        h = kl_fnv1a64(&r->scenario_id, sizeof(r->scenario_id), h);
        h = kl_fnv1a64(&r->ledger.units_allocated, sizeof(r->ledger.units_allocated), h);
        h = kl_fnv1a64(&r->observed_pairs, sizeof(r->observed_pairs), h);
        h = kl_fnv1a64(&q1, sizeof(q1), h);
        h = kl_fnv1a64(&q2, sizeof(q2), h);
        h = kl_fnv1a64(&q3, sizeof(q3), h);
        h = kl_fnv1a64(&q4, sizeof(q4), h);
    }
    return h;
}
