#include "scenarios.h"
#include "rng.h"
#include "stats.h"

#include <math.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    const XtRegistry *reg;
    const XtPairTable *pt;
    const XtScenarioJob *jobs;
    XtScenarioResult *results;
    uint32_t start;
    uint32_t end;
    uint32_t rep_id;
    uint64_t *bitmap;
} XtWorkerCtx;

static void *xt_worker_entry(void *arg) {
    XtWorkerCtx *ctx = (XtWorkerCtx *)arg;
    for (uint32_t i = ctx->start; i < ctx->end; ++i) {
        const XtScenarioJob *j = &ctx->jobs[i];
        ctx->results[i] = xt_evaluate_scenario_pairs(
            ctx->reg, ctx->pt, ctx->bitmap, j->scenario_id, ctx->rep_id,
            j->dis_id, j->sig_id, j->cost_id, j->cap_id, j->con_id, j->pol_id,
            NULL, NULL, NULL);
    }
    return NULL;
}

uint32_t xt_build_factorial_jobs(XtScenarioJob *jobs, uint32_t max_jobs) {
    uint32_t idx = 0;
    for (uint8_t d = 0; d < XT_NUM_DISRUPTIONS; ++d) {
        for (uint8_t s = 0; s < XT_NUM_SIGNALS; ++s) {
            for (uint8_t c = 0; c < XT_NUM_COSTS; ++c) {
                for (uint8_t cap = 0; cap < XT_NUM_CAPACITIES; ++cap) {
                    for (uint8_t con = 0; con < XT_NUM_CONTRACTS; ++con) {
                        for (uint8_t p = 0; p < XT_NUM_POLICIES; ++p) {
                            if (idx >= max_jobs) return idx;
                            jobs[idx].scenario_id = idx;
                            jobs[idx].dis_id = d;
                            jobs[idx].sig_id = s;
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

bool xt_run_factorial_workers(const XtRegistry *reg, const XtPairTable *pt,
                              const XtScenarioJob *jobs, uint32_t n_jobs,
                              int workers, uint32_t rep_id,
                              XtScenarioResult *results_out) {
    if (workers < 1) workers = 1;
    if (workers > 32) workers = 32;
    if ((uint32_t)workers > n_jobs && n_jobs > 0) workers = (int)n_jobs;

    XtWorkerCtx *ctxs = (XtWorkerCtx *)calloc((size_t)workers, sizeof(XtWorkerCtx));
    pthread_t *threads = (pthread_t *)calloc((size_t)workers, sizeof(pthread_t));
    if (!ctxs || !threads) { free(ctxs); free(threads); return false; }

    for (int w = 0; w < workers; ++w) {
        ctxs[w].bitmap = (uint64_t *)malloc((size_t)XT_BITMAP_WORDS * sizeof(uint64_t));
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
        xt_worker_entry(&ctxs[0]);
    } else {
        for (int w = 0; w < workers; ++w) pthread_create(&threads[w], NULL, xt_worker_entry, &ctxs[w]);
        for (int w = 0; w < workers; ++w) pthread_join(threads[w], NULL);
    }

    for (int w = 0; w < workers; ++w) free(ctxs[w].bitmap);
    free(ctxs); free(threads);
    return true;
}

uint64_t xt_hash_scenario_results(const XtScenarioResult *results, uint32_t n_jobs) {
    uint64_t h = xt_fnv1a_init();
    for (uint32_t i = 0; i < n_jobs; ++i) {
        const XtScenarioResult *r = &results[i];
        h = xt_fnv1a_u64(h, r->scenario_id);
        h = xt_fnv1a_i64(h, r->ledger.units_offered);
        h = xt_fnv1a_i64(h, r->ledger.units_used);
        h = xt_fnv1a_i64(h, r->ledger.units_shared);
        h = xt_fnv1a_i64(h, r->ledger.units_rejected);
        h = xt_fnv1a_i64(h, r->ledger.units_lost);
        h = xt_fnv1a_i64(h, r->ledger.units_stored);
        h = xt_fnv1a_i64(h, r->interference_rejected);
        h = xt_fnv1a_i64(h, r->coord_cost_k);
    }
    return h;
}

typedef struct {
    const XtRegistry *reg;
    const XtPairTable *pt;
    int start_r, end_r;
    double (*pol_vals)[XT_CRN_REPS];
} XtCrnCtx;

static void *xt_crn_entry(void *arg) {
    XtCrnCtx *c = (XtCrnCtx *)arg;
    uint64_t *bm = (uint64_t *)malloc((size_t)XT_BITMAP_WORDS * sizeof(uint64_t));
    if (!bm) return NULL;
    for (int rep = c->start_r; rep < c->end_r; ++rep) {
        uint8_t dis = (uint8_t)(1 + (rep % 9));
        uint8_t sig = (uint8_t)(2 + (rep % 6));
        uint8_t cost = (uint8_t)(rep % XT_NUM_COSTS);
        uint8_t cap = (uint8_t)(1 + (rep % 3));
        uint8_t con = (uint8_t)(rep % XT_NUM_CONTRACTS);
        for (uint8_t p = 0; p < XT_NUM_POLICIES; ++p) {
            XtScenarioResult r = xt_evaluate_scenario_pairs(
                c->reg, c->pt, bm, (uint32_t)(1000 + rep), (uint32_t)(rep + 1),
                dis, sig, cost, cap, con, p, NULL, NULL, NULL);
            c->pol_vals[p][rep] = r.used_ratio;
        }
    }
    free(bm);
    return NULL;
}

void xt_run_crn_sentinel_study(const XtRegistry *reg, const XtPairTable *pt,
                               XtPolicyCrnRow *rows_out, int *sig_count_out) {
    double pol_vals[XT_NUM_POLICIES][XT_CRN_REPS];
    memset(pol_vals, 0, sizeof(pol_vals));
    enum { W = 8 };
    pthread_t th[W];
    XtCrnCtx ctx[W];
    int step = XT_CRN_REPS / W;
    for (int w = 0; w < W; ++w) {
        ctx[w].reg = reg; ctx[w].pt = pt;
        ctx[w].start_r = w * step;
        ctx[w].end_r = (w == W - 1) ? XT_CRN_REPS : (w + 1) * step;
        ctx[w].pol_vals = pol_vals;
        pthread_create(&th[w], NULL, xt_crn_entry, &ctx[w]);
    }
    for (int w = 0; w < W; ++w) pthread_join(th[w], NULL);

    int sig_cnt = 0;
    for (uint8_t p = 0; p < XT_NUM_POLICIES; ++p) {
        XtPairedStats ps_m = xt_stats_paired(pol_vals[p], XT_CRN_REPS);
        rows_out[p].policy_id = p;
        rows_out[p].mean_used = ps_m.mean;
        rows_out[p].ci95 = ps_m.ci95;
        if (p == 0) {
            rows_out[p].diff_vs_ctrl = 0.0; rows_out[p].se = 0.0;
            rows_out[p].t_stat = 0.0; rows_out[p].effect_size = 0.0;
            rows_out[p].ge_3se = false; rows_out[p].is_hampa = false;
        } else {
            double diffs[XT_CRN_REPS];
            for (int i = 0; i < XT_CRN_REPS; ++i) diffs[i] = pol_vals[p][i] - pol_vals[0][i];
            XtPairedStats ps = xt_stats_paired(diffs, XT_CRN_REPS);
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
    const XtRegistry *reg;
    const XtPairTable *pt;
    int start_r, end_r;
    double *d_a, *d_b_int, *d_b_use, *d_c_eff, *d_c_disp, *d_d_neg;
} XtHypCtx;

static void *xt_hyp_entry(void *arg) {
    XtHypCtx *c = (XtHypCtx *)arg;
    uint64_t *bm = (uint64_t *)malloc((size_t)XT_BITMAP_WORDS * sizeof(uint64_t));
    if (!bm) return NULL;
    for (int r = c->start_r; r < c->end_r; ++r) {
        uint8_t dis = (uint8_t)(1 + (r % 9));
        uint8_t sig = (uint8_t)(3 + (r % 5));
        uint8_t cost = (uint8_t)(r % XT_NUM_COSTS);
        uint8_t cap = (uint8_t)(r % 3);
        uint8_t con = (uint8_t)(r % XT_NUM_CONTRACTS);

        XtScenarioResult p0 = xt_evaluate_scenario_pairs(c->reg, c->pt, bm, (uint32_t)(2000 + r), (uint32_t)(r + 1), dis, sig, cost, cap, con, 0, NULL, NULL, NULL);
        XtScenarioResult p2 = xt_evaluate_scenario_pairs(c->reg, c->pt, bm, (uint32_t)(2000 + r), (uint32_t)(r + 1), dis, sig, cost, cap, con, 2, NULL, NULL, NULL);
        XtScenarioResult p4 = xt_evaluate_scenario_pairs(c->reg, c->pt, bm, (uint32_t)(2000 + r), (uint32_t)(r + 1), dis, sig, cost, cap, con, 4, NULL, NULL, NULL);
        XtScenarioResult p7 = xt_evaluate_scenario_pairs(c->reg, c->pt, bm, (uint32_t)(2000 + r), (uint32_t)(r + 1), dis, sig, cost, cap, con, 7, NULL, NULL, NULL);

        c->d_a[r] = p7.interference_reject_ratio - p0.interference_reject_ratio;
        c->d_b_int[r] = p4.interference_idx - p0.interference_idx;
        c->d_b_use[r] = p4.used_ratio - p0.used_ratio;
        c->d_c_eff[r] = (p2.used_ratio + p2.shared_ratio) - (p0.used_ratio + p0.shared_ratio);
        c->d_c_disp[r] = p2.dispute_idx - p0.dispute_idx;

        XtScenarioResult c0 = xt_evaluate_scenario_pairs(c->reg, c->pt, bm, (uint32_t)(3000 + r), (uint32_t)(r + 1), 0, sig, cost, 2, con, 0, NULL, NULL, NULL);
        XtScenarioResult c5 = xt_evaluate_scenario_pairs(c->reg, c->pt, bm, (uint32_t)(3000 + r), (uint32_t)(r + 1), 0, sig, cost, 2, con, 5, NULL, NULL, NULL);
        c->d_d_neg[r] = c5.used_ratio - c0.used_ratio;
    }
    free(bm);
    return NULL;
}

static XtHypothesisResult xt_pack_hyp(const char *id, const double *d, int n, int dir, double thr) {
    XtPairedStats ps = xt_stats_paired(d, n);
    XtHypothesisResult hr = {id, ps.mean, ps.se, ps.t_stat, ps.cohen_d, false, ps.is_hampa};
    if (dir < 0) hr.passed = !ps.is_hampa && (ps.mean < thr) && (fabs(ps.t_stat) >= 3.0);
    else if (dir > 0) hr.passed = !ps.is_hampa && (ps.mean > thr) && (fabs(ps.t_stat) >= 3.0);
    else hr.passed = (fabs(ps.mean) < 0.002) || (fabs(ps.t_stat) < 3.0);
    return hr;
}

void xt_run_locked_hypotheses(const XtRegistry *reg, const XtPairTable *pt,
                              XtHypothesisResult *c13a, XtHypothesisResult *c13b_int,
                              XtHypothesisResult *c13b_use, XtHypothesisResult *c13c_eff,
                              XtHypothesisResult *c13c_disp, XtHypothesisResult *c13d_neg) {
    double d_a[XT_CRN_REPS], d_bi[XT_CRN_REPS], d_bu[XT_CRN_REPS];
    double d_ce[XT_CRN_REPS], d_cd[XT_CRN_REPS], d_dn[XT_CRN_REPS];
    enum { W = 8 };
    pthread_t th[W];
    XtHypCtx ctx[W];
    int step = XT_CRN_REPS / W;
    for (int w = 0; w < W; ++w) {
        ctx[w].reg = reg; ctx[w].pt = pt;
        ctx[w].start_r = w * step;
        ctx[w].end_r = (w == W - 1) ? XT_CRN_REPS : (w + 1) * step;
        ctx[w].d_a = d_a; ctx[w].d_b_int = d_bi; ctx[w].d_b_use = d_bu;
        ctx[w].d_c_eff = d_ce; ctx[w].d_c_disp = d_cd; ctx[w].d_d_neg = d_dn;
        pthread_create(&th[w], NULL, xt_hyp_entry, &ctx[w]);
    }
    for (int w = 0; w < W; ++w) pthread_join(th[w], NULL);

    *c13a = xt_pack_hyp("C13a_CentralFreqCoord", d_a, XT_CRN_REPS, -1, -0.005);
    *c13b_int = xt_pack_hyp("C13b_GuardBandInterf", d_bi, XT_CRN_REPS, -1, -0.005);
    *c13b_use = xt_pack_hyp("C13b_GuardBandUsed", d_bu, XT_CRN_REPS, -1, -0.002);
    *c13c_eff = xt_pack_hyp("C13c_DynamicShareUtil", d_ce, XT_CRN_REPS, 1, 0.005);
    *c13c_disp = xt_pack_hyp("C13c_DynamicShareDisp", d_cd, XT_CRN_REPS, 1, 0.002);
    *c13d_neg = xt_pack_hyp("C13d_NegCtrlEmergency", d_dn, XT_CRN_REPS, 0, 0.0);
}
