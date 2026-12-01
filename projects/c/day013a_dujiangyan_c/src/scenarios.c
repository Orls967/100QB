#include "scenarios.h"
#include "rng.h"

#include <math.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>

uint32_t dj_build_factorial_jobs(DjScenarioJob *jobs, bool small_mode) {
    uint32_t idx = 0;
    if (small_mode) {
        /* 180 balanced scenarios: 20 common backgrounds x 9 policies */
        for (uint32_t i = 0; i < DJ_SMALL_SCENARIOS; ++i) {
            uint32_t bg = i / DJ_NUM_POLICIES;
            jobs[idx].sc_id = idx;
            jobs[idx].dis_id = (uint16_t)(bg % DJ_NUM_DISRUPTIONS);
            jobs[idx].qual_id = (uint16_t)((bg * 3U) % DJ_NUM_QUALITIES);
            jobs[idx].tar_id = (uint16_t)(bg % DJ_NUM_TARIFFS);
            jobs[idx].cap_id = (uint16_t)((bg / 2U) % DJ_NUM_CAPACITIES);
            jobs[idx].con_id = (uint16_t)((bg / 3U) % DJ_NUM_CONTRACTS);
            jobs[idx].pol_id = (uint16_t)(i % DJ_NUM_POLICIES);
            idx++;
        }
        return idx;
    }

    for (uint16_t dis = 0; dis < DJ_NUM_DISRUPTIONS; ++dis) {
        for (uint16_t qual = 0; qual < DJ_NUM_QUALITIES; ++qual) {
            for (uint16_t tar = 0; tar < DJ_NUM_TARIFFS; ++tar) {
                for (uint16_t cap = 0; cap < DJ_NUM_CAPACITIES; ++cap) {
                    for (uint16_t con = 0; con < DJ_NUM_CONTRACTS; ++con) {
                        for (uint16_t pol = 0; pol < DJ_NUM_POLICIES; ++pol) {
                            jobs[idx].sc_id = idx;
                            jobs[idx].dis_id = dis;
                            jobs[idx].qual_id = qual;
                            jobs[idx].tar_id = tar;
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
    const DjRegistry *reg;
    const DjPairTable *pt;
    const DjScenarioJob *jobs;
    DjScenarioRow *rows;
    uint32_t start_idx;
    uint32_t end_idx;
    DjEcoAgg local_eco;
    uint64_t local_allocs;
    bool ok;
} DjWorkerArg;

static void *worker_entry(void *arg_ptr) {
    DjWorkerArg *arg = (DjWorkerArg *)arg_ptr;
    uint64_t *bitmap = (uint64_t *)malloc(DJ_BITMAP_WORDS * sizeof(uint64_t));
    if (!bitmap) {
        arg->ok = false;
        return NULL;
    }

    DjScenarioEvalOut eval_out;
    for (uint32_t i = arg->start_idx; i < arg->end_idx; ++i) {
        const DjScenarioJob *j = &arg->jobs[i];
        uint64_t loop_allocs = 0;
        dj_evaluate_scenario_pairs(arg->reg, arg->pt, j->sc_id,
                                   j->dis_id, j->qual_id, j->tar_id,
                                   j->cap_id, j->con_id, j->pol_id,
                                   bitmap, &eval_out, &loop_allocs);
        arg->local_allocs += loop_allocs;

        for (uint32_t eco = 0; eco < DJ_NUM_ECOSYSTEMS; ++eco) {
            dj_ledger_add(&arg->local_eco.eco_ledger[eco], &eval_out.eco[eco]);
            arg->local_eco.eco_qrej_kl[eco] += eval_out.eco_qrej_kl[eco];
            arg->local_eco.eco_conflict[eco] += eval_out.eco_conflict[eco];
        }

        DjScenarioRow *r = &arg->rows[i];
        r->sc_id = j->sc_id;
        r->dis_id = j->dis_id;
        r->qual_id = j->qual_id;
        r->tar_id = j->tar_id;
        r->cap_id = j->cap_id;
        r->con_id = j->con_id;
        r->pol_id = j->pol_id;

        r->vol_offered_kl = eval_out.total.offered_kl;
        r->vol_utilized_kl = eval_out.total.utilized_kl;
        r->vol_recycled_kl = eval_out.total.recycled_kl;
        r->vol_rejected_kl = eval_out.total.rejected_kl;
        r->vol_lost_kl = eval_out.total.lost_kl;
        r->vol_stored_kl = eval_out.total.stored_kl;

        double off = (eval_out.total.offered_kl > 0) ? (double)eval_out.total.offered_kl : 1.0;
        r->utilization_ratio = (double)eval_out.total.utilized_kl / off;
        r->recycle_ratio = (double)eval_out.total.recycled_kl / off;
        r->rejection_ratio = (double)eval_out.total.rejected_kl / off;
        r->loss_ratio = (double)eval_out.total.lost_kl / off;
        r->storage_ratio = (double)eval_out.total.stored_kl / off;
        r->quality_compliance_ratio = (double)eval_out.quality_ok_kl / off;
        r->salt_intrusion_idx = (double)eval_out.salt_impact_sum / (double)DJ_NUM_PAIRS;
        r->crop_failure_idx = (double)eval_out.crop_fail_sum / (double)DJ_NUM_PAIRS;
        r->upstream_downstream_conflict_idx = (double)eval_out.conflict_sum / (double)DJ_NUM_PAIRS;
        r->conveyance_cost_k = (double)eval_out.cost_k_sum / 1000.0;
        r->equity_gini = eval_out.equity_gini;
        r->basin_resilience_score = eval_out.basin_resilience_score;

        r->observed_pairs = eval_out.observed_pairs;
        r->missing_pairs = eval_out.missing_pairs;
        r->self_pairs = eval_out.self_pairs;
        r->unbalanced_eco_count = eval_out.unbalanced_eco_count;
    }

    free(bitmap);
    arg->ok = true;
    return NULL;
}

bool dj_run_factorial_workers(const DjRegistry *reg,
                              const DjPairTable *pt,
                              const DjScenarioJob *jobs,
                              uint32_t n_jobs,
                              int workers,
                              DjScenarioRow *rows,
                              DjEcoAgg *eco_agg,
                              uint64_t *total_loop_allocs) {
    if (workers < 1) workers = 1;
    if (workers > 32) workers = 32;
    if ((uint32_t)workers > n_jobs && n_jobs > 0U) workers = (int)n_jobs;

    memset(eco_agg, 0, sizeof(*eco_agg));
    if (total_loop_allocs) *total_loop_allocs = 0ULL;

    DjWorkerArg *args = (DjWorkerArg *)calloc((size_t)workers, sizeof(DjWorkerArg));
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
    /* Deterministic ordered reduction across workers 0..workers-1 */
    for (int w = 0; w < workers; ++w) {
        if (!args[w].ok) all_ok = false;
        if (total_loop_allocs) *total_loop_allocs += args[w].local_allocs;
        for (uint32_t eco = 0; eco < DJ_NUM_ECOSYSTEMS; ++eco) {
            dj_ledger_add(&eco_agg->eco_ledger[eco], &args[w].local_eco.eco_ledger[eco]);
            eco_agg->eco_qrej_kl[eco] += args[w].local_eco.eco_qrej_kl[eco];
            eco_agg->eco_conflict[eco] += args[w].local_eco.eco_conflict[eco];
        }
    }

    free(args);
    free(threads);
    return all_ok;
}

uint64_t dj_hash_scenario_rows(const DjScenarioRow *rows, uint32_t n_rows) {
    uint64_t h = dj_fnv1a_init();
    for (uint32_t i = 0; i < n_rows; ++i) {
        const DjScenarioRow *r = &rows[i];
        h = dj_fnv1a_u64(h, (uint64_t)r->sc_id);
        h = dj_fnv1a_u64(h, (uint64_t)r->vol_offered_kl);
        h = dj_fnv1a_u64(h, (uint64_t)r->vol_utilized_kl);
        h = dj_fnv1a_u64(h, (uint64_t)r->vol_recycled_kl);
        h = dj_fnv1a_u64(h, (uint64_t)r->vol_rejected_kl);
        h = dj_fnv1a_u64(h, (uint64_t)r->vol_lost_kl);
        h = dj_fnv1a_u64(h, (uint64_t)r->vol_stored_kl);
        h = dj_fnv1a_u64(h, (uint64_t)llround(r->basin_resilience_score * 1000000.0));
        h = dj_fnv1a_u64(h, (uint64_t)llround(r->salt_intrusion_idx * 1000000.0));
        h = dj_fnv1a_u64(h, (uint64_t)r->observed_pairs);
        h = dj_fnv1a_u64(h, (uint64_t)r->missing_pairs);
    }
    return h;
}

bool dj_run_crn_sentinel_study(const DjRegistry *reg,
                               const DjPairTable *pt,
                               DjCrnSummary *out) {
    memset(out, 0, sizeof(*out));
    const uint32_t n_sent = 48U;
    out->n_sentinels = n_sent;

    uint64_t *bitmap = (uint64_t *)malloc(DJ_BITMAP_WORDS * sizeof(uint64_t));
    if (!bitmap) return false;

    double res_vals[DJ_NUM_POLICIES][48];
    double salt_vals[DJ_NUM_POLICIES][48];
    double up_qrej[48];
    double down_qrej[48];

    DjScenarioEvalOut eval_out;
    for (uint32_t s = 0; s < n_sent; ++s) {
        uint16_t dis = (uint16_t)(s % DJ_NUM_DISRUPTIONS);
        uint16_t qual = (uint16_t)((s * 5U) % DJ_NUM_QUALITIES);
        uint16_t tar = (uint16_t)(s % DJ_NUM_TARIFFS);
        uint16_t cap = (uint16_t)((s / 2U) % DJ_NUM_CAPACITIES);
        uint16_t con = (uint16_t)((s / 3U) % DJ_NUM_CONTRACTS);

        for (uint16_t pol = 0; pol < DJ_NUM_POLICIES; ++pol) {
            /* CRN: same sentinel seed index 's' across all 9 policies */
            dj_evaluate_scenario_pairs(reg, pt, 1000000U + s, dis, qual, tar, cap, con, pol,
                                       bitmap, &eval_out, NULL);
            res_vals[pol][s] = eval_out.basin_resilience_score;
            salt_vals[pol][s] = (eval_out.total.utilized_kl > 0)
                                    ? ((double)eval_out.salt_impact_sum / (double)eval_out.total.utilized_kl)
                                    : 0.0;

            if (pol == 0U) {
                /* Upstream E26..E28 vs Downstream E23..E25 quality rejection ratio */
                double up_off = 0.0, up_rej = 0.0;
                for (uint32_t e = 26; e <= 28; ++e) {
                    up_off += (double)eval_out.eco[e].offered_kl;
                    up_rej += (double)eval_out.eco_qrej_kl[e];
                }
                double dn_off = 0.0, dn_rej = 0.0;
                for (uint32_t e = 23; e <= 25; ++e) {
                    dn_off += (double)eval_out.eco[e].offered_kl;
                    dn_rej += (double)eval_out.eco_qrej_kl[e];
                }
                up_qrej[s] = (up_off > 0.0) ? (up_rej / up_off) : 0.0;
                down_qrej[s] = (dn_off > 0.0) ? (dn_rej / dn_off) : 0.0;
            }
        }
    }

    free(bitmap);

    for (uint16_t pol = 0; pol < DJ_NUM_POLICIES; ++pol) {
        DjCrnPolicyStat *ps = &out->policies[pol];
        ps->policy_id = pol;
        ps->policy_name = reg->policies[pol].name;

        double sum = 0.0, s_sum = 0.0;
        double d_sum = 0.0, sd_sum = 0.0;
        for (uint32_t s = 0; s < n_sent; ++s) {
            sum += res_vals[pol][s];
            s_sum += salt_vals[pol][s];
            d_sum += (res_vals[pol][s] - res_vals[0][s]);
            sd_sum += (salt_vals[pol][s] - salt_vals[0][s]);
        }
        double mean = sum / (double)n_sent;
        double smean = s_sum / (double)n_sent;
        double dmean = d_sum / (double)n_sent;
        double sdmean = sd_sum / (double)n_sent;

        double var = 0.0, dvar = 0.0, sdvar = 0.0;
        for (uint32_t s = 0; s < n_sent; ++s) {
            double v = res_vals[pol][s] - mean;
            var += v * v;
            double dv = (res_vals[pol][s] - res_vals[0][s]) - dmean;
            dvar += dv * dv;
            double sdv = (salt_vals[pol][s] - salt_vals[0][s]) - sdmean;
            sdvar += sdv * sdv;
        }
        double se = sqrt((var / (double)(n_sent - 1U)) / (double)n_sent);
        double dse = sqrt((dvar / (double)(n_sent - 1U)) / (double)n_sent);
        double sdse = sqrt((sdvar / (double)(n_sent - 1U)) / (double)n_sent);

        ps->mean_resilience = mean;
        ps->ci95 = 1.96 * se;
        ps->diff_vs_ctrl = dmean;
        ps->t_stat = (pol == 0U || dse <= 1e-15) ? 0.0 : (dmean / dse);
        ps->ge_3se = (fabs(ps->t_stat) >= 3.0);

        ps->mean_salt_idx = smean;
        ps->salt_diff_vs_ctrl = sdmean;
        ps->salt_t_stat = (pol == 0U || sdse <= 1e-15) ? 0.0 : (sdmean / sdse);
        ps->salt_ge_3se = (fabs(ps->salt_t_stat) >= 3.0);
    }

    double u_sum = 0.0, dn_sum = 0.0, g_sum = 0.0;
    for (uint32_t s = 0; s < n_sent; ++s) {
        u_sum += up_qrej[s];
        dn_sum += down_qrej[s];
        g_sum += (down_qrej[s] - up_qrej[s]);
    }
    out->up_qrej_mean = u_sum / (double)n_sent;
    out->down_qrej_mean = dn_sum / (double)n_sent;
    out->grad_diff = g_sum / (double)n_sent;

    double g_var = 0.0;
    for (uint32_t s = 0; s < n_sent; ++s) {
        double dv = (down_qrej[s] - up_qrej[s]) - out->grad_diff;
        g_var += dv * dv;
    }
    double g_se = sqrt((g_var / (double)(n_sent - 1U)) / (double)n_sent);
    out->grad_t_stat = (g_se > 1e-15) ? (out->grad_diff / g_se) : 0.0;
    out->grad_ge_3se = (fabs(out->grad_t_stat) >= 3.0);

    return true;
}

bool dj_run_quality_sensitivity_study(const DjRegistry *reg,
                                      const DjPairTable *pt,
                                      DjQualitySensitivity *out) {
    memset(out, 0, sizeof(*out));
    const uint32_t n_pairs = 96U;
    out->n_pairs = n_pairs;

    uint64_t *bitmap = (uint64_t *)malloc(DJ_BITMAP_WORDS * sizeof(uint64_t));
    if (!bitmap) return false;

    double *diffs = (double *)malloc((size_t)n_pairs * sizeof(double));
    if (!diffs) {
        free(bitmap);
        return false;
    }

    double low_sum = 0.0, high_sum = 0.0;
    DjScenarioEvalOut e_low, e_high;
    for (uint32_t i = 0; i < n_pairs; ++i) {
        uint16_t dis = (uint16_t)(i % DJ_NUM_DISRUPTIONS);
        uint16_t tar = (uint16_t)((i / 2U) % DJ_NUM_TARIFFS);
        uint16_t cap = (uint16_t)((i / 3U) % DJ_NUM_CAPACITIES);
        uint16_t con = (uint16_t)((i / 5U) % DJ_NUM_CONTRACTS);
        uint16_t pol = (uint16_t)(i % DJ_NUM_POLICIES);

        /* Compare QUAL_01 (CleanHighland) vs QUAL_09 (ElevatedSaline) */
        dj_evaluate_scenario_pairs(reg, pt, 2000000U + i, dis, 1U, tar, cap, con, pol,
                                   bitmap, &e_low, NULL);
        dj_evaluate_scenario_pairs(reg, pt, 2000000U + i, dis, 9U, tar, cap, con, pol,
                                   bitmap, &e_high, NULL);

        double u_low = (double)e_low.total.utilized_kl / (double)e_low.total.offered_kl;
        double u_high = (double)e_high.total.utilized_kl / (double)e_high.total.offered_kl;
        low_sum += u_low;
        high_sum += u_high;
        diffs[i] = u_low - u_high;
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
