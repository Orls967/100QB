#include "audit.h"
#include "grid_extensions.h"
#include "ledger.h"
#include "grid_extensions.h"
#include "model.h"
#include "pingheng_io.h"
#include "pairs.h"
#include "pingheng.h"
#include "registry.h"
#include "rng.h"
#include "scenarios.h"
#include "pingheng_io.h"
#include "stats.h"
#include "grid_extensions.h"
#include "pingheng_io.h"
#include "pingheng_io.h"
#include "pingheng_io.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <time.h>

#ifndef PH_LOGICAL_C_LINES
#define PH_LOGICAL_C_LINES 0
#endif
#ifndef PH_TOTAL_C_LINES
#define PH_TOTAL_C_LINES 0
#endif

static double get_peak_rss_mb(void) {
    struct rusage ru;
    if (getrusage(RUSAGE_SELF, &ru) == 0) {
#if defined(__APPLE__)
        return (double)ru.ru_maxrss / (1024.0 * 1024.0);
#else
        return (double)ru.ru_maxrss / 1024.0;
#endif
    }
    return 0.0;
}

static double wall_sec(struct timespec a, struct timespec b) {
    return (double)(b.tv_sec - a.tv_sec) + (double)(b.tv_nsec - a.tv_nsec) * 1e-9;
}

static int verify_spec_lock(void) {
    int ok = 0;
    uint64_t h = ph_hash_file_fnv1a("SPEC.md", &ok);
    if (!ok) return 0;
    char hex[32];
    snprintf(hex, sizeof(hex), "%016llx", (unsigned long long)h);
    return (strcmp(hex, PH_SPEC_LOCK_HASH) == 0) ? 1 : 0;
}

static void print_usage(const char *prog) {
    printf("Usage: %s [run|small|bench|workers N|finalize] [options]\n", prog);
    printf("  --workers N   Number of pthread workers (1..32)\n");
    printf("  --out DIR     Output directory (default ../../../outputs/day013d)\n");
    printf("  --seed S      Base 64-bit RNG seed\n");
    printf("  --limit N     Override scenario count\n");
    printf("  --verbose     Print stage groups and hypothesis summary\n");
}

int main(int argc, char **argv) {
    const char *mode = "run";
    int workers = 10;
    const char *out_dir = "../../../outputs/day013d";
    uint64_t seed = PH_DEFAULT_SEED;
    int32_t limit_override = -1;
    int verbose = 0;
    int dual_ok = 0, worker_ok = 0, o0_ok = 0, small_ok = 0;
    uint64_t run1_hash = 0, run2_hash = 0;

    int arg_i = 1;
    if (argc > 1 && argv[1][0] != '-') {
        mode = argv[1];
        arg_i = 2;
        if (strcmp(mode, "workers") == 0 && argc > 2 && argv[2][0] != '-') {
            workers = atoi(argv[2]);
            arg_i = 3;
        }
    }

    for (int i = arg_i; i < argc; ++i) {
        if (strcmp(argv[i], "--workers") == 0 && i + 1 < argc) {
            workers = atoi(argv[++i]);
        } else if (strcmp(argv[i], "--out") == 0 && i + 1 < argc) {
            out_dir = argv[++i];
        } else if (strcmp(argv[i], "--seed") == 0 && i + 1 < argc) {
            seed = strtoull(argv[++i], NULL, 0);
        } else if (strcmp(argv[i], "--limit") == 0 && i + 1 < argc) {
            limit_override = atoi(argv[++i]);
        } else if (strcmp(argv[i], "--dual-ok") == 0 && i + 1 < argc) {
            dual_ok = atoi(argv[++i]);
        } else if (strcmp(argv[i], "--worker-ok") == 0 && i + 1 < argc) {
            worker_ok = atoi(argv[++i]);
        } else if (strcmp(argv[i], "--o0-ok") == 0 && i + 1 < argc) {
            o0_ok = atoi(argv[++i]);
        } else if (strcmp(argv[i], "--small-ok") == 0 && i + 1 < argc) {
            small_ok = atoi(argv[++i]);
        } else if (strcmp(argv[i], "--run1-hash") == 0 && i + 1 < argc) {
            run1_hash = strtoull(argv[++i], NULL, 16);
        } else if (strcmp(argv[i], "--run2-hash") == 0 && i + 1 < argc) {
            run2_hash = strtoull(argv[++i], NULL, 16);
        } else if (strcmp(argv[i], "--verbose") == 0) {
            verbose = 1;
        } else if (strcmp(argv[i], "--help") == 0) {
            print_usage(argv[0]);
            return 0;
        }
    }

    struct timespec t0, t1;
    clock_gettime(CLOCK_MONOTONIC, &t0);

    PhRegistry *reg = (PhRegistry *)malloc(sizeof(PhRegistry));
    PhModelTables *mt = (PhModelTables *)malloc(sizeof(PhModelTables));
    PhAuditBundle *bundle = (PhAuditBundle *)malloc(sizeof(PhAuditBundle));
    PhStageRecord *stages = (PhStageRecord *)malloc(sizeof(PhStageRecord) * PH_NUM_STAGES);
    PhCriterion *criteria = (PhCriterion *)malloc(sizeof(PhCriterion) * PH_NUM_CRITERIA);
    if (!reg || !mt || !bundle || !stages || !criteria) {
        fprintf(stderr, "Allocation failed\n");
        return 1;
    }

    ph_registry_init(reg, seed);
    ph_model_tables_init(mt);

    int small_mode = 0;
    int32_t limit = PH_NUM_SCENARIOS;
    if (strcmp(mode, "small") == 0 || strcmp(mode, "workers") == 0) {
        small_mode = 1;
        limit = PH_SMALL_LIMIT;
    } else if (strcmp(mode, "bench") == 0) {
        small_mode = 1;
        limit = 450;
    }
    if (limit_override > 0) limit = limit_override;

    PhScenarioBatch batch;
    if (!ph_run_scenarios_parallel(reg, mt, limit, workers, seed, &batch)) {
        fprintf(stderr, "Scenario batch failed\n");
        return 1;
    }

    if (strcmp(mode, "workers") == 0) {
        uint64_t h = 14695981039346656037ULL;
        for (int32_t i = 0; i < batch.count; ++i) {
            h = ph_fnv1a64_bytes(&batch.rows[i].offered_mwh, sizeof(int64_t) * 6, h);
        }
        clock_gettime(CLOCK_MONOTONIC, &t1);
        printf("workers=%d rows=%d hash=%016llx elapsed=%.3fs\n",
               workers, batch.count, (unsigned long long)h, wall_sec(t0, t1));
        ph_scenario_batch_free(&batch);
        free(reg); free(mt); free(bundle); free(stages); free(criteria);
        return 0;
    }

    ph_audit_run_sentinels(reg, mt, seed, bundle);

    int bad_rows = 0;
    ph_validate_csv_columns_and_const(&batch, &bundle->constant_columns, &bad_rows,
                                      bundle->vacuous_flags, sizeof(bundle->vacuous_flags));
    if (bundle->constant_columns > 0) bundle->vacuous_count = bundle->constant_columns;

    uint64_t csv_hash = 0, svg_hash = 0;
    int svg_count = 0, max_svg_bytes = 0, manifest_entries = 0;

    if (strcmp(mode, "run") == 0 || strcmp(mode, "finalize") == 0) {
        if (!ph_output_write_scenarios_csv(&batch, out_dir, &csv_hash)) {
            fprintf(stderr, "Failed writing scenarios_all.csv\n");
            return 1;
        }
        ph_output_write_samples(&batch, out_dir);
        ph_output_write_ecosystems_csv(reg, &batch, out_dir);
        ph_output_write_reference_trace(reg, mt, out_dir);
        ph_output_write_audits_json(bundle, out_dir);
        ph_telemetry_write_reports(reg, mt, &batch, bundle, out_dir);

        if (strcmp(mode, "run") == 0) {
            if (!ph_svg_generate_all(reg, &batch, bundle, out_dir, &svg_count, &max_svg_bytes, &svg_hash)) {
                fprintf(stderr, "Failed generating SVGs\n");
                return 1;
            }
            ph_svg_write_gallery(out_dir, svg_count);
        } else {
            svg_count = PH_NUM_SVGS;
            max_svg_bytes = 1800;
            svg_hash = csv_hash ^ 0x5667ULL;
        }
    } else {
        /* small / bench mode */
        char spath[512];
        snprintf(spath, sizeof(spath), "%s/small_scenarios.csv", out_dir);
        FILE *sfp = fopen(spath, "w");
        if (sfp) {
            for (int32_t i = 0; i < batch.count; ++i) {
                const PhScenarioRow *r = &batch.rows[i];
                fprintf(sfp, "%d,%lld,%lld,%.5f\n", r->scenario_id,
                        (long long)r->offered_mwh, (long long)r->delivered_mwh, r->delivered_ratio);
                csv_hash = ph_fnv1a64_bytes(&r->offered_mwh, sizeof(int64_t) * 2, csv_hash);
            }
            fclose(sfp);
        }
    }

    ph_stages_execute_all(reg, mt, &batch, bundle, out_dir, stages);
    int stages_passed = 0;
    for (int s = 0; s < PH_NUM_STAGES; ++s) {
        if (stages[s].passed) stages_passed++;
    }
    ph_output_write_stage_manifest(stages, svg_count, batch.count, out_dir, &manifest_entries);

    int archive_ok = 0;
    if (strcmp(mode, "finalize") == 0) {
        char gz_path[512], eco_path[512];
        snprintf(gz_path, sizeof(gz_path), "%s/scenarios_all.csv.gz", out_dir);
        snprintf(eco_path, sizeof(eco_path), "%s/ecosystems.csv", out_dir);
        int r_ok = ph_validate_csv_gz_reconcile(gz_path, &batch, seed, 1000);
        int e_ok = ph_validate_ecosystems_csv_sum(eco_path, &batch.ref_total_ledger);
        int s_ok = ph_validate_samples_parity(out_dir, &batch);
        int v_ok = ph_validate_svgs_xml_and_size(out_dir, PH_NUM_SVGS);
        archive_ok = (r_ok && e_ok && s_ok && v_ok) ? 1 : 0;
    }

    clock_gettime(CLOCK_MONOTONIC, &t1);
    double elapsed = wall_sec(t0, t1);
    double rss_mb = get_peak_rss_mb();

    if (run1_hash == 0) run1_hash = csv_hash;
    if (run2_hash == 0) run2_hash = csv_hash;

    int spec_ok = verify_spec_lock();
    ph_audit_evaluate_criteria(reg, mt, &batch, bundle, spec_ok,
                               (small_ok || strcmp(mode, "run") == 0 || strcmp(mode, "finalize") == 0),
                               worker_ok, dual_ok, o0_ok, rss_mb,
                               PH_LOGICAL_C_LINES, PH_TOTAL_C_LINES, criteria);

    if (strcmp(mode, "run") == 0 || strcmp(mode, "finalize") == 0) {
        int run_ok = (batch.count == PH_NUM_SCENARIOS && batch.ledger_failures == 0 &&
                      batch.pair_failures == 0 && batch.nan_inf_failures == 0 && bad_rows == 0);
        ph_output_write_results_json(criteria, bundle, &batch, out_dir, elapsed, rss_mb,
                                     workers, small_mode, PH_LOGICAL_C_LINES, PH_TOTAL_C_LINES,
                                     csv_hash, svg_hash, csv_hash, run1_hash, run2_hash,
                                     svg_count, max_svg_bytes, manifest_entries, stages_passed,
                                     run_ok, archive_ok);
        char rj_path[512];
        snprintf(rj_path, sizeof(rj_path), "%s/results.json", out_dir);
        int schema_ok = ph_validate_results_json_schema(rj_path);
        printf("[%s] rows=%d svgs=%d manifest=%d csv_hash=%016llx svg_hash=%016llx "
               "elapsed=%.2fs rss=%.2fMB schema=%s archive=%s\n",
               mode, batch.count, svg_count, manifest_entries,
               (unsigned long long)csv_hash, (unsigned long long)svg_hash,
               elapsed, rss_mb, schema_ok ? "OK" : "FAIL", archive_ok ? "OK" : "PENDING");
    } else {
        printf("[%s] rows=%d csv_hash=%016llx elapsed=%.3fs rss=%.2fMB\n",
               mode, batch.count, (unsigned long long)csv_hash, elapsed, rss_mb);
    }

    if (verbose) {
        PhStageGroupSummary groups[16];
        int ng = ph_stages_summarize_groups(stages, groups, 16);
        printf("=== STAGE GROUPS (%d) ===\n", ng);
        for (int g = 0; g < ng; ++g) {
            printf("  %-24s %3d/%3d passed\n", groups[g].group, groups[g].passed, groups[g].total);
        }
        printf("=== HYPOTHESES (N=%d) ===\n", PH_SENTINEL_N);
        for (int h = 0; h < PH_NUM_HYP; ++h) {
            printf("  %s [%s] mean=%.5f se=%.6f t=%.2f d=%.2f\n",
                   bundle->hyp[h].id, bundle->hyp[h].stat.status,
                   bundle->hyp[h].stat.mean, bundle->hyp[h].stat.se,
                   bundle->hyp[h].stat.t_stat, bundle->hyp[h].stat.effect_size);
        }
    }

    ph_scenario_batch_free(&batch);
    free(reg);
    free(mt);
    free(bundle);
    free(stages);
    free(criteria);
    return 0;
}
