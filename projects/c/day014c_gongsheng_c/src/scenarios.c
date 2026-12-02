#include "scenarios.h"
#include "rng.h"
#include "stats.h"

#include <math.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    const GsRegistry *reg;
    const GsPairTable *pt;
    const GsScenarioJob *jobs;
    GsScenarioResult *results;
    uint32_t start;
    uint32_t end;
    uint32_t rep_id;
    uint64_t *bitmap;
} GsWorkerCtx;

static void *gs_worker_entry(void *arg) {
    GsWorkerCtx *ctx = (GsWorkerCtx *)arg;
    for (uint32_t i = ctx->start; i < ctx->end; ++i) {
        const GsScenarioJob *j = &ctx->jobs[i];
        ctx->results[i] = gs_evaluate_scenario_pairs(
            ctx->reg, ctx->pt, ctx->bitmap, j->scenario_id, ctx->rep_id,
            j->dis_id, j->hab_id, j->cost_id, j->cap_id, j->con_id, j->pol_id,
            NULL, NULL, NULL);
    }
    return NULL;
}

uint32_t gs_build_factorial_jobs(GsScenarioJob *jobs, uint32_t max_jobs) {
    uint32_t idx = 0;
    for (uint8_t d = 0; d < GS_NUM_DISRUPTIONS; ++d) {
        for (uint8_t h = 0; h < GS_NUM_HABS; ++h) {
            for (uint8_t c = 0; c < GS_NUM_COSTS; ++c) {
                for (uint8_t cap = 0; cap < GS_NUM_CAPACITIES; ++cap) {
                    for (uint8_t con = 0; con < GS_NUM_CONTRACTS; ++con) {
                        for (uint8_t p = 0; p < GS_NUM_POLICIES; ++p) {
                            if (idx >= max_jobs) return idx;
                            jobs[idx].scenario_id = idx;
                            jobs[idx].dis_id = d;
                            jobs[idx].hab_id = h;
                            jobs[idx].cost_id = c;
                            jobs[idx].cap_id = cap;
                            jobs[idx].con_id = con;
                            jobs[idx].pol_id = p;
                            idx++;
                        }
                    }
                }
            }
        }
    }
    return idx;
}

bool gs_run_factorial_workers(const GsRegistry *reg, const GsPairTable *pt,
                              const GsScenarioJob *jobs, uint32_t n_jobs,
                              int workers, uint32_t rep_id,
                              GsScenarioResult *results_out) {
    if (workers < 1) workers = 1;
    if (workers > 32) workers = 32;
    if ((uint32_t)workers > n_jobs && n_jobs > 0) workers = (int)n_jobs;

    GsWorkerCtx *ctxs = (GsWorkerCtx *)calloc((size_t)workers, sizeof(GsWorkerCtx));
    pthread_t *threads = (pthread_t *)calloc((size_t)workers, sizeof(pthread_t));
    if (!ctxs || !threads) { free(ctxs); free(threads); return false; }

    for (int w = 0; w < workers; ++w) {
        ctxs[w].bitmap = (uint64_t *)malloc((size_t)GS_BITMAP_WORDS * sizeof(uint64_t));
        if (!ctxs[w].bitmap) {
            for (int k = 0; k < w; ++k) free(ctxs[k].bitmap);
            free(ctxs); free(threads);
            return false;
        }
    }

    uint32_t base = n_jobs / (uint32_t)workers;
    uint32_t rem = n_jobs % (uint32_t)workers;
    uint32_t cur = 0;
    for (int w = 0; w < workers; ++w) {
        uint32_t chunk = base + ((uint32_t)w < rem ? 1U : 0U);
        ctxs[w].reg = reg; ctxs[w].pt = pt; ctxs[w].jobs = jobs;
        ctxs[w].results = results_out; ctxs[w].start = cur; ctxs[w].end = cur + chunk;
        ctxs[w].rep_id = rep_id;
        cur += chunk;
    }

    if (workers == 1) {
        gs_worker_entry(&ctxs[0]);
    } else {
        for (int w = 0; w < workers; ++w) pthread_create(&threads[w], NULL, gs_worker_entry, &ctxs[w]);
        for (int w = 0; w < workers; ++w) pthread_join(threads[w], NULL);
    }

    for (int w = 0; w < workers; ++w) free(ctxs[w].bitmap);
    free(ctxs); free(threads);
    return true;
}

uint64_t gs_hash_scenario_results(const GsScenarioResult *results, uint32_t n_jobs) {
    uint64_t h = gs_fnv1a_init();
    for (uint32_t i = 0; i < n_jobs; ++i) {
        const GsScenarioResult *r = &results[i];
        h = gs_fnv1a_u64(h, r->scenario_id);
        h = gs_fnv1a_i64(h, r->ledger.units_offered);
        h = gs_fnv1a_i64(h, r->ledger.units_occupied);
        h = gs_fnv1a_i64(h, r->ledger.units_sublet);
        h = gs_fnv1a_i64(h, r->ledger.units_rejected);
        h = gs_fnv1a_i64(h, r->ledger.units_lost);
        h = gs_fnv1a_i64(h, r->ledger.units_stored);
        h = gs_fnv1a_i64(h, r->hab_rejected);
    }
    return h;
}

typedef struct {
    const GsRegistry *reg;
    const GsPairTable *pt;
    int start_r, end_r;
    double (*pol_vals)[GS_CRN_REPS];
} GsCrnCtx;

static void *gs_crn_entry(void *arg) {
    GsCrnCtx *c = (GsCrnCtx *)arg;
    uint64_t *bm = (uint64_t *)malloc((size_t)GS_BITMAP_WORDS * sizeof(uint64_t));
    if (!bm) return NULL;
    for (int rep = c->start_r; rep < c->end_r; ++rep) {
        uint8_t dis = (uint8_t)(1 + (rep % 9));
        uint8_t hab = (uint8_t)(2 + (rep % 6));
        uint8_t cost = (uint8_t)(rep % GS_NUM_COSTS);
        uint8_t cap = (uint8_t)(1 + (rep % 3));
        uint8_t con = (uint8_t)(rep % GS_NUM_CONTRACTS);
        for (uint8_t p = 0; p < GS_NUM_POLICIES; ++p) {
            GsScenarioResult r = gs_evaluate_scenario_pairs(
                c->reg, c->pt, bm, (uint32_t)(1000 + rep), (uint32_t)(rep + 1),
                dis, hab, cost, cap, con, p, NULL, NULL, NULL);
            c->pol_vals[p][rep] = r.occupied_ratio;
        }
    }
    free(bm);
    return NULL;
}

void gs_run_crn_sentinel_study(const GsRegistry *reg, const GsPairTable *pt,
                               GsPolicyCrnRow *rows_out, int *sig_count_out) {
    double pol_vals[GS_NUM_POLICIES][GS_CRN_REPS];
    memset(pol_vals, 0, sizeof(pol_vals));
    enum { W = 8 };
    pthread_t th[W];
    GsCrnCtx ctx[W];
    int step = GS_CRN_REPS / W;
    for (int w = 0; w < W; ++w) {
        ctx[w].reg = reg; ctx[w].pt = pt;
        ctx[w].start_r = w * step;
        ctx[w].end_r = (w == W - 1) ? GS_CRN_REPS : (w + 1) * step;
        ctx[w].pol_vals = pol_vals;
        pthread_create(&th[w], NULL, gs_crn_entry, &ctx[w]);
    }
    for (int w = 0; w < W; ++w) pthread_join(th[w], NULL);

    int sig_cnt = 0;
    for (uint8_t p = 0; p < GS_NUM_POLICIES; ++p) {
        GsPairedStats ps_m = gs_stats_paired(pol_vals[p], GS_CRN_REPS);
        rows_out[p].policy_id = p;
        rows_out[p].mean_occupied = ps_m.mean;
        rows_out[p].ci95 = ps_m.ci95;
        if (p == 0) {
            rows_out[p].diff_vs_ctrl = 0.0; rows_out[p].se = 0.0;
            rows_out[p].t_stat = 0.0; rows_out[p].effect_size = 0.0;
            rows_out[p].ge_3se = false; rows_out[p].is_hampa = false;
        } else {
            double diffs[GS_CRN_REPS];
            for (int i = 0; i < GS_CRN_REPS; ++i) diffs[i] = pol_vals[p][i] - pol_vals[0][i];
            GsPairedStats ps = gs_stats_paired(diffs, GS_CRN_REPS);
            rows_out[p].diff_vs_ctrl = ps.mean;
            rows_out[p].se = ps.se;
            rows_out[p].t_stat = ps.t_stat;
            rows_out[p].effect_size = ps.cohen_d;
            rows_out[p].is_hampa = ps.is_hampa;
            rows_out[p].ge_3se = !ps.is_hampa && (fabs(ps.t_stat) >= 3.0);
            if (rows_out[p].ge_3se) sig_cnt++;
        }
    }
    if (sig_count_out) *sig_count_out = sig_cnt;
}

typedef struct {
    const GsRegistry *reg;
    const GsPairTable *pt;
    int start_r, end_r;
    double *d_a, *d_b, *d_c, *d_plac;
} GsHypCtx;

static void *gs_hyp_entry(void *arg) {
    GsHypCtx *c = (GsHypCtx *)arg;
    uint64_t *bm = (uint64_t *)malloc((size_t)GS_BITMAP_WORDS * sizeof(uint64_t));
    if (!bm) return NULL;
    for (int r = c->start_r; r < c->end_r; ++r) {
        uint8_t dis = (uint8_t)(1 + (r % 9));
        uint8_t hab = (uint8_t)(3 + (r % 5));
        uint8_t cost = (uint8_t)(1 + (r % 4));
        uint8_t cap = (uint8_t)(r % 3);
        uint8_t con = (uint8_t)(r % GS_NUM_CONTRACTS);

        GsScenarioResult p0 = gs_evaluate_scenario_pairs(c->reg, c->pt, bm, (uint32_t)(2000 + r), (uint32_t)(r + 1), dis, hab, cost, cap, con, 0, NULL, NULL, NULL);
        GsScenarioResult p3 = gs_evaluate_scenario_pairs(c->reg, c->pt, bm, (uint32_t)(2000 + r), (uint32_t)(r + 1), dis, hab, cost, cap, con, 3, NULL, NULL, NULL);
        GsScenarioResult p4 = gs_evaluate_scenario_pairs(c->reg, c->pt, bm, (uint32_t)(2000 + r), (uint32_t)(r + 1), dis, hab, cost, cap, con, 4, NULL, NULL, NULL);
        GsScenarioResult p5 = gs_evaluate_scenario_pairs(c->reg, c->pt, bm, (uint32_t)(2000 + r), (uint32_t)(r + 1), dis, hab, cost, cap, con, 5, NULL, NULL, NULL);

        c->d_a[r] = p4.stored_ratio - p0.stored_ratio;
        c->d_b[r] = p3.arrears_idx - p0.arrears_idx;
        c->d_c[r] = p5.occupied_ratio - p0.occupied_ratio;

        /* Pure zero-by-construction placebo: two independent draws under POL_0 */
        GsScenarioResult pa = gs_evaluate_scenario_pairs(c->reg, c->pt, bm, (uint32_t)(3000 + r), (uint32_t)(2 * r + 1), dis, hab, cost, 2, con, 0, NULL, NULL, NULL);
        GsScenarioResult pb = gs_evaluate_scenario_pairs(c->reg, c->pt, bm, (uint32_t)(3000 + r), (uint32_t)(2 * r + 2), dis, hab, cost, 2, con, 0, NULL, NULL, NULL);
        c->d_plac[r] = pb.occupied_ratio - pa.occupied_ratio;
    }
    free(bm);
    return NULL;
}

static GsHypothesisResult gs_pack_hyp(const char *id, const double *d, int n, int dir, double thr) {
    GsPairedStats ps = gs_stats_paired(d, n);
    GsHypothesisResult hr = {id, ps.mean, ps.se, ps.t_stat, ps.cohen_d, false, ps.is_hampa};
    if (dir < 0) hr.passed = !ps.is_hampa && (ps.mean < thr) && (fabs(ps.t_stat) >= 3.0);
    else if (dir > 0) hr.passed = !ps.is_hampa && (ps.mean > thr) && (fabs(ps.t_stat) >= 3.0);
    else hr.passed = !ps.is_hampa && (fabs(ps.t_stat) < 3.0);
    return hr;
}

void gs_run_locked_hypotheses(const GsRegistry *reg, const GsPairTable *pt,
                              GsHypothesisResult *c13a, GsHypothesisResult *c13b,
                              GsHypothesisResult *c13c, GsHypothesisResult *c13d_placebo) {
    double d_a[GS_CRN_REPS], d_b[GS_CRN_REPS], d_c[GS_CRN_REPS], d_plac[GS_CRN_REPS];
    enum { W = 8 };
    pthread_t th[W];
    GsHypCtx ctx[W];
    int step = GS_CRN_REPS / W;
    for (int w = 0; w < W; ++w) {
        ctx[w].reg = reg; ctx[w].pt = pt;
        ctx[w].start_r = w * step;
        ctx[w].end_r = (w == W - 1) ? GS_CRN_REPS : (w + 1) * step;
        ctx[w].d_a = d_a; ctx[w].d_b = d_b; ctx[w].d_c = d_c; ctx[w].d_plac = d_plac;
        pthread_create(&th[w], NULL, gs_hyp_entry, &ctx[w]);
    }
    for (int w = 0; w < W; ++w) pthread_join(th[w], NULL);

    *c13a = gs_pack_hyp("C13a_PermitFastTrack", d_a, GS_CRN_REPS, -1, -0.005);
    *c13b = gs_pack_hyp("C13b_RentCapArrears", d_b, GS_CRN_REPS, -1, -0.005);
    *c13c = gs_pack_hyp("C13c_VacantConversion", d_c, GS_CRN_REPS, 1, 0.005);
    *c13d_placebo = gs_pack_hyp("C13d_PlaceboNegCtrl", d_plac, GS_CRN_REPS, 0, 0.0);
}
