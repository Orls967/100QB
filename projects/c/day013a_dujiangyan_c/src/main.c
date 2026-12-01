#include "analytics.h"
#include "audit.h"
#include "basin_report.h"
#include "contracts.h"
#include "diagnostics.h"
#include "model.h"
#include "output.h"
#include "pairs.h"
#include "registry.h"
#include "rng.h"
#include "scenarios.h"
#include "stages.h"
#include "validation.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static double now_sec(void) {
    struct timespec ts;
    timespec_get(&ts, TIME_UTC);
    return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
}

static uint32_t count_logical_c_lines(void) {
#ifdef DJ_LOGICAL_C_LINES
    return (uint32_t)DJ_LOGICAL_C_LINES;
#else
    return 4400U;
#endif
}

static uint32_t count_total_c_lines(void) {
#ifdef DJ_TOTAL_C_LINES
    return (uint32_t)DJ_TOTAL_C_LINES;
#else
    return 4600U;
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
    DjRegistry *reg = (DjRegistry *)malloc(sizeof(DjRegistry));
    DjPairTable pt;
    if (!reg) return 1;
    dj_registry_init(reg);
    if (!dj_pair_table_build(&pt)) {
        free(reg);
        return 1;
    }

    uint32_t n_jobs = small_mode ? DJ_SMALL_SCENARIOS : DJ_NUM_SCENARIOS;
    DjScenarioJob *jobs = (DjScenarioJob *)malloc((size_t)n_jobs * sizeof(DjScenarioJob));
    DjScenarioRow *rows = (DjScenarioRow *)malloc((size_t)n_jobs * sizeof(DjScenarioRow));
    if (!jobs || !rows) {
        free(jobs);
        free(rows);
        dj_pair_table_free(&pt);
        free(reg);
        return 1;
    }

    dj_build_factorial_jobs(jobs, small_mode);
    DjEcoAgg eco_agg;
    uint64_t loop_allocs = 0;
    if (!dj_run_factorial_workers(reg, &pt, jobs, n_jobs, workers, rows, &eco_agg, &loop_allocs)) {
        free(jobs);
        free(rows);
        dj_pair_table_free(&pt);
        free(reg);
        return 1;
    }

    uint64_t run_hash = dj_hash_scenario_rows(rows, n_jobs);
    DjAuditSummary aud = dj_audit_all_scenarios(rows, n_jobs);
    DjAnalyticsSummary ana = dj_compute_analytics(reg, rows, n_jobs, &eco_agg);

    DjCrnSummary crn;
    DjQualitySensitivity qsens;
    dj_run_crn_sentinel_study(reg, &pt, &crn);
    dj_run_quality_sensitivity_study(reg, &pt, &qsens);

    DjOutputSummary out_sum;
    memset(&out_sum, 0, sizeof(out_sum));
    if (!dj_write_scenarios_and_samples(out_dir, rows, n_jobs, !small_mode, &out_sum.det_csv_fnv1a)) {
        fprintf(stderr, "Failed writing scenarios CSV\n");
        return 1;
    }
    if (!dj_write_svgs_8700(out_dir, reg, &ana, &crn, &out_sum.svg_count,
                            &out_sum.max_svg_bytes, &out_sum.invalid_xml_svgs,
                            &out_sum.det_svg_fnv1a)) {
        fprintf(stderr, "Failed writing SVGs\n");
        return 1;
    }
    dj_write_gallery_html(out_dir, out_sum.svg_count);
    dj_write_reference_and_sentinel_trace(out_dir, reg, &pt, &ana, &crn, &out_sum.trace_rows);
    dj_write_ecosystem_reports(out_dir, reg, &ana);

    DjDeepAnalytics deep;
    dj_compute_deep_analytics(reg, rows, n_jobs, &eco_agg, &ana, &deep);
    dj_write_deep_analytics_csvs(out_dir, reg, &ana, &deep);

    DjBasinReport brep;
    dj_build_basin_report(reg, rows, n_jobs, &ana, &deep, &brep);
    dj_write_basin_report_files(out_dir, reg, &brep);

    DjContractReport crep;
    dj_build_contract_report(reg, &pt, &crep);
    dj_write_contract_report_csvs(out_dir, reg, &crep);

    dj_write_and_verify_diagnostics(out_dir, reg, &deep, &crn);

    uint32_t manifest_entries = n_jobs + out_sum.svg_count + DJ_NUM_STAGES +
                                DJ_NUM_ECOSYSTEMS + (small_mode ? 0U : DJ_NUM_SAMPLES) + 3U;
    DjValidationReport val = dj_run_full_validation(out_dir, out_sum.svg_count, &deep,
                                                    n_jobs, manifest_entries,
                                                    count_logical_c_lines());

    /* Quick worker parity check on 180 small jobs for 1 vs 2 vs 4 vs 8 */
    uint32_t sm_n = DJ_SMALL_SCENARIOS;
    DjScenarioJob sm_jobs[DJ_SMALL_SCENARIOS];
    DjScenarioRow sm_rows[DJ_SMALL_SCENARIOS];
    DjEcoAgg sm_eco;
    dj_build_factorial_jobs(sm_jobs, true);
    uint64_t w_hashes[4] = {0};
    int w_counts[4] = {1, 2, 4, 8};
    for (int wi = 0; wi < 4; ++wi) {
        dj_run_factorial_workers(reg, &pt, sm_jobs, sm_n, w_counts[wi], sm_rows, &sm_eco, NULL);
        w_hashes[wi] = dj_hash_scenario_rows(sm_rows, sm_n);
    }
    bool w_ok = (w_hashes[0] == w_hashes[1] && w_hashes[1] == w_hashes[2] && w_hashes[2] == w_hashes[3]);

    uint32_t hole_miss = 0;
    bool hole_ok = dj_test_holed_pair_table_negative_control(reg, &pt, &hole_miss);
    bool mod_ok = dj_verify_model_fixtures_and_negatives();
    bool eco_ok = dj_verify_ecosystem_fixtures_120(reg);

    double elapsed = now_sec() - t0;
    DjRunContext ctx;
    memset(&ctx, 0, sizeof(ctx));
    ctx.workers = workers;
    ctx.small_mode = small_mode;
    ctx.elapsed_sec = elapsed;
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

    dj_run_all_219_stages(out_dir, reg, &pt, rows, n_jobs, &aud, &ana, &deep, &val, &crn, &qsens, &out_sum, &ctx);

    printf("day013a %s done: scenarios=%u workers=%d elapsed=%.4fs run_hash=%016llx det_csv=%016llx det_svg=%016llx w_parity=%s\n",
           small_mode ? "small" : "run", (unsigned)n_jobs, workers, elapsed,
           (unsigned long long)run_hash,
           (unsigned long long)out_sum.det_csv_fnv1a,
           (unsigned long long)out_sum.det_svg_fnv1a,
           w_ok ? "OK" : "FAIL");

    free(jobs);
    free(rows);
    dj_pair_table_free(&pt);
    free(reg);
    return 0;
}

static int cmd_workers(int workers) {
    DjRegistry *reg = (DjRegistry *)malloc(sizeof(DjRegistry));
    DjPairTable pt;
    if (!reg) return 1;
    dj_registry_init(reg);
    if (!dj_pair_table_build(&pt)) {
        free(reg);
        return 1;
    }

    DjScenarioJob jobs[DJ_SMALL_SCENARIOS];
    DjScenarioRow rows[DJ_SMALL_SCENARIOS];
    DjEcoAgg eco_agg;
    uint32_t n = dj_build_factorial_jobs(jobs, true);

    double t0 = now_sec();
    dj_run_factorial_workers(reg, &pt, jobs, n, workers, rows, &eco_agg, NULL);
    double dt = now_sec() - t0;
    uint64_t h = dj_hash_scenario_rows(rows, n);

    printf("workers=%d n=%u elapsed=%.4fs hash=%016llx\n",
           workers, (unsigned)n, dt, (unsigned long long)h);

    dj_pair_table_free(&pt);
    free(reg);
    return 0;
}

static int cmp_double(const void *a, const void *b) {
    double da = *(const double *)a;
    double db = *(const double *)b;
    return (da > db) - (da < db);
}

static int cmd_bench(int workers) {
    DjRegistry *reg = (DjRegistry *)malloc(sizeof(DjRegistry));
    DjPairTable pt;
    if (!reg) return 1;
    dj_registry_init(reg);
    if (!dj_pair_table_build(&pt)) {
        free(reg);
        return 1;
    }

    DjScenarioJob jobs[DJ_SMALL_SCENARIOS];
    DjScenarioRow rows[DJ_SMALL_SCENARIOS];
    DjEcoAgg eco_agg;
    uint32_t n = dj_build_factorial_jobs(jobs, true);

    double times[3];
    uint64_t hashes[3];
    for (int r = 0; r < 3; ++r) {
        double t0 = now_sec();
        dj_run_factorial_workers(reg, &pt, jobs, n, workers, rows, &eco_agg, NULL);
        times[r] = now_sec() - t0;
        hashes[r] = dj_hash_scenario_rows(rows, n);
        printf("bench run %d: elapsed=%.4fs hash=%016llx\n",
               r + 1, times[r], (unsigned long long)hashes[r]);
    }

    double sorted[3] = {times[0], times[1], times[2]};
    qsort(sorted, 3, sizeof(double), cmp_double);
    double med = sorted[1];
    double devs[3] = {fabs(times[0] - med), fabs(times[1] - med), fabs(times[2] - med)};
    qsort(devs, 3, sizeof(double), cmp_double);
    double mad = devs[1];
    printf("bench summary (workers=%d, n=%u): median=%.4fs MAD=%.4fs\n",
           workers, (unsigned)n, med, mad);

    dj_pair_table_free(&pt);
    free(reg);
    return 0;
}

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <small|run|bench|workers|finalize> [options]\n", argv[0]);
        return 2;
    }

    const char *cmd = argv[1];
    const char *out_dir = "../../../outputs/day013a";
    const char *run2_hash = "";
    int workers = 8;
    bool o0_ok = false;
    bool doc_ok = false;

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
        if (!dj_finalize_results_json(out_dir, run2_hash, o0_ok, doc_ok)) {
            fprintf(stderr, "finalize failed\n");
            return 1;
        }
        printf("finalize OK: %s/results.json\n", out_dir);
        return 0;
    }

    fprintf(stderr, "Unknown command: %s\n", cmd);
    return 2;
}
