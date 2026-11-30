#include "scenarios.h"
#include "rng.h"
#include <math.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>

int build_factorial_jobs(ScenarioJob *out, int small_mode) {
    if (!small_mode) {
        int idx = 0;
        for (int d = 0; d < NUM_DISRUPTION; d++) {
            for (int q = 0; q < NUM_QUALITY; q++) {
                for (int c = 0; c < NUM_COST; c++) {
                    for (int k = 0; k < NUM_CAP; k++) {
                        for (int r = 0; r < NUM_CONTRACT; r++) {
                            for (int p = 0; p < NUM_POLICY; p++) {
                                out[idx].sc_id = (uint32_t)idx;
                                out[idx].dis_id = d;
                                out[idx].qual_id = q;
                                out[idx].cost_id = c;
                                out[idx].cap_id = k;
                                out[idx].cont_id = r;
                                out[idx].pol_id = p;
                                idx++;
                            }
                        }
                    }
                }
            }
        }
        return idx;
    }

    /* Prime stride 359 coprime to 64800 for stratified 180-scenario slice */
    for (int i = 0; i < SMALL_SCENARIOS; i++) {
        int g = (i * 359) % TOTAL_SCENARIOS;
        int tmp = g;
        int p = tmp % NUM_POLICY; tmp /= NUM_POLICY;
        int r = tmp % NUM_CONTRACT; tmp /= NUM_CONTRACT;
        int k = tmp % NUM_CAP; tmp /= NUM_CAP;
        int c = tmp % NUM_COST; tmp /= NUM_COST;
        int q = tmp % NUM_QUALITY; tmp /= NUM_QUALITY;
        int d = tmp % NUM_DISRUPTION;
        out[i].sc_id = (uint32_t)g;
        out[i].dis_id = d;
        out[i].qual_id = q;
        out[i].cost_id = c;
        out[i].cap_id = k;
        out[i].cont_id = r;
        out[i].pol_id = p;
    }
    return SMALL_SCENARIOS;
}

typedef struct {
    const AllPairsTables *tables;
    const ScenarioJob *jobs;
    ScenarioResult *results;
    int start_idx;
    int end_idx;
} WorkerArg;

static void *worker_fn(void *arg) {
    WorkerArg *wa = (WorkerArg *)arg;
    for (int i = wa->start_idx; i < wa->end_idx; i++) {
        const ScenarioJob *j = &wa->jobs[i];
        wa->results[i] = evaluate_scenario_pairs(
            wa->tables, j->sc_id, j->dis_id, j->qual_id, j->cost_id, j->cap_id, j->cont_id, j->pol_id
        );
    }
    return NULL;
}

static uint64_t hash_scenario_result(const ScenarioResult *r, uint64_t h) {
    char buf[256];
    int len = snprintf(buf, sizeof(buf),
        "sc_%05u,%lld,%lld,%lld,%lld,%lld,%lld,%.6f,%d,%d,%d",
        r->sc_id, (long long)r->flow_in, (long long)r->aligned_reused,
        (long long)r->recovered, (long long)r->rejected, (long long)r->rule_lost,
        (long long)r->stored, r->align_ratio, r->accepted_pairs, r->rejected_pairs, r->stored_pairs
    );
    return fnv1a_bytes(buf, (size_t)len, h);
}

void run_factorial_pthreads(
    const AllPairsTables *tables,
    const ScenarioJob *jobs,
    int n_jobs,
    int workers,
    ScenarioResult *out_results,
    uint64_t *out_combined_hash
) {
    if (workers < 1) workers = 1;
    if (workers > n_jobs) workers = n_jobs;

    if (workers == 1) {
        WorkerArg wa = {tables, jobs, out_results, 0, n_jobs};
        worker_fn(&wa);
    } else {
        pthread_t *threads = (pthread_t *)malloc((size_t)workers * sizeof(pthread_t));
        WorkerArg *args = (WorkerArg *)malloc((size_t)workers * sizeof(WorkerArg));
        int base = n_jobs / workers;
        int rem = n_jobs % workers;
        int cur = 0;
        for (int w = 0; w < workers; w++) {
            int cnt = base + (w < rem ? 1 : 0);
            args[w].tables = tables;
            args[w].jobs = jobs;
            args[w].results = out_results;
            args[w].start_idx = cur;
            args[w].end_idx = cur + cnt;
            cur += cnt;
            pthread_create(&threads[w], NULL, worker_fn, &args[w]);
        }
        for (int w = 0; w < workers; w++) {
            pthread_join(threads[w], NULL);
        }
        free(threads);
        free(args);
    }

    if (out_combined_hash) {
        uint64_t h = FNV_OFFSET_64;
        for (int i = 0; i < n_jobs; i++) {
            h = hash_scenario_result(&out_results[i], h);
        }
        *out_combined_hash = h;
    }
}

uint64_t hash_worker_run(const AllPairsTables *tables, int workers, int small_mode) {
    int cap = small_mode ? SMALL_SCENARIOS : TOTAL_SCENARIOS;
    ScenarioJob *jobs = (ScenarioJob *)malloc((size_t)cap * sizeof(ScenarioJob));
    ScenarioResult *res = (ScenarioResult *)malloc((size_t)cap * sizeof(ScenarioResult));
    int n = build_factorial_jobs(jobs, small_mode);
    uint64_t h = 0;
    run_factorial_pthreads(tables, jobs, n, workers, res, &h);
    free(jobs);
    free(res);
    return h;
}

CRNStudyResult run_crn_sentinel_study(const AllPairsTables *tables, int workers) {
    int total = NUM_SENTINELS * SENTINEL_REPS * NUM_POLICY; /* 768 * 9 = 6,912 */
    ScenarioJob *jobs = (ScenarioJob *)malloc((size_t)total * sizeof(ScenarioJob));
    ScenarioResult *res = (ScenarioResult *)malloc((size_t)total * sizeof(ScenarioResult));

    int idx = 0;
    for (int s = 0; s < NUM_SENTINELS; s++) {
        int dis_id = s % NUM_DISRUPTION;
        int qual_id = (s * 3) % NUM_QUALITY;
        int cost_id = (s * 2) % NUM_COST;
        int cap_id = s % NUM_CAP;
        int cont_id = (s / 2) % NUM_CONTRACT;
        for (int rep = 0; rep < SENTINEL_REPS; rep++) {
            uint32_t base_sc = (uint32_t)(70000 + s * SENTINEL_REPS + rep);
            for (int p = 0; p < NUM_POLICY; p++) {
                jobs[idx].sc_id = base_sc * 10U + (uint32_t)p;
                jobs[idx].dis_id = dis_id;
                jobs[idx].qual_id = qual_id;
                jobs[idx].cost_id = cost_id;
                jobs[idx].cap_id = cap_id;
                jobs[idx].cont_id = cont_id;
                jobs[idx].pol_id = p;
                idx++;
            }
        }
    }

    run_factorial_pthreads(tables, jobs, total, workers, res, NULL);

    int n_pair = NUM_SENTINELS * SENTINEL_REPS; /* 768 */
    double *vals = (double *)malloc((size_t)n_pair * sizeof(double));
    double *diffs = (double *)malloc((size_t)n_pair * sizeof(double));

    CRNStudyResult out;
    out.num_sentinels = NUM_SENTINELS;
    out.reps = SENTINEL_REPS;
    out.total_evals = total;

    for (int p = 0; p < NUM_POLICY; p++) {
        double sum = 0.0, dsum = 0.0;
        for (int k = 0; k < n_pair; k++) {
            double v = res[k * NUM_POLICY + p].align_ratio;
            double c = res[k * NUM_POLICY + 0].align_ratio;
            vals[k] = v;
            diffs[k] = v - c;
            sum += v;
            dsum += (v - c);
        }
        double mean = sum / (double)n_pair;
        double dmean = dsum / (double)n_pair;
        double var = 0.0, dvar = 0.0;
        for (int k = 0; k < n_pair; k++) {
            double dv = vals[k] - mean;
            double dd = diffs[k] - dmean;
            var += dv * dv;
            dvar += dd * dd;
        }
        double se = sqrt(var / (double)(n_pair - 1)) / sqrt((double)n_pair);
        double dse = sqrt(dvar / (double)(n_pair - 1)) / sqrt((double)n_pair);
        double tstat = (p > 0 && dse > 1e-12) ? (dmean / dse) : 0.0;

        out.pols[p].policy_id = p;
        out.pols[p].policy_code = POLICIES[p].code;
        out.pols[p].n_evals = n_pair;
        out.pols[p].mean_align_ratio = mean;
        out.pols[p].ci95_half_width = 1.96 * se;
        out.pols[p].crn_diff_vs_ctrl = dmean;
        out.pols[p].crn_diff_se = dse;
        out.pols[p].crn_diff_ci95 = 1.96 * dse;
        out.pols[p].crn_t_stat = tstat;
        out.pols[p].significant_ge_3se = (p > 0 && fabs(tstat) >= 3.0) ? 1 : 0;
    }

    free(vals);
    free(diffs);
    free(jobs);
    free(res);
    return out;
}
