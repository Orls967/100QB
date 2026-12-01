#include "scenarios.h"
#include "rng.h"

#include <math.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>

uint32_t sy_build_factorial_jobs(SyScenarioJob *jobs, bool small_mode) {
    uint32_t idx = 0;
    uint32_t limit = small_mode ? SY_SMALL_SCENARIOS : SY_NUM_SCENARIOS;

    for (uint16_t dis = 0; dis < SY_NUM_DISRUPTIONS && idx < limit; ++dis) {
        for (uint16_t qual = 0; qual < SY_NUM_QUALITIES && idx < limit; ++qual) {
            for (uint16_t prc = 0; prc < SY_NUM_PRICES && idx < limit; ++prc) {
                for (uint16_t cap = 0; cap < SY_NUM_CAPACITIES && idx < limit; ++cap) {
                    for (uint16_t con = 0; con < SY_NUM_CONTRACTS && idx < limit; ++con) {
                        for (uint16_t pol = 0; pol < SY_NUM_POLICIES && idx < limit; ++pol) {
                            jobs[idx].sc_id = idx;
                            jobs[idx].dis_id = dis;
                            jobs[idx].qual_id = qual;
                            jobs[idx].prc_id = prc;
                            jobs[idx].cap_id = cap;
                            jobs[idx].con_id = con;
                            jobs[idx].pol_id = pol;
                            idx++;
                        }
                    }
                }
            }
        }
    }
    return idx;
}

typedef struct {
    const SyRegistry *reg;
    const SyPairTable *pt;
    const SyScenarioJob *jobs;
    SyScenarioRow *rows;
    uint32_t start_idx;
    uint32_t end_idx;
    SyEcoAgg local_eco;
    uint64_t local_allocs;
    bool ok;
} SyWorkerArg;

static void *worker_entry(void *arg_ptr) {
    SyWorkerArg *arg = (SyWorkerArg *)arg_ptr;
    uint64_t *bitmap = (uint64_t *)malloc(SY_BITMAP_WORDS * sizeof(uint64_t));
    if (!bitmap) {
        arg->ok = false;
        return NULL;
    }

    SyScenarioEvalOut eval_out;
    for (uint32_t i = arg->start_idx; i < arg->end_idx; ++i) {
        const SyScenarioJob *j = &arg->jobs[i];
        uint64_t loop_allocs = 0;
        sy_evaluate_scenario_pairs(arg->reg, arg->pt, j->sc_id,
                                   j->dis_id, j->qual_id, j->prc_id,
                                   j->cap_id, j->con_id, j->pol_id,
                                   bitmap, &eval_out, &loop_allocs);
        arg->local_allocs += loop_allocs;

        for (uint32_t eco = 0; eco < SY_NUM_ECOSYSTEMS; ++eco) {
            sy_ledger_add(&arg->local_eco.eco_ledger[eco], &eval_out.eco[eco]);
            arg->local_eco.eco_drej_ph[eco] += eval_out.eco_drej_ph[eco];
            arg->local_eco.eco_conflict[eco] += eval_out.eco_conflict[eco];
        }

        SyScenarioRow *r = &arg->rows[i];
        r->sc_id = j->sc_id;
        r->dis_id = j->dis_id;
        r->qual_id = j->qual_id;
        r->prc_id = j->prc_id;
        r->cap_id = j->cap_id;
        r->con_id = j->con_id;
        r->pol_id = j->pol_id;

        r->quota_offered = eval_out.total.offered_ph;
        r->quota_served = eval_out.total.served_ph;
        r->quota_diverted = eval_out.total.diverted_ph;
        r->quota_rejected = eval_out.total.rejected_ph;
        r->quota_noshow = eval_out.total.noshow_ph;
        r->quota_waitlisted = eval_out.total.waitlisted_ph;

        double off = (eval_out.total.offered_ph > 0) ? (double)eval_out.total.offered_ph : 1.0;
        r->served_ratio = (double)eval_out.total.served_ph / off;
        r->diverted_ratio = (double)eval_out.total.diverted_ph / off;
        r->overcrowding_idx = (double)eval_out.overcrowding_sum / (double)SY_NUM_PAIRS;
        r->eco_damage_idx = (double)eval_out.eco_damage_sum / (double)SY_NUM_PAIRS;
        r->resident_conflict_idx = (double)eval_out.conflict_sum / (double)SY_NUM_PAIRS;
        r->experience_quality = (eval_out.total.served_ph > 0)
                                    ? ((double)eval_out.exp_quality_sum / (double)eval_out.total.served_ph)
                                    : 0.0;
        r->service_cost_k = (double)eval_out.cost_k_sum / 1000.0;
        r->equity_gini = eval_out.equity_gini;
        r->satoyama_resilience = eval_out.satoyama_resilience;

        r->observed_pairs = eval_out.observed_pairs;
        r->missing_pairs = eval_out.missing_pairs;
        r->self_pairs = eval_out.self_pairs;
        r->unbalanced_eco_count = eval_out.unbalanced_eco_count;
    }

    free(bitmap);
    arg->ok = true;
    return NULL;
}

bool sy_run_factorial_workers(const SyRegistry *reg,
                              const SyPairTable *pt,
                              const SyScenarioJob *jobs,
                              uint32_t n_jobs,
                              int workers,
                              SyScenarioRow *rows,
                              SyEcoAgg *eco_agg,
                              uint64_t *total_loop_allocs) {
    if (workers < 1) workers = 1;
    if (workers > 32) workers = 32;
    if ((uint32_t)workers > n_jobs && n_jobs > 0U) workers = (int)n_jobs;

    memset(eco_agg, 0, sizeof(*eco_agg));
    if (total_loop_allocs) *total_loop_allocs = 0ULL;

    SyWorkerArg *args = (SyWorkerArg *)calloc((size_t)workers, sizeof(SyWorkerArg));
    pthread_t *threads = (pthread_t *)calloc((size_t)workers, sizeof(pthread_t));
    if (!args || !threads) {
        free(args);
        free(threads);
        return false;
    }

    uint32_t base = n_jobs / (uint32_t)workers;
    uint32_t rem = n_jobs % (uint32_t)workers;
    uint32_t cur = 0;

    for (int w = 0; w < workers; ++w) {
        uint32_t cnt = base + ((uint32_t)w < rem ? 1U : 0U);
        args[w].reg = reg;
        args[w].pt = pt;
        args[w].jobs = jobs;
        args[w].rows = rows;
        args[w].start_idx = cur;
        args[w].end_idx = cur + cnt;
        cur += cnt;
    }

    if (workers == 1) {
        worker_entry(&args[0]);
    } else {
        for (int w = 0; w < workers; ++w) {
            if (pthread_create(&threads[w], NULL, worker_entry, &args[w]) != 0) {
                free(args);
                free(threads);
                return false;
            }
        }
        for (int w = 0; w < workers; ++w) {
            pthread_join(threads[w], NULL);
        }
    }

    bool all_ok = true;
    for (int w = 0; w < workers; ++w) {
        if (!args[w].ok) all_ok = false;
        if (total_loop_allocs) *total_loop_allocs += args[w].local_allocs;
        for (uint32_t eco = 0; eco < SY_NUM_ECOSYSTEMS; ++eco) {
            sy_ledger_add(&eco_agg->eco_ledger[eco], &args[w].local_eco.eco_ledger[eco]);
            eco_agg->eco_drej_ph[eco] += args[w].local_eco.eco_drej_ph[eco];
            eco_agg->eco_conflict[eco] += args[w].local_eco.eco_conflict[eco];
        }
    }

    free(args);
    free(threads);
    return all_ok;
}

uint64_t sy_hash_scenario_rows(const SyScenarioRow *rows, uint32_t n_rows) {
    uint64_t h = sy_fnv1a_init();
    for (uint32_t i = 0; i < n_rows; ++i) {
        const SyScenarioRow *r = &rows[i];
        h = sy_fnv1a_u64(h, (uint64_t)r->sc_id);
        h = sy_fnv1a_u64(h, (uint64_t)r->quota_offered);
        h = sy_fnv1a_u64(h, (uint64_t)r->quota_served);
        h = sy_fnv1a_u64(h, (uint64_t)r->quota_diverted);
        h = sy_fnv1a_u64(h, (uint64_t)r->quota_rejected);
        h = sy_fnv1a_u64(h, (uint64_t)r->quota_noshow);
        h = sy_fnv1a_u64(h, (uint64_t)r->quota_waitlisted);
        h = sy_fnv1a_u64(h, (uint64_t)llround(r->satoyama_resilience * 1000000.0));
        h = sy_fnv1a_u64(h, (uint64_t)llround(r->overcrowding_idx * 1000000.0));
        h = sy_fnv1a_u64(h, (uint64_t)r->observed_pairs);
        h = sy_fnv1a_u64(h, (uint64_t)r->missing_pairs);
    }
    return h;
}

static void paired_t_stats(const double *a, const double *b, uint32_t n,
                           double *mean_diff_out, double *t_out) {
    double sum = 0.0;
    for (uint32_t i = 0; i < n; ++i) sum += (a[i] - b[i]);
    double mean = sum / (double)n;
    double var = 0.0;
    for (uint32_t i = 0; i < n; ++i) {
        double d = (a[i] - b[i]) - mean;
        var += d * d;
    }
    double se = sqrt((var / (double)(n - 1U)) / (double)n);
    *mean_diff_out = mean;
    *t_out = (se > 1e-15) ? (mean / se) : 0.0;
}

bool sy_run_crn_sentinel_study(const SyRegistry *reg,
                               const SyPairTable *pt,
                               SyCrnSummary *out) {
    memset(out, 0, sizeof(*out));
    const uint32_t n_sent = 48U;
    out->n_sentinels = n_sent;

    uint64_t *bitmap = (uint64_t *)malloc(SY_BITMAP_WORDS * sizeof(uint64_t));
    if (!bitmap) return false;

    double res_vals[SY_NUM_POLICIES][48];
    double ovc_vals[SY_NUM_POLICIES][48];
    double srv_vals[SY_NUM_POLICIES][48];
    double strong_peak_p0[48], strong_peak_p7[48];
    double steady_peak_p0[48];
    double cross_rej[48], within_rej[48];

    SyScenarioEvalOut eval_out;
    for (uint32_t s = 0; s < n_sent; ++s) {
        uint16_t dis = (uint16_t)(s % SY_NUM_DISRUPTIONS);
        uint16_t qual = (uint16_t)((s * 4U) % SY_NUM_QUALITIES);
        uint16_t prc = (uint16_t)(s % SY_NUM_PRICES);
        uint16_t cap = (uint16_t)((s / 2U) % SY_NUM_CAPACITIES);
        uint16_t con = (uint16_t)((s / 3U) % SY_NUM_CONTRACTS);

        for (uint16_t pol = 0; pol < SY_NUM_POLICIES; ++pol) {
            sy_evaluate_scenario_pairs(reg, pt, 1000000U + s, dis, qual, prc, cap, con, pol,
                                       bitmap, &eval_out, NULL);
            res_vals[pol][s] = eval_out.satoyama_resilience;
            ovc_vals[pol][s] = (double)eval_out.overcrowding_sum / (double)SY_NUM_PAIRS;
            srv_vals[pol][s] = (double)eval_out.total.served_ph / (double)eval_out.total.offered_ph;

            if (pol == 0U || pol == 7U) {
                double sp_sum = 0.0, st_sum = 0.0;
                uint32_t sp_n = 0, st_n = 0;
                for (uint32_t e = 0; e < SY_NUM_ECOSYSTEMS; ++e) {
                    if (reg->ecosystems[e].season == SEASON_STRONG) {
                        sp_sum += (double)eval_out.eco_peak_density_bp[e];
                        sp_n++;
                    } else if (reg->ecosystems[e].season == SEASON_STEADY) {
                        st_sum += (double)eval_out.eco_peak_density_bp[e];
                        st_n++;
                    }
                }
                if (pol == 0U) {
                    strong_peak_p0[s] = sp_sum / (double)sp_n;
                    steady_peak_p0[s] = st_sum / (double)st_n;
                    cross_rej[s] = (eval_out.cross_offered_ph > 0)
                                       ? ((double)eval_out.cross_rejected_ph / (double)eval_out.cross_offered_ph)
                                       : 0.0;
                    within_rej[s] = (eval_out.within_offered_ph > 0)
                                        ? ((double)eval_out.within_rejected_ph / (double)eval_out.within_offered_ph)
                                        : 0.0;
                } else {
                    strong_peak_p7[s] = sp_sum / (double)sp_n;
                }
            }
        }
    }
    free(bitmap);

    for (uint16_t pol = 0; pol < SY_NUM_POLICIES; ++pol) {
        SyCrnPolicyStat *ps = &out->policies[pol];
        ps->policy_id = pol;
        ps->policy_name = reg->policies[pol].name;

        double sum = 0.0, ovc_s = 0.0, srv_s = 0.0;
        for (uint32_t s = 0; s < n_sent; ++s) {
            sum += res_vals[pol][s];
            ovc_s += ovc_vals[pol][s];
            srv_s += srv_vals[pol][s];
        }
        ps->mean_resilience = sum / (double)n_sent;
        ps->mean_overcrowd = ovc_s / (double)n_sent;
        ps->mean_served = srv_s / (double)n_sent;

        double var = 0.0;
        for (uint32_t s = 0; s < n_sent; ++s) {
            double v = res_vals[pol][s] - ps->mean_resilience;
            var += v * v;
        }
        ps->ci95 = 1.96 * sqrt((var / (double)(n_sent - 1U)) / (double)n_sent);

        if (pol == 0U) {
            ps->diff_vs_ctrl = 0.0;
            ps->t_stat = 0.0;
            ps->ge_3se = false;
        } else {
            paired_t_stats(res_vals[pol], res_vals[0], n_sent, &ps->diff_vs_ctrl, &ps->t_stat);
            ps->ge_3se = (fabs(ps->t_stat) >= 3.0);
            paired_t_stats(ovc_vals[pol], ovc_vals[0], n_sent, &ps->overcrowd_diff, &ps->overcrowd_t);
            paired_t_stats(srv_vals[pol], srv_vals[0], n_sent, &ps->served_diff, &ps->served_t);
        }
    }

    paired_t_stats(strong_peak_p7, strong_peak_p0, n_sent,
                   &out->offseason_peak_ratio_diff, &out->offseason_t_stat);
    out->offseason_ge_3se = (fabs(out->offseason_t_stat) >= 3.0);

    double sp_m = 0.0, st_m = 0.0, cr_m = 0.0, wi_m = 0.0;
    for (uint32_t s = 0; s < n_sent; ++s) {
        sp_m += strong_peak_p0[s];
        st_m += steady_peak_p0[s];
        cr_m += cross_rej[s];
        wi_m += within_rej[s];
    }
    out->strong_peak_mean = sp_m / (double)n_sent;
    out->steady_peak_mean = st_m / (double)n_sent;
    paired_t_stats(strong_peak_p0, steady_peak_p0, n_sent, &out->seasonal_diff, &out->seasonal_t_stat);
    out->seasonal_ge_3se = (fabs(out->seasonal_t_stat) >= 3.0);

    out->cross_rej_mean = cr_m / (double)n_sent;
    out->within_rej_mean = wi_m / (double)n_sent;
    paired_t_stats(cross_rej, within_rej, n_sent, &out->cross_diff, &out->cross_t_stat);
    out->cross_ge_3se = (fabs(out->cross_t_stat) >= 3.0);

    return true;
}

bool sy_run_quality_sensitivity_study(const SyRegistry *reg,
                                      const SyPairTable *pt,
                                      SyQualitySensitivity *out) {
    memset(out, 0, sizeof(*out));
    const uint32_t n_pairs = 96U;
    out->n_pairs = n_pairs;

    uint64_t *bitmap = (uint64_t *)malloc(SY_BITMAP_WORDS * sizeof(uint64_t));
    double *diffs = (double *)malloc((size_t)n_pairs * sizeof(double));
    if (!bitmap || !diffs) {
        free(bitmap);
        free(diffs);
        return false;
    }

    double low_sum = 0.0, high_sum = 0.0;
    SyScenarioEvalOut e_low, e_high;
    for (uint32_t i = 0; i < n_pairs; ++i) {
        uint16_t dis = (uint16_t)(i % SY_NUM_DISRUPTIONS);
        uint16_t prc = (uint16_t)((i / 2U) % SY_NUM_PRICES);
        uint16_t cap = (uint16_t)((i / 3U) % SY_NUM_CAPACITIES);
        uint16_t con = (uint16_t)((i / 5U) % SY_NUM_CONTRACTS);
        uint16_t pol = (uint16_t)(i % SY_NUM_POLICIES);

        sy_evaluate_scenario_pairs(reg, pt, 2000000U + i, dis, 1U, prc, cap, con, pol,
                                   bitmap, &e_low, NULL);
        sy_evaluate_scenario_pairs(reg, pt, 2000000U + i, dis, 11U, prc, cap, con, pol,
                                   bitmap, &e_high, NULL);

        low_sum += e_low.satoyama_resilience;
        high_sum += e_high.satoyama_resilience;
        diffs[i] = e_low.satoyama_resilience - e_high.satoyama_resilience;
    }

    out->mean_low = low_sum / (double)n_pairs;
    out->mean_high = high_sum / (double)n_pairs;
    out->mean_shift = out->mean_low - out->mean_high;

    double var = 0.0;
    for (uint32_t i = 0; i < n_pairs; ++i) {
        double d = diffs[i] - out->mean_shift;
        var += d * d;
    }
    double se = sqrt((var / (double)(n_pairs - 1U)) / (double)n_pairs);
    out->t_stat = (se > 1e-15) ? (out->mean_shift / se) : 0.0;
    out->ge_3se = (fabs(out->t_stat) >= 3.0);

    free(diffs);
    free(bitmap);
    return true;
}
