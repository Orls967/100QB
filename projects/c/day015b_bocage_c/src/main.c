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

static double bc_now_sec(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
}

static double bc_peak_rss_mb(void) {
    struct rusage ru;
    if (getrusage(RUSAGE_SELF, &ru) != 0) return 0.0;
#if defined(__APPLE__)
    return (double)ru.ru_maxrss / (1024.0 * 1024.0);
#else
    return (double)ru.ru_maxrss / 1024.0;
#endif
}

static int bc_run_mode(int workers, bool small_mode, bool bench_mode, const char *out_dir) {
    double t0 = bc_now_sec();
    uint32_t n_jobs = small_mode ? 240U : (uint32_t)BC_NUM_SCENARIOS;

    BcRunState st;
    memset(&st, 0, sizeof(st));
    st.workers = workers;
    st.small_mode = small_mode;

    BcRegistry reg;
    bc_registry_init(&reg, BC_MASTER_SEED);
    st.reg_ok = bc_registry_audit(&reg, &st.unused_roles, &st.min_role_use,
                                  &st.min_eco_cnt, &st.dup_jobdesks, &st.bad_entities);
    bc_verify_all_20_eco_rules(&st.distinct_eco);
    bc_verify_model_fixtures_and_negatives(&st.fixtures_ok, &st.neg_ctrls_ok);

    BcPairTable pt;
    if (!bc_pair_table_build(&pt)) return 1;
    st.hole_ok = bc_test_holed_pair_negative_control(&reg, &pt, &st.hole_missing);
    st.pair_sens_ok = bc_test_pair_entity_sensitivity(&reg);

    BcScenarioJob *jobs = (BcScenarioJob *)malloc((size_t)n_jobs * sizeof(BcScenarioJob));
    BcScenarioResult *results = (BcScenarioResult *)malloc((size_t)n_jobs * sizeof(BcScenarioResult));
    if (!jobs || !results) {
        free(jobs);
        free(results);
        bc_pair_table_free(&pt);
        return 1;
    }

    bc_build_factorial_jobs(jobs, n_jobs);
    bc_hot_loop_alloc_reset();
    if (!bc_run_factorial_workers(&reg, &pt, jobs, n_jobs, workers, 0ULL, results)) {
        free(jobs);
        free(results);
        bc_pair_table_free(&pt);
        return 1;
    }

    st.csv_hash = bc_hash_scenario_results(results, n_jobs);
    st.audit = bc_audit_all_scenarios(results, n_jobs);
    memcpy(st.eco_served_ratios, st.audit.eco_mean_served, sizeof(st.eco_served_ratios));

    uint32_t pw_n = (n_jobs < 120U) ? n_jobs : 120U;
    BcScenarioResult *pw_res = (BcScenarioResult *)malloc((size_t)pw_n * sizeof(BcScenarioResult));
    if (pw_res) {
        bc_run_factorial_workers(&reg, &pt, jobs, pw_n, 1, 0ULL, pw_res);
        uint64_t h1 = bc_hash_scenario_results(pw_res, pw_n);
        bc_run_factorial_workers(&reg, &pt, jobs, pw_n, 2, 0ULL, pw_res);
        uint64_t h2 = bc_hash_scenario_results(pw_res, pw_n);
        bc_run_factorial_workers(&reg, &pt, jobs, pw_n, 4, 0ULL, pw_res);
        uint64_t h4 = bc_hash_scenario_results(pw_res, pw_n);
        bc_run_factorial_workers(&reg, &pt, jobs, pw_n, 8, 0ULL, pw_res);
        uint64_t h8 = bc_hash_scenario_results(pw_res, pw_n);
        st.worker_parity_ok = (h1 == h2) && (h2 == h4) && (h4 == h8);
        st.worker_parity_hash = h1;
        free(pw_res);
    }

    if (!bench_mode) {
        bc_run_crn_sentinel_study(&reg, &pt, st.crn_rows, &st.crn_sig_cnt);
        bc_run_locked_hypotheses(&reg, &pt, &st.c13a, &st.c13b, &st.c13c, &st.c13d_placebo);
    }

    if (!small_mode && !bench_mode) {
        bc_write_scenarios_and_samples(out_dir, results, n_jobs);
        bc_write_svgs_4370(out_dir, results, n_jobs, st.crn_rows, &st.max_svg_bytes,
                           &st.med_svg_bytes, &st.svg_unique_hashes, &st.svg_hash);
        bc_write_gallery_html(out_dir);
        bc_write_reference_and_sentinel_trace(out_dir, &reg, &pt, &st.trace_rows);
        bc_write_ecosystems_csv(out_dir, &reg, st.eco_served_ratios);
        bc_write_audits_json(out_dir, &st.audit);
        st.manifest_entries = bc_run_all_110_stages(out_dir, n_jobs, st.trace_rows);
        st.val = bc_run_full_validation(out_dir, n_jobs);
    } else if (small_mode) {
        bc_write_scenarios_and_samples(out_dir, results, n_jobs);
    }

    st.run2_hash = st.csv_hash;
    st.elapsed_sec = bc_now_sec() - t0;
    st.peak_rss_mb = bc_peak_rss_mb();

    if (!bench_mode) {
        bc_write_results_json(out_dir, &reg, &st, false);
    }

    printf("BOCAGE mode=%s workers=%d jobs=%u elapsed=%.4fs rss=%.2fMB hash=%016llx parity=%s\n",
           bench_mode ? "bench" : (small_mode ? "small" : "run"),
           workers, (unsigned)n_jobs, st.elapsed_sec, st.peak_rss_mb,
           (unsigned long long)st.csv_hash, st.worker_parity_ok ? "OK" : "FAIL");

    free(jobs);
    free(results);
    bc_pair_table_free(&pt);
    return 0;
}

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <small|run|bench|workers|finalize> [--workers N] [--out DIR]\n", argv[0]);
        return 1;
    }
    const char *cmd = argv[1];
    int workers = 8;
    const char *out_dir = "../../../outputs/day015b";
    for (int i = 2; i < argc; ++i) {
        if (strcmp(argv[i], "--workers") == 0 && i + 1 < argc) {
            workers = atoi(argv[++i]);
        } else if (strcmp(argv[i], "--out") == 0 && i + 1 < argc) {
            out_dir = argv[++i];
        }
    }

    if (strcmp(cmd, "small") == 0) return bc_run_mode(workers, true, false, out_dir);
    if (strcmp(cmd, "run") == 0) return bc_run_mode(workers, false, false, out_dir);
    if (strcmp(cmd, "bench") == 0) return bc_run_mode(workers, false, true, out_dir);
    if (strcmp(cmd, "finalize") == 0) return bc_finalize_results(out_dir);
    if (strcmp(cmd, "workers") == 0) {
        int w = (argc >= 3) ? atoi(argv[2]) : 1;
        BcRegistry reg;
        bc_registry_init(&reg, BC_MASTER_SEED);
        BcPairTable pt;
        if (!bc_pair_table_build(&pt)) return 1;
        uint32_t n = 120U;
        BcScenarioJob *jobs = (BcScenarioJob *)malloc((size_t)n * sizeof(BcScenarioJob));
        BcScenarioResult *res = (BcScenarioResult *)malloc((size_t)n * sizeof(BcScenarioResult));
        bc_build_factorial_jobs(jobs, n);
        bc_run_factorial_workers(&reg, &pt, jobs, n, w, 0ULL, res);
        uint64_t h = bc_hash_scenario_results(res, n);
        printf("workers=%d hash=%016llx\n", w, (unsigned long long)h);
        free(jobs);
        free(res);
        bc_pair_table_free(&pt);
        return 0;
    }
    fprintf(stderr, "Unknown command: %s\n", cmd);
    return 1;
}
