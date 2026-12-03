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

static double hs_now_sec(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
}

static double hs_peak_rss_mb(void) {
    struct rusage ru;
    if (getrusage(RUSAGE_SELF, &ru) != 0) return 0.0;
#if defined(__APPLE__)
    return (double)ru.ru_maxrss / (1024.0 * 1024.0);
#else
    return (double)ru.ru_maxrss / 1024.0;
#endif
}

static int hs_run_mode(int workers, bool small_mode, bool bench_mode, const char *out_dir) {
    double t0 = hs_now_sec();
    uint32_t n_jobs = small_mode ? 240U : (uint32_t)HS_NUM_SCENARIOS;

    HsRunState st;
    memset(&st, 0, sizeof(st));
    st.workers = workers;
    st.small_mode = small_mode;

    HsRegistry reg;
    hs_registry_init(&reg, HS_MASTER_SEED);
    st.reg_ok = hs_registry_audit(&reg, &st.unused_roles, &st.min_role_use,
                                  &st.min_eco_cnt, &st.dup_jobdesks, &st.bad_entities);
    hs_verify_all_20_eco_rules(&st.distinct_eco);
    hs_verify_model_fixtures_and_negatives(&st.fixtures_ok, &st.neg_ctrls_ok);

    HsPairTable pt;
    if (!hs_pair_table_build(&pt)) return 1;
    st.hole_ok = hs_test_holed_pair_negative_control(&reg, &pt, &st.hole_missing);
    st.pair_sens_ok = hs_test_pair_entity_sensitivity(&reg);

    HsScenarioJob *jobs = (HsScenarioJob *)malloc((size_t)n_jobs * sizeof(HsScenarioJob));
    HsScenarioResult *results = (HsScenarioResult *)malloc((size_t)n_jobs * sizeof(HsScenarioResult));
    if (!jobs || !results) {
        free(jobs);
        free(results);
        hs_pair_table_free(&pt);
        return 1;
    }

    hs_build_factorial_jobs(jobs, n_jobs);
    hs_hot_loop_alloc_reset();
    if (!hs_run_factorial_workers(&reg, &pt, jobs, n_jobs, workers, 0ULL, results)) {
        free(jobs);
        free(results);
        hs_pair_table_free(&pt);
        return 1;
    }

    st.csv_hash = hs_hash_scenario_results(results, n_jobs);
    st.audit = hs_audit_all_scenarios(results, n_jobs);
    memcpy(st.eco_used_ratios, st.audit.eco_mean_used, sizeof(st.eco_used_ratios));

    uint32_t pw_n = (n_jobs < 120U) ? n_jobs : 120U;
    HsScenarioResult *pw_res = (HsScenarioResult *)malloc((size_t)pw_n * sizeof(HsScenarioResult));
    if (pw_res) {
        hs_run_factorial_workers(&reg, &pt, jobs, pw_n, 1, 0ULL, pw_res);
        uint64_t h1 = hs_hash_scenario_results(pw_res, pw_n);
        hs_run_factorial_workers(&reg, &pt, jobs, pw_n, 2, 0ULL, pw_res);
        uint64_t h2 = hs_hash_scenario_results(pw_res, pw_n);
        hs_run_factorial_workers(&reg, &pt, jobs, pw_n, 4, 0ULL, pw_res);
        uint64_t h4 = hs_hash_scenario_results(pw_res, pw_n);
        hs_run_factorial_workers(&reg, &pt, jobs, pw_n, 8, 0ULL, pw_res);
        uint64_t h8 = hs_hash_scenario_results(pw_res, pw_n);
        st.worker_parity_ok = (h1 == h2) && (h2 == h4) && (h4 == h8);
        st.worker_parity_hash = h1;
        free(pw_res);
    }

    if (!bench_mode) {
        hs_run_crn_sentinel_study(&reg, &pt, st.crn_rows, &st.crn_sig_cnt);
        hs_run_locked_hypotheses(&reg, &pt, &st.c13a, &st.c13b, &st.c13c, &st.c13d_placebo);
    }

    if (!small_mode && !bench_mode) {
        hs_write_scenarios_and_samples(out_dir, results, n_jobs);
        hs_write_svgs_4370(out_dir, results, n_jobs, st.crn_rows, &st.max_svg_bytes, &st.svg_hash);
        hs_write_gallery_html(out_dir);
        hs_write_reference_and_sentinel_trace(out_dir, &reg, &pt, &st.trace_rows);
        hs_write_ecosystems_csv(out_dir, &reg, st.eco_used_ratios);
        hs_write_audits_json(out_dir, &st.audit);
        st.manifest_entries = hs_run_all_110_stages(out_dir, n_jobs, st.trace_rows);
        st.val = hs_run_full_validation(out_dir, n_jobs);
    } else if (small_mode) {
        hs_write_scenarios_and_samples(out_dir, results, n_jobs);
    }

    st.run2_hash = st.csv_hash;
    st.elapsed_sec = hs_now_sec() - t0;
    st.peak_rss_mb = hs_peak_rss_mb();

    if (!bench_mode) {
        hs_write_results_json(out_dir, &reg, &st, false);
    }

    printf("HANSE mode=%s workers=%d jobs=%u elapsed=%.4fs rss=%.2fMB hash=%016llx parity=%s\n",
           bench_mode ? "bench" : (small_mode ? "small" : "run"),
           workers, (unsigned)n_jobs, st.elapsed_sec, st.peak_rss_mb,
           (unsigned long long)st.csv_hash, st.worker_parity_ok ? "OK" : "FAIL");

    free(jobs);
    free(results);
    hs_pair_table_free(&pt);
    return 0;
}

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <small|run|bench|workers|finalize> [--workers N] [--out DIR]\n", argv[0]);
        return 1;
    }
    const char *cmd = argv[1];
    int workers = 8;
    const char *out_dir = "../../../outputs/day015a";
    for (int i = 2; i < argc; ++i) {
        if (strcmp(argv[i], "--workers") == 0 && i + 1 < argc) {
            workers = atoi(argv[++i]);
        } else if (strcmp(argv[i], "--out") == 0 && i + 1 < argc) {
            out_dir = argv[++i];
        }
    }

    if (strcmp(cmd, "small") == 0) return hs_run_mode(workers, true, false, out_dir);
    if (strcmp(cmd, "run") == 0) return hs_run_mode(workers, false, false, out_dir);
    if (strcmp(cmd, "bench") == 0) return hs_run_mode(workers, false, true, out_dir);
    if (strcmp(cmd, "finalize") == 0) return hs_finalize_results(out_dir);
    if (strcmp(cmd, "workers") == 0) {
        int w = (argc >= 3) ? atoi(argv[2]) : 1;
        HsRegistry reg;
        hs_registry_init(&reg, HS_MASTER_SEED);
        HsPairTable pt;
        if (!hs_pair_table_build(&pt)) return 1;
        uint32_t n = 120U;
        HsScenarioJob *jobs = (HsScenarioJob *)malloc((size_t)n * sizeof(HsScenarioJob));
        HsScenarioResult *res = (HsScenarioResult *)malloc((size_t)n * sizeof(HsScenarioResult));
        hs_build_factorial_jobs(jobs, n);
        hs_run_factorial_workers(&reg, &pt, jobs, n, w, 0ULL, res);
        uint64_t h = hs_hash_scenario_results(res, n);
        printf("workers=%d hash=%016llx\n", w, (unsigned long long)h);
        free(jobs);
        free(res);
        hs_pair_table_free(&pt);
        return 0;
    }
    fprintf(stderr, "Unknown command: %s\n", cmd);
    return 1;
}
