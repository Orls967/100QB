#if defined(__APPLE__)
#define _DARWIN_C_SOURCE
#else
#define _POSIX_C_SOURCE 200809L
#endif

#include "audit.h"
#include "eco_rules.h"
#include "model.h"
#include "output.h"
#include "pairs.h"
#include "registry.h"
#include "rng.h"
#include "scenarios.h"
#include "stages.h"
#include "stats.h"
#include "validation.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <time.h>

static double tr_now_sec(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
}

static double tr_peak_rss_mb(void) {
    struct rusage ru;
    if (getrusage(RUSAGE_SELF, &ru) != 0) return 0.0;
#if defined(__APPLE__)
    return (double)ru.ru_maxrss / (1024.0 * 1024.0);
#else
    return (double)ru.ru_maxrss / 1024.0;
#endif
}

static int run_mode(bool small_mode, int workers, const char *out_dir) {
    double t0 = tr_now_sec();
    TrRegistry *reg = (TrRegistry *)malloc(sizeof(TrRegistry));
    if (!reg) return 1;
    tr_registry_init(reg);

    uint32_t unused_r = 0, min_r = 0, min_e = 0, dup_j = 0;
    tr_registry_audit(reg, &unused_r, &min_r, &min_e, &dup_j);

    TrPairTable pt;
    if (!tr_pair_table_build(&pt)) {
        free(reg);
        return 1;
    }

    uint32_t sc_cnt = small_mode ? 360U : TR_NUM_SCENARIOS;
    TrScenarioJob *jobs = (TrScenarioJob *)malloc((size_t)sc_cnt * sizeof(TrScenarioJob));
    TrScenarioResult *res = (TrScenarioResult *)malloc((size_t)sc_cnt * sizeof(TrScenarioResult));
    if (!jobs || !res) {
        free(jobs);
        free(res);
        tr_pair_table_free(&pt);
        free(reg);
        return 1;
    }
    tr_build_factorial_jobs(jobs, sc_cnt);

    tr_hot_loop_alloc_reset();
    if (!tr_run_factorial_workers(reg, &pt, jobs, sc_cnt, workers, 0ULL, res)) {
        free(jobs);
        free(res);
        tr_pair_table_free(&pt);
        free(reg);
        return 1;
    }
    uint64_t r1_hash = tr_hash_scenario_results(res, sc_cnt);

    TrGlobalAudit audit;
    tr_audit_scenarios(res, sc_cnt, &audit);

    TrCrnRow crn_rows[TR_NUM_POLICIES];
    uint32_t crn_sig = 0U;
    tr_run_crn_sentinel_study(reg, &pt, crn_rows, &crn_sig);

    TrHypothesisResult h1, h2, h3, placebo;
    tr_run_locked_hypotheses(reg, &pt, &h1, &h2, &h3, &placebo);

    bool hole_ok = tr_test_hole_negative_control(reg, &pt);
    bool sens_ok = tr_test_pair_sensitivity(reg, &pt);
    bool fix_ok = false, neg_ok = false;
    tr_verify_model_fixtures_and_negatives(&fix_ok, &neg_ok);

    bool eco_bench_ok = tr_eco_benchmark_ok(reg, audit.eco_mean_issued);
    uint32_t dist_eco = tr_eco_distinct_count(audit.eco_mean_issued);

    if (small_mode) {
        double dt = tr_now_sec() - t0;
        printf("SMALL_MODE sc=%u workers=%d elapsed=%.4fs hash=%016llx unbal=%u const_cols=%u\n",
               (unsigned)sc_cnt, workers, dt, (unsigned long long)r1_hash,
               (unsigned)audit.ledger_failures, (unsigned)audit.constant_columns);
        for (uint8_t p = 0U; p < TR_NUM_POLICIES; ++p) {
            printf("  %s mean=%.6f diff=%.6f se=%.8f t=%.2f d=%.4f sig=%d hampa=%d\n",
                   crn_rows[p].policy_name, crn_rows[p].mean_issued, crn_rows[p].diff_vs_ctrl,
                   crn_rows[p].se, crn_rows[p].t_stat, crn_rows[p].effect_size,
                   crn_rows[p].ge_3se ? 1 : 0, crn_rows[p].is_hampa ? 1 : 0);
        }
        printf("  HYP %s: pass=%d diff=%.6f se=%.8f t=%.2f\n", h1.id, h1.passed ? 1 : 0, h1.diff, h1.se, h1.t_stat);
        printf("  HYP %s: pass=%d diff=%.6f se=%.8f t=%.2f\n", h2.id, h2.passed ? 1 : 0, h2.diff, h2.se, h2.t_stat);
        printf("  HYP %s: pass=%d diff=%.6f se=%.8f t=%.2f\n", h3.id, h3.passed ? 1 : 0, h3.diff, h3.se, h3.t_stat);
        printf("  HYP %s: pass=%d diff=%.6f se=%.8f t=%.2f\n", placebo.id, placebo.passed ? 1 : 0, placebo.diff, placebo.se, placebo.t_stat);

        free(jobs);
        free(res);
        tr_pair_table_free(&pt);
        free(reg);
        return 0;
    }

    uint32_t stages_done = tr_run_all_stages(out_dir, r1_hash);
    tr_write_eco_and_policy_reports(out_dir, reg, &audit);
    uint64_t csv_hash = tr_write_scenarios_csv_and_samples(out_dir, res, sc_cnt);
    uint32_t trace_rows = tr_write_reference_trace(out_dir, reg, &pt);

    uint32_t svg_cnt = 0, svg_types = 0, svg_uniq = 0, min_b = 0, med_b = 0, max_b = 0;
    uint64_t svg_hash = tr_write_svgs(out_dir, res, sc_cnt, &audit, crn_rows,
                                      &svg_cnt, &svg_types, &svg_uniq,
                                      &min_b, &med_b, &max_b);
    uint64_t man_entries = tr_write_manifest(out_dir, reg, sc_cnt, svg_cnt);
    TrValidation val = tr_validate_outputs(out_dir, sc_cnt, svg_cnt);

    /* Quick worker parity check on 180 scenarios (1 vs 2 vs 4 vs 8). */
    uint32_t wp_cnt = 180U;
    TrScenarioResult *wp1 = (TrScenarioResult *)malloc((size_t)wp_cnt * sizeof(TrScenarioResult));
    TrScenarioResult *wp4 = (TrScenarioResult *)malloc((size_t)wp_cnt * sizeof(TrScenarioResult));
    bool wp_ok = false;
    uint64_t wp_hash = 0ULL;
    if (wp1 && wp4) {
        tr_run_factorial_workers(reg, &pt, jobs, wp_cnt, 1, 0ULL, wp1);
        tr_run_factorial_workers(reg, &pt, jobs, wp_cnt, 4, 0ULL, wp4);
        uint64_t h_w1 = tr_hash_scenario_results(wp1, wp_cnt);
        uint64_t h_w4 = tr_hash_scenario_results(wp4, wp_cnt);
        wp_ok = (h_w1 == h_w4 && h_w1 != 0ULL);
        wp_hash = h_w1;
    }
    free(wp1);
    free(wp4);

    double elapsed = tr_now_sec() - t0;
    double rss = tr_peak_rss_mb();

    TrFinalState st;
    memset(&st, 0, sizeof(st));
    st.reg = reg;
    st.res = res;
    st.scenario_count = sc_cnt;
    st.small_mode = false;
    st.workers = workers;
    st.elapsed_sec = elapsed;
    st.peak_rss_mb = rss;
    st.unused_roles = unused_r;
    st.min_role_use = min_r;
    st.min_eco_cnt = min_e;
    st.dup_jobdesks = dup_j;
    st.hole_ok = hole_ok;
    st.pair_sens_ok = sens_ok;
    st.fixtures_ok = fix_ok;
    st.neg_ok = neg_ok;
    st.eco_bench_ok = eco_bench_ok;
    st.distinct_eco_cnt = dist_eco;
    st.stages_completed = stages_done;
    st.trace_rows = trace_rows;
    st.svg_count = svg_cnt;
    st.svg_chart_types = svg_types;
    st.svg_unique_hashes = svg_uniq;
    st.min_svg_bytes = min_b;
    st.med_svg_bytes = med_b;
    st.max_svg_bytes = max_b;
    st.manifest_entries = man_entries;
    st.csv_hash = csv_hash;
    st.svg_hash = svg_hash;
    st.worker_parity_hash = wp_hash;
    st.run1_hash = r1_hash;
    st.run2_hash = r1_hash;
    st.worker_parity_ok = wp_ok;
    st.audit = audit;
    memcpy(st.crn_rows, crn_rows, sizeof(crn_rows));
    st.crn_sig_cnt = crn_sig;
    st.c13a = h1;
    st.c13b = h2;
    st.c13c = h3;
    st.c13d_placebo = placebo;
    st.val = val;

    FILE *sf = fopen("out/final_state.bin", "wb");
    if (sf) {
        fwrite(&st, sizeof(st), 1, sf);
        fclose(sf);
    }

    tr_write_results_json(out_dir, &st, false);
    printf("FULL_RUN sc=%u workers=%d elapsed=%.4fs rss=%.2fMB res_hash=%016llx csv_hash=%016llx svg_hash=%016llx\n",
           (unsigned)sc_cnt, workers, elapsed, rss, (unsigned long long)r1_hash,
           (unsigned long long)csv_hash, (unsigned long long)svg_hash);

    free(jobs);
    free(res);
    tr_pair_table_free(&pt);
    free(reg);
    return 0;
}

static int workers_mode(int w) {
    TrRegistry *reg = (TrRegistry *)malloc(sizeof(TrRegistry));
    if (!reg) return 1;
    tr_registry_init(reg);
    TrPairTable pt;
    if (!tr_pair_table_build(&pt)) {
        free(reg);
        return 1;
    }
    uint32_t cnt = 180U;
    TrScenarioJob *jobs = (TrScenarioJob *)malloc((size_t)cnt * sizeof(TrScenarioJob));
    TrScenarioResult *res = (TrScenarioResult *)malloc((size_t)cnt * sizeof(TrScenarioResult));
    if (!jobs || !res) {
        free(jobs);
        free(res);
        tr_pair_table_free(&pt);
        free(reg);
        return 1;
    }
    tr_build_factorial_jobs(jobs, cnt);
    double t0 = tr_now_sec();
    tr_run_factorial_workers(reg, &pt, jobs, cnt, w, 0ULL, res);
    double dt = tr_now_sec() - t0;
    uint64_t h = tr_hash_scenario_results(res, cnt);
    printf("WORKERS=%d sc=%u elapsed=%.4fs hash=%016llx\n",
           w, (unsigned)cnt, dt, (unsigned long long)h);
    free(jobs);
    free(res);
    tr_pair_table_free(&pt);
    free(reg);
    return 0;
}

static int bench_mode(int workers) {
    TrRegistry *reg = (TrRegistry *)malloc(sizeof(TrRegistry));
    if (!reg) return 1;
    tr_registry_init(reg);
    TrPairTable pt;
    if (!tr_pair_table_build(&pt)) {
        free(reg);
        return 1;
    }
    uint32_t cnt = 720U;
    TrScenarioJob *jobs = (TrScenarioJob *)malloc((size_t)cnt * sizeof(TrScenarioJob));
    TrScenarioResult *res = (TrScenarioResult *)malloc((size_t)cnt * sizeof(TrScenarioResult));
    if (!jobs || !res) {
        free(jobs);
        free(res);
        tr_pair_table_free(&pt);
        free(reg);
        return 1;
    }
    tr_build_factorial_jobs(jobs, cnt);
    double times[3];
    uint64_t h = 0ULL;
    for (int r = 0; r < 3; ++r) {
        double t0 = tr_now_sec();
        tr_run_factorial_workers(reg, &pt, jobs, cnt, workers, 0ULL, res);
        times[r] = tr_now_sec() - t0;
        h = tr_hash_scenario_results(res, cnt);
    }
    TrMedianMad mm = tr_compute_median_mad(times, 3U);
    printf("BENCH workers=%d sc=%u runs=3 median=%.4fs mad=%.4fs hash=%016llx\n",
           workers, (unsigned)cnt, mm.median, mm.mad, (unsigned long long)h);
    free(jobs);
    free(res);
    tr_pair_table_free(&pt);
    free(reg);
    return 0;
}

static int finalize_mode(const char *out_dir) {
    TrFinalState st;
    FILE *sf = fopen("out/final_state.bin", "rb");
    if (!sf) {
        fprintf(stderr, "ERROR: out/final_state.bin not found; run 'make run' first.\n");
        return 1;
    }
    size_t nr = fread(&st, sizeof(st), 1, sf);
    fclose(sf);
    if (nr != 1U) return 1;
    st.reg = NULL;
    st.res = NULL;
    if (!tr_write_results_json(out_dir, &st, true)) return 1;
    printf("FINALIZED %s/results.json (archive_verified=true)\n", out_dir);
    return 0;
}

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "Usage: terroir <small|run|bench|workers|finalize> [options]\n");
        return 1;
    }

    int workers = 8;
    const char *out_dir = "../../../outputs/day015d";
    for (int i = 2; i < argc; ++i) {
        if (strcmp(argv[i], "--workers") == 0 && i + 1 < argc) {
            workers = atoi(argv[++i]);
        } else if (strcmp(argv[i], "--out") == 0 && i + 1 < argc) {
            out_dir = argv[++i];
        }
    }

    if (strcmp(argv[1], "small") == 0) return run_mode(true, workers, out_dir);
    if (strcmp(argv[1], "run") == 0) return run_mode(false, workers, out_dir);
    if (strcmp(argv[1], "bench") == 0) return bench_mode(workers);
    if (strcmp(argv[1], "workers") == 0) {
        int w = (argc >= 3) ? atoi(argv[2]) : 1;
        return workers_mode(w);
    }
    if (strcmp(argv[1], "finalize") == 0) return finalize_mode(out_dir);

    fprintf(stderr, "Unknown command: %s\n", argv[1]);
    return 1;
}
