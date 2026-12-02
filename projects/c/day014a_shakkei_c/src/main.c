#include "analytics.h"
#include "audit.h"
#include "clearance_queue.h"
#include "contracts.h"
#include "diagnostics.h"
#include "dispute_mediation.h"
#include "eco_benchmarks.h"
#include "eco_rules.h"
#include "model.h"
#include "output.h"
#include "pairs.h"
#include "piracy_audit.h"
#include "registry.h"
#include "rng.h"
#include "royalty_report.h"
#include "scenarios.h"
#include "stage_groups.h"
#include "stages.h"
#include "stats.h"
#include "territory_matrix.h"
#include "validation.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <time.h>

static double sh_now_sec(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
}

static double sh_peak_rss_mb(void) {
    struct rusage ru;
    if (getrusage(RUSAGE_SELF, &ru) != 0) return 0.0;
#if defined(__APPLE__)
    return (double)ru.ru_maxrss / (1024.0 * 1024.0);
#else
    return (double)ru.ru_maxrss / 1024.0;
#endif
}

static int sh_run_mode(int workers, bool small_mode, const char *out_dir) {
    double t0 = sh_now_sec();
    uint32_t n_jobs = small_mode ? 240U : (uint32_t)SH_NUM_SCENARIOS;

    ShRunState st;
    memset(&st, 0, sizeof(st));
    st.workers = workers;
    st.small_mode = small_mode;

    ShRegistry reg;
    sh_registry_init(&reg, SH_MASTER_SEED);
    st.reg_ok = sh_registry_audit(&reg, &st.unused_roles, &st.min_role_use,
                                  &st.min_eco_cnt, &st.dup_jobdesks, &st.bad_entities);
    sh_verify_all_40_eco_rules(&st.distinct_eco);
    sh_verify_model_fixtures_and_negatives(&st.fixtures_ok, &st.neg_ctrls_ok);

    ShPairTable pt;
    if (!sh_pair_table_build(&pt)) {
        fprintf(stderr, "Failed to build pair table\n");
        return 1;
    }

    st.hole_ok = sh_test_holed_pair_negative_control(&reg, &pt, &st.hole_missing);
    st.pair_sens_ok = sh_test_pair_entity_sensitivity(&reg);

    ShScenarioJob *jobs = (ShScenarioJob *)malloc((size_t)n_jobs * sizeof(ShScenarioJob));
    ShScenarioResult *results = (ShScenarioResult *)malloc((size_t)n_jobs * sizeof(ShScenarioResult));
    if (!jobs || !results) {
        free(jobs);
        free(results);
        sh_pair_table_free(&pt);
        return 1;
    }

    sh_build_factorial_jobs(jobs, n_jobs);
    sh_hot_loop_alloc_reset();
    if (!sh_run_factorial_workers(&reg, &pt, jobs, n_jobs, workers, 0, results)) {
        free(jobs);
        free(results);
        sh_pair_table_free(&pt);
        return 1;
    }

    st.csv_hash = sh_hash_scenario_results(results, n_jobs);
    st.audit = sh_audit_all_scenarios(results, n_jobs);
    st.diag = sh_run_diagnostics(&reg, &pt, results, n_jobs);

    /* Worker parity check on 120 scenarios across 1/2/4/8 threads */
    uint32_t pw_n = (n_jobs < 120U) ? n_jobs : 120U;
    ShScenarioResult *pw_res = (ShScenarioResult *)malloc((size_t)pw_n * sizeof(ShScenarioResult));
    if (pw_res) {
        sh_run_factorial_workers(&reg, &pt, jobs, pw_n, 1, 0, pw_res);
        uint64_t h1 = sh_hash_scenario_results(pw_res, pw_n);
        sh_run_factorial_workers(&reg, &pt, jobs, pw_n, 2, 0, pw_res);
        uint64_t h2 = sh_hash_scenario_results(pw_res, pw_n);
        sh_run_factorial_workers(&reg, &pt, jobs, pw_n, 4, 0, pw_res);
        uint64_t h4 = sh_hash_scenario_results(pw_res, pw_n);
        sh_run_factorial_workers(&reg, &pt, jobs, pw_n, 8, 0, pw_res);
        uint64_t h8 = sh_hash_scenario_results(pw_res, pw_n);
        st.worker_parity_ok = (h1 == h2) && (h2 == h4) && (h4 == h8);
        st.worker_parity_hash = h1;
        free(pw_res);
    }

    sh_run_crn_sentinel_study(&reg, &pt, st.crn_rows, &st.crn_sig_cnt);
    st.qsens = sh_run_quality_sensitivity_study(&reg, &pt);
    sh_run_locked_hypotheses(&reg, &pt, &st.c25a, &st.c25b, &st.c25c_lic,
                             &st.c25c_disp, &st.c25d_neg, &st.c26_grad);

    ShDeepAnalytics da = sh_compute_deep_analytics(results, n_jobs, &reg, &pt);
    st.analytics_ok = sh_verify_analytics_invariants(&da);

    ShRoyaltyReport rr = sh_build_royalty_report(results, n_jobs, &reg, &pt);
    ShContractReport cr = sh_build_contract_report(results, n_jobs, &reg, &pt);
    ShClearanceQueueReport cq = sh_build_clearance_queue_report(results, n_jobs, &reg, &pt);
    ShPiracyAuditReport pa = sh_build_piracy_audit_report(results, n_jobs);
    ShTerritoryMatrixReport tm = sh_build_territory_matrix(&reg, &pt);
    ShDisputeMediationReport dm = sh_build_dispute_mediation_report(results, n_jobs, &reg, &pt);
    ShEcoBenchmarkReport eb = sh_build_eco_benchmarks(&reg, &pt);

    if (!small_mode) {
        sh_write_scenarios_and_samples(out_dir, results, n_jobs);
        sh_write_svgs_8700(out_dir, results, n_jobs, st.crn_rows, &da, &st.max_svg_bytes, &st.svg_hash);
        sh_write_gallery_html(out_dir);
        sh_write_reference_and_sentinel_trace(out_dir, &reg, &pt, &st.trace_rows);
        sh_write_ecosystems_csv(out_dir, &reg, &pt, st.eco_lic_ratios);
        sh_write_audits_json(out_dir, &st.audit);
        sh_write_royalty_report_json(out_dir, &rr);
        sh_write_contract_report_json(out_dir, &cr);
        sh_write_clearance_queue_json(out_dir, &cq);
        sh_write_piracy_audit_json(out_dir, &pa);
        sh_write_territory_matrix_json(out_dir, &tm);
        sh_write_dispute_mediation_json(out_dir, &dm);
        sh_write_eco_benchmarks_json(out_dir, &eb);
        double p8_crn[SH_NUM_POLICIES];
        for (int p = 0; p < SH_NUM_POLICIES; ++p) p8_crn[p] = st.crn_rows[p].mean_licensed;
        ShStatsReport sr = sh_build_stats_report(st.eco_lic_ratios, p8_crn, SH_NUM_POLICIES);
        sh_write_stats_summary_json(out_dir, &sr);
        (void)sh_verify_stats_invariants(&sr);
        st.manifest_entries = sh_run_all_219_stages(out_dir, n_jobs, st.trace_rows);
        st.val = sh_run_full_validation(out_dir, n_jobs);
    } else {
        sh_write_scenarios_and_samples(out_dir, results, n_jobs);
    }

    (void)sh_verify_clearance_queue_invariants(&cq);
    (void)sh_verify_piracy_audit_invariants(&pa);
    (void)sh_verify_territory_matrix_invariants(&tm);
    (void)sh_verify_dispute_mediation_invariants(&dm);
    (void)sh_verify_eco_benchmarks_120(&eb);
    ShStageGroupReport sgr = sh_execute_all_stage_groups(&st, &rr, &cr);
    (void)sgr;

    st.elapsed_sec = sh_now_sec() - t0;
    st.peak_rss_mb = sh_peak_rss_mb();

    if (!small_mode) {
        sh_write_results_json(out_dir, &st);
    }

    printf("shakkei (%s) workers=%d rows=%u hash=%016llx elapsed=%.4fs peak_rss=%.2fMB\n",
           small_mode ? "small" : "full", workers, n_jobs,
           (unsigned long long)st.csv_hash, st.elapsed_sec, st.peak_rss_mb);

    free(jobs);
    free(results);
    sh_pair_table_free(&pt);
    return 0;
}

static int sh_run_workers_cmd(int workers) {
    ShRegistry reg;
    sh_registry_init(&reg, SH_MASTER_SEED);
    ShPairTable pt;
    if (!sh_pair_table_build(&pt)) return 1;

    uint32_t n_jobs = 120U;
    ShScenarioJob *jobs = (ShScenarioJob *)malloc((size_t)n_jobs * sizeof(ShScenarioJob));
    ShScenarioResult *results = (ShScenarioResult *)malloc((size_t)n_jobs * sizeof(ShScenarioResult));
    sh_build_factorial_jobs(jobs, n_jobs);
    double t0 = sh_now_sec();
    sh_run_factorial_workers(&reg, &pt, jobs, n_jobs, workers, 0, results);
    double dt = sh_now_sec() - t0;
    uint64_t h = sh_hash_scenario_results(results, n_jobs);
    printf("workers=%d rows=%u hash=%016llx elapsed=%.4fs\n", workers, n_jobs, (unsigned long long)h, dt);
    free(jobs);
    free(results);
    sh_pair_table_free(&pt);
    return 0;
}

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "Usage: shakkei <small|run|bench|workers|finalize> [--workers N] [--out DIR]\n");
        return 2;
    }

    const char *cmd = argv[1];
    int workers = 8;
    const char *out_dir = "../../../outputs/day014a";

    for (int i = 2; i < argc; ++i) {
        if (strcmp(argv[i], "--workers") == 0 && i + 1 < argc) {
            workers = atoi(argv[++i]);
        } else if (strcmp(argv[i], "--out") == 0 && i + 1 < argc) {
            out_dir = argv[++i];
        }
    }

    if (strcmp(cmd, "small") == 0 || strcmp(cmd, "bench") == 0) {
        return sh_run_mode(workers, true, out_dir);
    }
    if (strcmp(cmd, "run") == 0) {
        return sh_run_mode(workers, false, out_dir);
    }
    if (strcmp(cmd, "workers") == 0) {
        int w = (argc >= 3) ? atoi(argv[2]) : workers;
        return sh_run_workers_cmd(w);
    }
    if (strcmp(cmd, "finalize") == 0) {
        bool ok = sh_finalize_results_json(out_dir);
        printf("finalize results.json: %s\n", ok ? "OK" : "FAIL");
        return ok ? 0 : 1;
    }

    fprintf(stderr, "Unknown command: %s\n", cmd);
    return 2;
}
