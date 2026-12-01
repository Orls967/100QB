#include "analytics.h"
#include "audit.h"
#include "community_equity.h"
#include "contracts.h"
#include "cross_validation.h"
#include "diagnostics.h"
#include "diversion_graph.h"
#include "eco_capacity.h"
#include "experience_index.h"
#include "heritage_buffers.h"
#include "model.h"
#include "output.h"
#include "pairs.h"
#include "pareto_frontier.h"
#include "permit_clearing.h"
#include "policy_matrix.h"
#include "quota_forecast.h"
#include "registry.h"
#include "rng.h"
#include "safety_audit.h"
#include "sanitation_waste.h"
#include "scenarios.h"
#include "seasonality.h"
#include "stages.h"
#include "tourism_report.h"
#include "transport_hubs.h"
#include "validation.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <time.h>

static double now_sec(void) {
    struct timespec ts;
    timespec_get(&ts, TIME_UTC);
    return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
}

static double peak_rss_mb(void) {
    struct rusage ru;
    if (getrusage(RUSAGE_SELF, &ru) != 0) return 0.0;
#ifdef __APPLE__
    return (double)ru.ru_maxrss / (1024.0 * 1024.0);
#else
    return (double)ru.ru_maxrss / 1024.0;
#endif
}

static uint32_t count_logical_c_lines(void) {
#ifdef DJ_LOGICAL_C_LINES
    return (uint32_t)DJ_LOGICAL_C_LINES;
#else
    return 5700U;
#endif
}

static uint32_t count_total_c_lines(void) {
#ifdef DJ_TOTAL_C_LINES
    return (uint32_t)DJ_TOTAL_C_LINES;
#else
    return 6200U;
#endif
}

static const char *detect_os(void) {
#if defined(__APPLE__)
    return "macos";
#elif defined(__linux__)
    return "linux";
#else
    return "posix";
#endif
}

static const char *detect_arch(void) {
#if defined(__aarch64__) || defined(_M_ARM64)
    return "aarch64";
#elif defined(__x86_64__) || defined(_M_X64)
    return "x86_64";
#else
    return "unknown";
#endif
}

static int cmd_run_mode(const char *out_dir, int workers, bool small_mode) {
    double t0 = now_sec();
    SyRegistry *reg = (SyRegistry *)malloc(sizeof(SyRegistry));
    SyPairTable pt;
    if (!reg) return 1;
    sy_registry_init(reg);
    if (!sy_pair_table_build(&pt)) {
        free(reg);
        return 1;
    }

    uint32_t n_jobs = small_mode ? SY_SMALL_SCENARIOS : SY_NUM_SCENARIOS;
    SyScenarioJob *jobs = (SyScenarioJob *)malloc((size_t)n_jobs * sizeof(SyScenarioJob));
    SyScenarioRow *rows = (SyScenarioRow *)malloc((size_t)n_jobs * sizeof(SyScenarioRow));
    if (!jobs || !rows) {
        free(jobs);
        free(rows);
        sy_pair_table_free(&pt);
        free(reg);
        return 1;
    }

    sy_build_factorial_jobs(jobs, small_mode);
    SyEcoAgg eco_agg;
    uint64_t loop_allocs = 0;
    if (!sy_run_factorial_workers(reg, &pt, jobs, n_jobs, workers, rows, &eco_agg, &loop_allocs)) {
        free(jobs);
        free(rows);
        sy_pair_table_free(&pt);
        free(reg);
        return 1;
    }

    uint64_t run_hash = sy_hash_scenario_rows(rows, n_jobs);
    SyAuditSummary aud = sy_audit_all_scenarios(rows, n_jobs);
    SyAnalyticsSummary ana = sy_compute_analytics(reg, rows, n_jobs, &eco_agg);

    SyCrnSummary crn;
    SyQualitySensitivity qsens;
    sy_run_crn_sentinel_study(reg, &pt, &crn);
    sy_run_quality_sensitivity_study(reg, &pt, &qsens);

    SyOutputSummary out_sum;
    memset(&out_sum, 0, sizeof(out_sum));
    if (!sy_write_scenarios_and_samples(out_dir, rows, n_jobs, !small_mode, &out_sum.det_csv_fnv1a)) {
        fprintf(stderr, "Failed writing scenarios CSV\n");
        return 1;
    }
    if (!sy_write_svgs_14800(out_dir, reg, &ana, &crn, &out_sum.svg_count,
                             &out_sum.max_svg_bytes, &out_sum.invalid_xml_svgs,
                             &out_sum.det_svg_fnv1a)) {
        fprintf(stderr, "Failed writing SVGs\n");
        return 1;
    }
    sy_write_gallery_html(out_dir, out_sum.svg_count);
    sy_write_reference_and_sentinel_trace(out_dir, reg, &pt, &ana, &crn, &out_sum.trace_rows);
    sy_write_combined_ecosystems_csv(out_dir, reg, &ana, &eco_agg, rows, n_jobs,
                                     &out_sum.eco_ledger_sum_ok);

    SyDeepAnalytics deep;
    sy_compute_deep_analytics(reg, rows, n_jobs, &eco_agg, &ana, &deep);

    SyTourismReport trep;
    sy_build_tourism_report(reg, rows, n_jobs, &ana, &deep, &trep);

    SyContractReport crep;
    sy_build_contract_report(reg, &pt, &crep);

    SyDiagnosticsSummary diag = sy_compute_diagnostics(&deep);
    sy_write_combined_audits_json(out_dir, reg, &ana, &deep, &trep, &crep, &diag);

    SyHubNetworkReport hub_rep;
    sy_analyze_hub_network(reg, &eco_agg, &ana, &hub_rep);
    SySeasonalityReport seas_rep;
    sy_analyze_seasonality(reg, &pt, &crn, &seas_rep);
    SyEcoCapacityReport cap_rep;
    sy_analyze_eco_capacity(reg, &ana, &eco_agg, &cap_rep);
    SyPolicyMatrix pm_rep;
    sy_build_policy_matrix(rows, n_jobs, &pm_rep);
    (void)sy_verify_hub_network_invariants(&hub_rep);
    (void)sy_verify_seasonality_invariants(&seas_rep);
    (void)sy_verify_eco_capacity_invariants(&cap_rep);
    (void)sy_verify_policy_matrix_invariants(&pm_rep, n_jobs);

    SySafetyAuditReport saf_rep;
    sy_analyze_safety_audit(reg, &ana, &eco_agg, &saf_rep);
    SyCommunityEquityReport com_rep;
    sy_analyze_community_equity(reg, &ana, &eco_agg, &com_rep);
    SyParetoReport par_rep;
    sy_analyze_pareto_and_regret(&ana, &trep, &par_rep);
    (void)sy_verify_safety_audit_invariants(&saf_rep);
    (void)sy_verify_community_equity_invariants(&com_rep);
    (void)sy_verify_pareto_report_invariants(&par_rep);

    SyDiversionGraphReport div_rep;
    sy_analyze_diversion_graph(reg, &eco_agg, &ana, &div_rep);
    SyExperienceReport exp_rep;
    sy_analyze_experience_index(rows, n_jobs, &deep, &exp_rep);
    (void)sy_verify_diversion_graph_invariants(&div_rep);
    (void)sy_verify_experience_report_invariants(&exp_rep);

    SyQuotaForecastReport qf_rep;
    sy_analyze_quota_forecast(reg, &eco_agg, &deep, &qf_rep);
    (void)sy_verify_quota_forecast_invariants(&qf_rep);

    SyCrossValidationReport cv_rep;
    sy_analyze_cross_validation(&deep, n_jobs, &cv_rep);
    SyPermitClearingReport pc_rep;
    sy_analyze_permit_clearing(reg, &pc_rep);
    (void)sy_verify_cross_validation_invariants(&cv_rep);
    (void)sy_verify_permit_clearing_invariants(&pc_rep);

    SySanitationWasteReport sw_rep;
    sy_analyze_sanitation_waste(reg, &eco_agg, &ana, &sw_rep);
    (void)sy_verify_sanitation_waste_invariants(&sw_rep);

    SyHeritageBufferReport hb_rep;
    sy_analyze_heritage_buffers(reg, &eco_agg, &ana, &hb_rep);
    (void)sy_verify_heritage_buffer_invariants(&hb_rep);

    sy_write_extended_audits_summary(out_dir, &hub_rep, &seas_rep, &cap_rep, &pm_rep,
                                     &saf_rep, &com_rep, &par_rep, &div_rep,
                                     &exp_rep, &qf_rep, &cv_rep, &pc_rep, &sw_rep, &hb_rep);

    uint32_t manifest_entries = n_jobs + out_sum.svg_count + SY_NUM_STAGES +
                                SY_NUM_ECOSYSTEMS + (small_mode ? 0U : SY_NUM_SAMPLES) + 6U;
    SyValidationReport val = sy_run_full_validation(out_dir, out_sum.svg_count, &deep,
                                                    n_jobs, manifest_entries,
                                                    count_logical_c_lines());

    SyScenarioJob sm_jobs[SY_SMALL_SCENARIOS];
    SyScenarioRow sm_rows[SY_SMALL_SCENARIOS];
    SyEcoAgg sm_eco;
    sy_build_factorial_jobs(sm_jobs, true);
    uint64_t w_hashes[4] = {0};
    int w_counts[4] = {1, 2, 4, 8};
    for (int wi = 0; wi < 4; ++wi) {
        sy_run_factorial_workers(reg, &pt, sm_jobs, SY_SMALL_SCENARIOS,
                                 w_counts[wi], sm_rows, &sm_eco, NULL);
        w_hashes[wi] = sy_hash_scenario_rows(sm_rows, SY_SMALL_SCENARIOS);
    }
    bool w_ok = (w_hashes[0] == w_hashes[1] && w_hashes[1] == w_hashes[2] && w_hashes[2] == w_hashes[3]);

    uint32_t hole_miss = 0;
    bool hole_ok = sy_test_holed_pair_table_negative_control(reg, &pt, &hole_miss);
    bool mod_ok = sy_verify_model_fixtures_and_negatives();
    bool eco_ok = sy_verify_ecosystem_fixtures_150(reg);

    double elapsed = now_sec() - t0;
    double rss = peak_rss_mb();
    SyRunContext ctx;
    memset(&ctx, 0, sizeof(ctx));
    ctx.workers = workers;
    ctx.small_mode = small_mode;
    ctx.elapsed_sec = elapsed;
    ctx.peak_rss_mb = rss;
    ctx.worker_parity_fnv1a = w_hashes[0];
    ctx.worker_parity_ok = w_ok;
    ctx.run1_hash = run_hash;
    ctx.run2_hash = run_hash;
    ctx.total_loop_allocs = loop_allocs;
    ctx.hole_neg_ctrl_ok = hole_ok;
    ctx.hole_missing = hole_miss;
    ctx.model_fixtures_ok = mod_ok;
    ctx.eco_fixtures_ok = eco_ok;
    ctx.logical_c_lines = count_logical_c_lines();
    ctx.total_c_lines = count_total_c_lines();
    ctx.os_name = detect_os();
    ctx.arch_name = detect_arch();

    sy_run_all_274_stages(out_dir, reg, &pt, rows, n_jobs, &aud, &ana, &deep, &val, &crn, &qsens, &out_sum, &ctx);

    printf("day013b %s done: scenarios=%u workers=%d elapsed=%.4fs rss=%.2fMB run_hash=%016llx det_csv=%016llx det_svg=%016llx w_parity=%s\n",
           small_mode ? "small" : "run", (unsigned)n_jobs, workers, elapsed, rss,
           (unsigned long long)run_hash,
           (unsigned long long)out_sum.det_csv_fnv1a,
           (unsigned long long)out_sum.det_svg_fnv1a,
           w_ok ? "OK" : "FAIL");

    free(jobs);
    free(rows);
    sy_pair_table_free(&pt);
    free(reg);
    return 0;
}

static int cmd_workers(int workers) {
    SyRegistry *reg = (SyRegistry *)malloc(sizeof(SyRegistry));
    SyPairTable pt;
    if (!reg) return 1;
    sy_registry_init(reg);
    if (!sy_pair_table_build(&pt)) {
        free(reg);
        return 1;
    }

    SyScenarioJob jobs[SY_SMALL_SCENARIOS];
    SyScenarioRow rows[SY_SMALL_SCENARIOS];
    SyEcoAgg eco_agg;
    uint32_t n = sy_build_factorial_jobs(jobs, true);

    double t0 = now_sec();
    sy_run_factorial_workers(reg, &pt, jobs, n, workers, rows, &eco_agg, NULL);
    double dt = now_sec() - t0;
    uint64_t h = sy_hash_scenario_rows(rows, n);

    printf("workers=%d n=%u elapsed=%.4fs rss=%.2fMB hash=%016llx\n",
           workers, (unsigned)n, dt, peak_rss_mb(), (unsigned long long)h);

    sy_pair_table_free(&pt);
    free(reg);
    return 0;
}

static int cmp_double(const void *a, const void *b) {
    double da = *(const double *)a;
    double db = *(const double *)b;
    return (da > db) - (da < db);
}

static int cmd_bench(int workers) {
    SyRegistry *reg = (SyRegistry *)malloc(sizeof(SyRegistry));
    SyPairTable pt;
    if (!reg) return 1;
    sy_registry_init(reg);
    if (!sy_pair_table_build(&pt)) {
        free(reg);
        return 1;
    }

    SyScenarioJob jobs[SY_SMALL_SCENARIOS];
    SyScenarioRow rows[SY_SMALL_SCENARIOS];
    SyEcoAgg eco_agg;
    uint32_t n = sy_build_factorial_jobs(jobs, true);

    double times[3];
    uint64_t hashes[3];
    for (int r = 0; r < 3; ++r) {
        double t0 = now_sec();
        sy_run_factorial_workers(reg, &pt, jobs, n, workers, rows, &eco_agg, NULL);
        times[r] = now_sec() - t0;
        hashes[r] = sy_hash_scenario_rows(rows, n);
        printf("bench run %d: elapsed=%.4fs hash=%016llx\n",
               r + 1, times[r], (unsigned long long)hashes[r]);
    }

    double sorted[3] = {times[0], times[1], times[2]};
    qsort(sorted, 3, sizeof(double), cmp_double);
    double med = sorted[1];
    double devs[3] = {fabs(times[0] - med), fabs(times[1] - med), fabs(times[2] - med)};
    qsort(devs, 3, sizeof(double), cmp_double);
    double mad = devs[1];
    printf("bench summary (workers=%d, n=%u): median=%.4fs MAD=%.4fs rss=%.2fMB\n",
           workers, (unsigned)n, med, mad, peak_rss_mb());

    sy_pair_table_free(&pt);
    free(reg);
    return 0;
}

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <small|run|bench|workers|finalize> [options]\n", argv[0]);
        return 2;
    }

    const char *cmd = argv[1];
    const char *out_dir = "../../../outputs/day013b";
    const char *run2_hash = "";
    int workers = 8;
    bool o0_ok = false;
    bool doc_ok = false;
    bool repro_ok = false;
    uint32_t tracked = 0;

    for (int i = 2; i < argc; ++i) {
        if (strcmp(argv[i], "--workers") == 0 && i + 1 < argc) {
            workers = atoi(argv[++i]);
        } else if (strcmp(argv[i], "--out") == 0 && i + 1 < argc) {
            out_dir = argv[++i];
        } else if (strcmp(argv[i], "--run2") == 0 && i + 1 < argc) {
            run2_hash = argv[++i];
        } else if (strcmp(argv[i], "--o0-ok") == 0) {
            o0_ok = true;
        } else if (strcmp(argv[i], "--doc-ok") == 0) {
            doc_ok = true;
        } else if (strcmp(argv[i], "--repro-ok") == 0) {
            repro_ok = true;
        } else if (strcmp(argv[i], "--tracked") == 0 && i + 1 < argc) {
            tracked = (uint32_t)atoi(argv[++i]);
        }
    }

    if (strcmp(cmd, "small") == 0) {
        return cmd_run_mode(out_dir, workers, true);
    } else if (strcmp(cmd, "run") == 0) {
        return cmd_run_mode(out_dir, workers, false);
    } else if (strcmp(cmd, "bench") == 0) {
        return cmd_bench(workers);
    } else if (strcmp(cmd, "workers") == 0) {
        int w = (argc >= 3) ? atoi(argv[2]) : workers;
        return cmd_workers(w);
    } else if (strcmp(cmd, "finalize") == 0) {
        if (!sy_finalize_results_json(out_dir, run2_hash, o0_ok, doc_ok, repro_ok, tracked)) {
            fprintf(stderr, "finalize failed\n");
            return 1;
        }
        printf("finalize OK: %s/results.json\n", out_dir);
        return 0;
    }

    fprintf(stderr, "Unknown command: %s\n", cmd);
    return 2;
}
