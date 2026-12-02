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

static double gs_now_sec(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
}

static double gs_peak_rss_mb(void) {
    struct rusage ru;
    if (getrusage(RUSAGE_SELF, &ru) != 0) return 0.0;
#if defined(__APPLE__)
    return (double)ru.ru_maxrss / (1024.0 * 1024.0);
#else
    return (double)ru.ru_maxrss / 1024.0;
#endif
}

static int gs_run_mode(int workers, bool small_mode, const char *out_dir) {
    double t0 = gs_now_sec();
    uint32_t n_jobs = small_mode ? 240U : (uint32_t)GS_NUM_SCENARIOS;

    GsRunState st;
    memset(&st, 0, sizeof(st));
    st.workers = workers;
    st.small_mode = small_mode;

    GsRegistry reg;
    gs_registry_init(&reg, GS_MASTER_SEED);
    st.reg_ok = gs_registry_audit(&reg, &st.unused_roles, &st.min_role_use,
                                  &st.min_eco_cnt, &st.dup_jobdesks, &st.bad_entities);
    gs_verify_all_20_eco_rules(&st.distinct_eco);
    gs_verify_model_fixtures_and_negatives(&st.fixtures_ok, &st.neg_ctrls_ok);

    GsPairTable pt;
    if (!gs_pair_table_build(&pt)) return 1;
    st.hole_ok = gs_test_holed_pair_negative_control(&reg, &pt, &st.hole_missing);
    st.pair_sens_ok = gs_test_pair_entity_sensitivity(&reg);

    GsScenarioJob *jobs = (GsScenarioJob *)malloc((size_t)n_jobs * sizeof(GsScenarioJob));
    GsScenarioResult *results = (GsScenarioResult *)malloc((size_t)n_jobs * sizeof(GsScenarioResult));
    if (!jobs || !results) { free(jobs); free(results); gs_pair_table_free(&pt); return 1; }

    gs_build_factorial_jobs(jobs, n_jobs);
    gs_hot_loop_alloc_reset();
    if (!gs_run_factorial_workers(&reg, &pt, jobs, n_jobs, workers, 0, results)) {
        free(jobs); free(results); gs_pair_table_free(&pt); return 1;
    }

    st.csv_hash = gs_hash_scenario_results(results, n_jobs);
    st.audit = gs_audit_all_scenarios(results, n_jobs);

    uint32_t pw_n = (n_jobs < 120U) ? n_jobs : 120U;
    GsScenarioResult *pw_res = (GsScenarioResult *)malloc((size_t)pw_n * sizeof(GsScenarioResult));
    if (pw_res) {
        gs_run_factorial_workers(&reg, &pt, jobs, pw_n, 1, 0, pw_res);
        uint64_t h1 = gs_hash_scenario_results(pw_res, pw_n);
        gs_run_factorial_workers(&reg, &pt, jobs, pw_n, 2, 0, pw_res);
        uint64_t h2 = gs_hash_scenario_results(pw_res, pw_n);
        gs_run_factorial_workers(&reg, &pt, jobs, pw_n, 4, 0, pw_res);
        uint64_t h4 = gs_hash_scenario_results(pw_res, pw_n);
        gs_run_factorial_workers(&reg, &pt, jobs, pw_n, 8, 0, pw_res);
        uint64_t h8 = gs_hash_scenario_results(pw_res, pw_n);
        st.worker_parity_ok = (h1 == h2) && (h2 == h4) && (h4 == h8);
        st.worker_parity_hash = h1;
        free(pw_res);
    }

    gs_run_crn_sentinel_study(&reg, &pt, st.crn_rows, &st.crn_sig_cnt);
    gs_run_locked_hypotheses(&reg, &pt, &st.c13a, &st.c13b, &st.c13c, &st.c13d_placebo);

    if (!small_mode) {
        gs_write_scenarios_and_samples(out_dir, results, n_jobs);
        gs_write_svgs_4370(out_dir, results, n_jobs, st.crn_rows, &st.max_svg_bytes, &st.svg_hash);
        gs_write_gallery_html(out_dir);
        gs_write_reference_and_sentinel_trace(out_dir, &reg, &pt, &st.trace_rows);
        gs_write_ecosystems_csv(out_dir, &reg, &pt, st.eco_occ_ratios);
        gs_write_audits_json(out_dir, &st.audit);
        st.manifest_entries = gs_run_all_110_stages(out_dir, n_jobs, st.trace_rows);
        st.val = gs_run_full_validation(out_dir, n_jobs);
    } else {
        gs_write_scenarios_and_samples(out_dir, results, n_jobs);
    }

    st.elapsed_sec = gs_now_sec() - t0;
    st.peak_rss_mb = gs_peak_rss_mb();

    if (!small_mode) gs_write_results_json(out_dir, &st);

    printf("gongsheng (%s) workers=%d rows=%u hash=%016llx elapsed=%.4fs peak_rss=%.2fMB\n",
           small_mode ? "small" : "full", workers, n_jobs,
           (unsigned long long)st.csv_hash, st.elapsed_sec, st.peak_rss_mb);

    free(jobs); free(results); gs_pair_table_free(&pt);
    return 0;
}

static int gs_run_workers_cmd(int workers) {
    GsRegistry reg;
    gs_registry_init(&reg, GS_MASTER_SEED);
    GsPairTable pt;
    if (!gs_pair_table_build(&pt)) return 1;
    uint32_t n_jobs = 120U;
    GsScenarioJob *jobs = (GsScenarioJob *)malloc((size_t)n_jobs * sizeof(GsScenarioJob));
    GsScenarioResult *results = (GsScenarioResult *)malloc((size_t)n_jobs * sizeof(GsScenarioResult));
    gs_build_factorial_jobs(jobs, n_jobs);
    double t0 = gs_now_sec();
    gs_run_factorial_workers(&reg, &pt, jobs, n_jobs, workers, 0, results);
    double dt = gs_now_sec() - t0;
    uint64_t h = gs_hash_scenario_results(results, n_jobs);
    printf("workers=%d rows=%u hash=%016llx elapsed=%.4fs\n", workers, n_jobs, (unsigned long long)h, dt);
    free(jobs); free(results); gs_pair_table_free(&pt);
    return 0;
}

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "Usage: gongsheng <small|run|bench|workers|finalize> [--workers N] [--out DIR]\n");
        return 2;
    }
    const char *cmd = argv[1];
    int workers = 8;
    const char *out_dir = "../../../outputs/day014c";
    for (int i = 2; i < argc; ++i) {
        if (strcmp(argv[i], "--workers") == 0 && i + 1 < argc) workers = atoi(argv[++i]);
        else if (strcmp(argv[i], "--out") == 0 && i + 1 < argc) out_dir = argv[++i];
    }
    if (strcmp(cmd, "small") == 0 || strcmp(cmd, "bench") == 0) return gs_run_mode(workers, true, out_dir);
    if (strcmp(cmd, "run") == 0) return gs_run_mode(workers, false, out_dir);
    if (strcmp(cmd, "workers") == 0) return gs_run_workers_cmd((argc >= 3) ? atoi(argv[2]) : workers);
    if (strcmp(cmd, "finalize") == 0) {
        bool ok = gs_finalize_results_json(out_dir);
        printf("finalize results.json: %s\n", ok ? "OK" : "FAIL");
        return ok ? 0 : 1;
    }
    fprintf(stderr, "Unknown command: %s\n", cmd);
    return 2;
}
