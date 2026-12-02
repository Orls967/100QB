#include "scenarios.h"
#include "rng.h"

#include <math.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    const ShRegistry *reg;
    const ShPairTable *pt;
    const ShScenarioJob *jobs;
    ShScenarioResult *results;
    uint32_t start;
    uint32_t end;
    uint32_t rep_id;
    uint64_t *bitmap;
} ShWorkerCtx;

static void *sh_worker_entry(void *arg) {
    ShWorkerCtx *ctx = (ShWorkerCtx *)arg;
    for (uint32_t i = ctx->start; i < ctx->end; ++i) {
        const ShScenarioJob *j = &ctx->jobs[i];
        ctx->results[i] = sh_evaluate_scenario_pairs(
            ctx->reg, ctx->pt, ctx->bitmap,
            j->scenario_id, ctx->rep_id,
            j->dis_id, j->qual_id, j->cost_id,
            j->cap_id, j->con_id, j->pol_id,
            NULL, NULL, NULL);
    }
    return NULL;
}

uint32_t sh_build_factorial_jobs(ShScenarioJob *jobs, uint32_t max_jobs) {
    uint32_t idx = 0;
    for (uint8_t d = 0; d < SH_NUM_DISRUPTIONS; ++d) {
        for (uint8_t q = 0; q < SH_NUM_QUALITIES; ++q) {
            for (uint8_t c = 0; c < SH_NUM_COSTS; ++c) {
                for (uint8_t cap = 0; cap < SH_NUM_CAPACITIES; ++cap) {
                    for (uint8_t con = 0; con < SH_NUM_CONTRACTS; ++con) {
                        for (uint8_t p = 0; p < SH_NUM_POLICIES; ++p) {
                            if (idx >= max_jobs) return idx;
                            jobs[idx].scenario_id = idx;
                            jobs[idx].dis_id = d;
                            jobs[idx].qual_id = q;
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

bool sh_run_factorial_workers(const ShRegistry *reg, const ShPairTable *pt,
                              const ShScenarioJob *jobs, uint32_t n_jobs,
                              int workers, uint32_t rep_id,
                              ShScenarioResult *results_out) {
    if (workers < 1) workers = 1;
    if (workers > 32) workers = 32;
    if ((uint32_t)workers > n_jobs && n_jobs > 0) workers = (int)n_jobs;

    ShWorkerCtx *ctxs = (ShWorkerCtx *)calloc((size_t)workers, sizeof(ShWorkerCtx));
    pthread_t *threads = (pthread_t *)calloc((size_t)workers, sizeof(pthread_t));
    if (!ctxs || !threads) {
        free(ctxs);
        free(threads);
        return false;
    }

    for (int w = 0; w < workers; ++w) {
        ctxs[w].bitmap = (uint64_t *)malloc((size_t)SH_BITMAP_WORDS * sizeof(uint64_t));
        if (!ctxs[w].bitmap) {
            for (int k = 0; k < w; ++k) free(ctxs[k].bitmap);
            free(ctxs);
            free(threads);
            return false;
        }
    }

    uint32_t base = n_jobs / (uint32_t)workers;
    uint32_t rem = n_jobs % (uint32_t)workers;
    uint32_t cur = 0;
    for (int w = 0; w < workers; ++w) {
        uint32_t chunk = base + ((uint32_t)w < rem ? 1U : 0U);
        ctxs[w].reg = reg;
        ctxs[w].pt = pt;
        ctxs[w].jobs = jobs;
        ctxs[w].results = results_out;
        ctxs[w].start = cur;
        ctxs[w].end = cur + chunk;
        ctxs[w].rep_id = rep_id;
        cur += chunk;
    }

    if (workers == 1) {
        sh_worker_entry(&ctxs[0]);
    } else {
        for (int w = 0; w < workers; ++w) {
            pthread_create(&threads[w], NULL, sh_worker_entry, &ctxs[w]);
        }
        for (int w = 0; w < workers; ++w) {
            pthread_join(threads[w], NULL);
        }
    }

    for (int w = 0; w < workers; ++w) {
        free(ctxs[w].bitmap);
    }
    free(ctxs);
    free(threads);
    return true;
}

uint64_t sh_hash_scenario_results(const ShScenarioResult *results, uint32_t n_jobs) {
    uint64_t h = sh_fnv1a_init();
    for (uint32_t i = 0; i < n_jobs; ++i) {
        const ShScenarioResult *r = &results[i];
        h = sh_fnv1a_u64(h, r->scenario_id);
        h = sh_fnv1a_i64(h, r->ledger.units_offered);
        h = sh_fnv1a_i64(h, r->ledger.units_licensed);
        h = sh_fnv1a_i64(h, r->ledger.units_sublicensed);
        h = sh_fnv1a_i64(h, r->ledger.units_rejected);
        h = sh_fnv1a_i64(h, r->ledger.units_lost);
        h = sh_fnv1a_i64(h, r->ledger.units_queued);
        h = sh_fnv1a_i64(h, r->rights_conflict_rejected);
        h = sh_fnv1a_i64(h, r->tx_cost_k);
        h = sh_fnv1a_i64(h, r->royalty_earned_k);
    }
    return h;
}

static void sh_paired_stats(const double *diffs, int n, double *mean_out, double *se_out,
                            double *t_out, double *d_out, bool *hampa_out) {
    double sum = 0.0;
    for (int i = 0; i < n; ++i) sum += diffs[i];
    double mean = sum / (double)n;
    double ss = 0.0;
    for (int i = 0; i < n; ++i) {
        double dv = diffs[i] - mean;
        ss += dv * dv;
    }
    double sd = (n > 1) ? sqrt(ss / (double)(n - 1)) : 0.0;
    double se = (n > 0) ? (sd / sqrt((double)n)) : 0.0;
    double t = (se >= SH_SE_FLOOR) ? (mean / se) : 0.0;
    double d = (sd >= SH_SE_FLOOR) ? (mean / sd) : 0.0;
    bool hampa = (se < SH_SE_FLOOR) || (fabs(t) > 1000.0) || (fabs(d) > 50.0);
    if (mean_out) *mean_out = mean;
    if (se_out) *se_out = se;
    if (t_out) *t_out = t;
    if (d_out) *d_out = d;
    if (hampa_out) *hampa_out = hampa;
}

typedef struct {
    const ShRegistry *reg;
    const ShPairTable *pt;
    int start_rep;
    int end_rep;
    double (*pol_vals)[SH_CRN_REPS];
} ShCrnWorkerCtx;

static void *sh_crn_worker_entry(void *arg) {
    ShCrnWorkerCtx *c = (ShCrnWorkerCtx *)arg;
    uint64_t *bm = (uint64_t *)malloc((size_t)SH_BITMAP_WORDS * sizeof(uint64_t));
    if (!bm) return NULL;
    for (int rep = c->start_rep; rep < c->end_rep; ++rep) {
        uint8_t dis = (uint8_t)(1 + (rep % 9));
        uint8_t qual = (uint8_t)(2 + (rep % 8));
        uint8_t cost = (uint8_t)(rep % SH_NUM_COSTS);
        uint8_t cap = (uint8_t)(1 + (rep % 3));
        uint8_t con = (uint8_t)(rep % SH_NUM_CONTRACTS);
        for (uint8_t p = 0; p < SH_NUM_POLICIES; ++p) {
            ShScenarioResult r = sh_evaluate_scenario_pairs(
                c->reg, c->pt, bm, (uint32_t)(1000 + rep), (uint32_t)(rep + 1),
                dis, qual, cost, cap, con, p, NULL, NULL, NULL);
            c->pol_vals[p][rep] = r.licensed_ratio;
        }
    }
    free(bm);
    return NULL;
}

void sh_run_crn_sentinel_study(const ShRegistry *reg, const ShPairTable *pt,
                               ShPolicyCrnRow *rows_out, int *sig_count_out) {
    double ctrl_vals[SH_CRN_REPS];
    double pol_vals[SH_NUM_POLICIES][SH_CRN_REPS];
    memset(pol_vals, 0, sizeof(pol_vals));

    enum { CRN_W = 8 };
    pthread_t th[CRN_W];
    ShCrnWorkerCtx ctx[CRN_W];
    int step = SH_CRN_REPS / CRN_W;
    for (int w = 0; w < CRN_W; ++w) {
        ctx[w].reg = reg;
        ctx[w].pt = pt;
        ctx[w].start_rep = w * step;
        ctx[w].end_rep = (w == CRN_W - 1) ? SH_CRN_REPS : (w + 1) * step;
        ctx[w].pol_vals = pol_vals;
        pthread_create(&th[w], NULL, sh_crn_worker_entry, &ctx[w]);
    }
    for (int w = 0; w < CRN_W; ++w) pthread_join(th[w], NULL);
    for (int rep = 0; rep < SH_CRN_REPS; ++rep) ctrl_vals[rep] = pol_vals[0][rep];

    int sig_cnt = 0;
    for (uint8_t p = 0; p < SH_NUM_POLICIES; ++p) {
        double mean = 0.0, ss = 0.0;
        for (int i = 0; i < SH_CRN_REPS; ++i) mean += pol_vals[p][i];
        mean /= (double)SH_CRN_REPS;
        for (int i = 0; i < SH_CRN_REPS; ++i) {
            double dv = pol_vals[p][i] - mean;
            ss += dv * dv;
        }
        double se_m = sqrt(ss / (double)(SH_CRN_REPS - 1)) / sqrt((double)SH_CRN_REPS);
        rows_out[p].policy_id = p;
        rows_out[p].mean_licensed = mean;
        rows_out[p].ci95 = 1.96 * se_m;

        if (p == 0) {
            rows_out[p].diff_vs_ctrl = 0.0;
            rows_out[p].se = 0.0;
            rows_out[p].t_stat = 0.0;
            rows_out[p].effect_size = 0.0;
            rows_out[p].ge_3se = false;
            rows_out[p].is_hampa = false;
        } else {
            double diffs[SH_CRN_REPS];
            for (int i = 0; i < SH_CRN_REPS; ++i) diffs[i] = pol_vals[p][i] - ctrl_vals[i];
            sh_paired_stats(diffs, SH_CRN_REPS, &rows_out[p].diff_vs_ctrl,
                            &rows_out[p].se, &rows_out[p].t_stat,
                            &rows_out[p].effect_size, &rows_out[p].is_hampa);
            rows_out[p].ge_3se = !rows_out[p].is_hampa && (fabs(rows_out[p].t_stat) >= 3.0);
            if (rows_out[p].ge_3se) sig_cnt++;
        }
    }
    if (sig_count_out) *sig_count_out = sig_cnt;
}

typedef struct {
    const ShRegistry *reg;
    const ShPairTable *pt;
    int start_r;
    int end_r;
    double *diffs;
    double *hi_vals;
    double *lo_vals;
} ShQSensWorkerCtx;

static void *sh_qsens_worker_entry(void *arg) {
    ShQSensWorkerCtx *c = (ShQSensWorkerCtx *)arg;
    uint64_t *bm = (uint64_t *)malloc((size_t)SH_BITMAP_WORDS * sizeof(uint64_t));
    if (!bm) return NULL;
    for (int r = c->start_r; r < c->end_r; ++r) {
        uint8_t dis = (uint8_t)(r % SH_NUM_DISRUPTIONS);
        uint8_t cost = (uint8_t)(r % SH_NUM_COSTS);
        uint8_t cap = (uint8_t)(1 + (r % 3));
        uint8_t con = (uint8_t)(r % SH_NUM_CONTRACTS);
        ShScenarioResult r_hi = sh_evaluate_scenario_pairs(
            c->reg, c->pt, bm, (uint32_t)(2000 + r), (uint32_t)(r + 1),
            dis, 1, cost, cap, con, 0, NULL, NULL, NULL);
        ShScenarioResult r_lo = sh_evaluate_scenario_pairs(
            c->reg, c->pt, bm, (uint32_t)(2000 + r), (uint32_t)(r + 1),
            dis, 10, cost, cap, con, 0, NULL, NULL, NULL);
        c->hi_vals[r] = r_hi.licensed_ratio;
        c->lo_vals[r] = r_lo.licensed_ratio;
        c->diffs[r] = r_hi.licensed_ratio - r_lo.licensed_ratio;
    }
    free(bm);
    return NULL;
}

ShQualitySensReport sh_run_quality_sensitivity_study(const ShRegistry *reg, const ShPairTable *pt) {
    ShQualitySensReport rep;
    memset(&rep, 0, sizeof(rep));

    double diffs[SH_CRN_REPS], hi_vals[SH_CRN_REPS], lo_vals[SH_CRN_REPS];
    enum { QS_W = 8 };
    pthread_t th[QS_W];
    ShQSensWorkerCtx ctx[QS_W];
    int step = SH_CRN_REPS / QS_W;
    for (int w = 0; w < QS_W; ++w) {
        ctx[w].reg = reg;
        ctx[w].pt = pt;
        ctx[w].start_r = w * step;
        ctx[w].end_r = (w == QS_W - 1) ? SH_CRN_REPS : (w + 1) * step;
        ctx[w].diffs = diffs;
        ctx[w].hi_vals = hi_vals;
        ctx[w].lo_vals = lo_vals;
        pthread_create(&th[w], NULL, sh_qsens_worker_entry, &ctx[w]);
    }
    for (int w = 0; w < QS_W; ++w) pthread_join(th[w], NULL);

    double sum_lo = 0.0, sum_hi = 0.0;
    for (int r = 0; r < SH_CRN_REPS; ++r) {
        sum_hi += hi_vals[r];
        sum_lo += lo_vals[r];
    }
    rep.mean_high = sum_hi / (double)SH_CRN_REPS;
    rep.mean_low = sum_lo / (double)SH_CRN_REPS;
    sh_paired_stats(diffs, SH_CRN_REPS, &rep.mean_shift, &rep.se, &rep.t_stat,
                    &rep.effect_size, &rep.is_hampa);
    rep.ge_3se = !rep.is_hampa && (fabs(rep.t_stat) >= 3.0);
    return rep;
}

typedef struct {
    const ShRegistry *reg;
    const ShPairTable *pt;
    int start_r;
    int end_r;
    double *d_25a, *d_25b, *d_25c_l, *d_25c_d, *d_25d, *d_26;
} ShHypWorkerCtx;

static void *sh_hyp_worker_entry(void *arg) {
    ShHypWorkerCtx *c = (ShHypWorkerCtx *)arg;
    uint64_t *bm = (uint64_t *)malloc((size_t)SH_BITMAP_WORDS * sizeof(uint64_t));
    if (!bm) return NULL;
    for (int r = c->start_r; r < c->end_r; ++r) {
        uint8_t dis = (uint8_t)(1 + (r % 9));
        uint8_t qual = (uint8_t)(4 + (r % 6));
        uint8_t cost = (uint8_t)(r % SH_NUM_COSTS);
        uint8_t cap = (uint8_t)(r % 3);
        uint8_t con = (uint8_t)(1 + (r % 4));

        ShScenarioResult p0 = sh_evaluate_scenario_pairs(
            c->reg, c->pt, bm, (uint32_t)(3000 + r), (uint32_t)(r + 1),
            dis, qual, cost, cap, con, 0, NULL, NULL, NULL);
        ShScenarioResult p2 = sh_evaluate_scenario_pairs(
            c->reg, c->pt, bm, (uint32_t)(3000 + r), (uint32_t)(r + 1),
            dis, qual, cost, cap, con, 2, NULL, NULL, NULL);
        ShScenarioResult p3 = sh_evaluate_scenario_pairs(
            c->reg, c->pt, bm, (uint32_t)(3000 + r), (uint32_t)(r + 1),
            dis, qual, cost, cap, con, 3, NULL, NULL, NULL);
        ShScenarioResult p5 = sh_evaluate_scenario_pairs(
            c->reg, c->pt, bm, (uint32_t)(3000 + r), (uint32_t)(r + 1),
            dis, qual, cost, cap, con, 5, NULL, NULL, NULL);

        c->d_25a[r] = p2.queued_ratio - p0.queued_ratio;
        c->d_25b[r] = p3.rights_conflict_reject_ratio - p0.rights_conflict_reject_ratio;
        c->d_25c_l[r] = p5.licensed_ratio - p0.licensed_ratio;
        c->d_25c_d[r] = p5.dispute_idx - p0.dispute_idx;

        ShScenarioResult c0 = sh_evaluate_scenario_pairs(
            c->reg, c->pt, bm, (uint32_t)(4000 + r), (uint32_t)(r + 1),
            0, qual, cost, 2, con, 0, NULL, NULL, NULL);
        ShScenarioResult c7 = sh_evaluate_scenario_pairs(
            c->reg, c->pt, bm, (uint32_t)(4000 + r), (uint32_t)(r + 1),
            0, qual, cost, 2, con, 7, NULL, NULL, NULL);
        c->d_25d[r] = c7.dispute_idx - c0.dispute_idx;

        ShLicenseLedger eco_l[SH_NUM_ECOSYSTEMS];
        int64_t eco_cs[SH_NUM_ECOSYSTEMS];
        int64_t eco_cnt[SH_NUM_ECOSYSTEMS];
        sh_evaluate_scenario_pairs(
            c->reg, c->pt, bm, (uint32_t)(5000 + r), (uint32_t)(r + 1),
            dis, qual, cost, cap, con, 0, eco_l, eco_cs, eco_cnt);
        double dense_rej = (double)(eco_l[1].units_rejected + eco_l[27].units_rejected) /
                           (double)(eco_l[1].units_offered + eco_l[27].units_offered + 1);
        double simple_rej = (double)(eco_l[16].units_rejected + eco_l[36].units_rejected) /
                            (double)(eco_l[16].units_offered + eco_l[36].units_offered + 1);
        c->d_26[r] = dense_rej - simple_rej;
    }
    free(bm);
    return NULL;
}

void sh_run_locked_hypotheses(const ShRegistry *reg, const ShPairTable *pt,
                              ShHypothesisResult *c25a, ShHypothesisResult *c25b,
                              ShHypothesisResult *c25c_lic, ShHypothesisResult *c25c_disp,
                              ShHypothesisResult *c25d_neg, ShHypothesisResult *c26_grad) {
    double d_25a[SH_CRN_REPS], d_25b[SH_CRN_REPS];
    double d_25c_l[SH_CRN_REPS], d_25c_d[SH_CRN_REPS];
    double d_25d[SH_CRN_REPS], d_26[SH_CRN_REPS];

    enum { HYP_W = 8 };
    pthread_t th[HYP_W];
    ShHypWorkerCtx ctx[HYP_W];
    int step = SH_CRN_REPS / HYP_W;
    for (int w = 0; w < HYP_W; ++w) {
        ctx[w].reg = reg;
        ctx[w].pt = pt;
        ctx[w].start_r = w * step;
        ctx[w].end_r = (w == HYP_W - 1) ? SH_CRN_REPS : (w + 1) * step;
        ctx[w].d_25a = d_25a;
        ctx[w].d_25b = d_25b;
        ctx[w].d_25c_l = d_25c_l;
        ctx[w].d_25c_d = d_25c_d;
        ctx[w].d_25d = d_25d;
        ctx[w].d_26 = d_26;
        pthread_create(&th[w], NULL, sh_hyp_worker_entry, &ctx[w]);
    }
    for (int w = 0; w < HYP_W; ++w) pthread_join(th[w], NULL);

    c25a->id = "C25a_AutoClearance";
    sh_paired_stats(d_25a, SH_CRN_REPS, &c25a->diff, &c25a->se, &c25a->t_stat, &c25a->effect_size, &c25a->is_hampa);
    c25a->passed = !c25a->is_hampa && (c25a->diff < -0.005) && (fabs(c25a->t_stat) >= 3.0);

    c25b->id = "C25b_MandatoryRegistry";
    sh_paired_stats(d_25b, SH_CRN_REPS, &c25b->diff, &c25b->se, &c25b->t_stat, &c25b->effect_size, &c25b->is_hampa);
    c25b->passed = !c25b->is_hampa && (c25b->diff < -0.005) && (fabs(c25b->t_stat) >= 3.0);

    c25c_lic->id = "C25c_CrossTerLic";
    sh_paired_stats(d_25c_l, SH_CRN_REPS, &c25c_lic->diff, &c25c_lic->se, &c25c_lic->t_stat, &c25c_lic->effect_size, &c25c_lic->is_hampa);
    c25c_lic->passed = !c25c_lic->is_hampa && (c25c_lic->diff > 0.005) && (fabs(c25c_lic->t_stat) >= 3.0);

    c25c_disp->id = "C25c_CrossTerDisp";
    sh_paired_stats(d_25c_d, SH_CRN_REPS, &c25c_disp->diff, &c25c_disp->se, &c25c_disp->t_stat, &c25c_disp->effect_size, &c25c_disp->is_hampa);
    c25c_disp->passed = !c25c_disp->is_hampa && (c25c_disp->diff > 0.002) && (fabs(c25c_disp->t_stat) >= 3.0);

    c25d_neg->id = "C25d_NegCtrlMediation";
    sh_paired_stats(d_25d, SH_CRN_REPS, &c25d_neg->diff, &c25d_neg->se, &c25d_neg->t_stat, &c25d_neg->effect_size, &c25d_neg->is_hampa);
    c25d_neg->passed = !(c25d_neg->diff < -0.002 && fabs(c25d_neg->t_stat) >= 3.0);

    c26_grad->id = "C26_RightsDensityGradient";
    sh_paired_stats(d_26, SH_CRN_REPS, &c26_grad->diff, &c26_grad->se, &c26_grad->t_stat, &c26_grad->effect_size, &c26_grad->is_hampa);
    c26_grad->passed = !c26_grad->is_hampa && (c26_grad->diff > 0.0) && (fabs(c26_grad->t_stat) >= 3.0);
}
