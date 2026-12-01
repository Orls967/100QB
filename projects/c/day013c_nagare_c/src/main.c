#include "audit.h"
#include "model.h"
#include "nagare.h"
#include "output.h"
#include "pairs.h"
#include "registry.h"
#include "rng.h"
#include "scenarios.h"
#include "stage_groups.h"
#include "stages.h"
#include "validation.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <time.h>

#ifndef DJ_LOGICAL_C_LINES
#define DJ_LOGICAL_C_LINES 0
#endif
#ifndef DJ_TOTAL_C_LINES
#define DJ_TOTAL_C_LINES 0
#endif

static double get_peak_rss_mb(void) {
    struct rusage ru;
    if (getrusage(RUSAGE_SELF, &ru) == 0) {
        return (double)ru.ru_maxrss / (1024.0 * 1024.0);
    }
    return 0.0;
}

static double wall_seconds(struct timespec a, struct timespec b) {
    return (double)(b.tv_sec - a.tv_sec) + (double)(b.tv_nsec - a.tv_nsec) * 1e-9;
}

static int verify_spec_lock(void) {
    int ok = 0;
    uint64_t h = ng_hash_file_fnv1a("SPEC.md", &ok);
    if (!ok) return 0;
    char hex[32];
    snprintf(hex, sizeof(hex), "%016llx", (unsigned long long)h);
    return (strcmp(hex, NG_SPEC_LOCK_HASH) == 0) ? 1 : 0;
}

static void print_usage(const char *prog) {
    printf("Usage: %s [run|small|bench|workers N|finalize] [options]\n", prog);
    printf("  --workers N   Number of pthread workers (1..32)\n");
    printf("  --out DIR     Output directory (default ../../../outputs/day013c)\n");
    printf("  --seed S      Base 64-bit RNG seed\n");
    printf("  --limit N     Override scenario count\n");
    printf("  --verbose     Print stage groups and sentinel summary\n");
    printf("  --help        Show this help message\n");
}

static void print_verbose_summary(const NgStageRecord stages[NG_NUM_STAGES],
                                  const NgCriterion criteria[NG_NUM_CRITERIA],
                                  const NgAuditBundle *audits) {
    NgStageGroupSummary groups[16];
    int ng = ng_stage_groups_summarize(stages, groups, 16);
    printf("=== STAGE GROUPS (%d) ===\n", ng);
    for (int g = 0; g < ng; ++g) {
        printf("  %-22s %3d / %3d passed (mean_metric=%.4f)\n",
               groups[g].group_name, groups[g].passed_count, groups[g].total_count, groups[g].mean_metric);
    }
    printf("=== SENTINEL HYPOTHESES (N=48 stochastic) ===\n");
    for (int i = 0; i < 7; ++i) {
        const NgHypothesisAudit *h = &audits->hyp[i];
        printf("  %s [%s] diff=%.5f se=%.6f t=%.2f d=%.2f drift=%.4f%%\n",
               h->id, ng_stat_status_str(h->stat.status), h->stat.mean, h->stat.se,
               h->stat.t_stat, h->stat.effect_size, h->drift_n24_n48_pct);
    }
    int c_pass = 0, c_fail = 0, c_hampa = 0;
    for (int i = 0; i < NG_NUM_CRITERIA; ++i) {
        if (strcmp(criteria[i].status, "tercapai") == 0) c_pass++;
        else if (strcmp(criteria[i].status, "hampa") == 0) c_hampa++;
        else c_fail++;
    }
    printf("=== CRITERIA SUMMARY: tercapai=%d gagal=%d hampa=%d ===\n", c_pass, c_fail, c_hampa);
}

static int run_finalize_mode(const char *out_dir) {
    struct stat st;
    char p1[768], p2[768], p3[768], p4[768], p5[768], p6[768];
    snprintf(p1, sizeof(p1), "%s/results.json", out_dir);
    snprintf(p2, sizeof(p2), "%s/scenarios_all.csv.gz", out_dir);
    snprintf(p3, sizeof(p3), "%s/svgs_all.tar.gz", out_dir);
    snprintf(p4, sizeof(p4), "%s/audits.json", out_dir);
    snprintf(p5, sizeof(p5), "%s/ecosystems.csv", out_dir);
    snprintf(p6, sizeof(p6), "%s/nagare_gallery.html", out_dir);

    int ok = (stat(p1, &st) == 0 && stat(p2, &st) == 0 && stat(p3, &st) == 0 &&
              stat(p4, &st) == 0 && stat(p5, &st) == 0 && stat(p6, &st) == 0);
    int spec_ok = verify_spec_lock();
    printf("[FINALIZE] spec_lock=%s artifacts_ok=%d out_dir=%s\n",
           spec_ok ? "MATCH" : "MISMATCH", ok, out_dir);
    return (ok && spec_ok) ? 0 : 1;
}

int main(int argc, char **argv) {
    NgConfig cfg;
    memset(&cfg, 0, sizeof(cfg));
    cfg.mode = NG_MODE_FULL;
    cfg.workers = 10;
    cfg.base_seed = 0x13C20261202ULL;
    cfg.limit_scenarios = NG_NUM_SCENARIOS;
    snprintf(cfg.out_dir, sizeof(cfg.out_dir), "../../../outputs/day013c");
    int verbose = 0;

    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
            print_usage(argv[0]);
            return 0;
        }
    }

    if (argc > 1) {
        if (strcmp(argv[1], "small") == 0) {
            cfg.mode = NG_MODE_SMALL;
            cfg.limit_scenarios = 180;
        } else if (strcmp(argv[1], "bench") == 0) {
            cfg.mode = NG_MODE_BENCH;
            cfg.limit_scenarios = 360;
        } else if (strcmp(argv[1], "workers") == 0) {
            cfg.mode = NG_MODE_SMALL;
            cfg.limit_scenarios = 180;
            if (argc > 2) cfg.workers = atoi(argv[2]);
        } else if (strcmp(argv[1], "finalize") == 0) {
            cfg.mode = NG_MODE_FINALIZE;
        }
    }

    for (int i = 2; i < argc; ++i) {
        if (strcmp(argv[i], "--workers") == 0 && i + 1 < argc) {
            cfg.workers = atoi(argv[++i]);
        } else if (strcmp(argv[i], "--out") == 0 && i + 1 < argc) {
            snprintf(cfg.out_dir, sizeof(cfg.out_dir), "%s", argv[++i]);
        } else if (strcmp(argv[i], "--seed") == 0 && i + 1 < argc) {
            cfg.base_seed = strtoull(argv[++i], NULL, 10);
        } else if (strcmp(argv[i], "--limit") == 0 && i + 1 < argc) {
            cfg.limit_scenarios = atoi(argv[++i]);
        } else if (strcmp(argv[i], "--verbose") == 0) {
            verbose = 1;
        }
    }

    if (cfg.mode == NG_MODE_FINALIZE) {
        return run_finalize_mode(cfg.out_dir);
    }

    struct timespec t0, t1;
    clock_gettime(CLOCK_MONOTONIC, &t0);

    NgRegistry *reg = (NgRegistry *)calloc(1, sizeof(NgRegistry));
    NgModelTables *mt = (NgModelTables *)calloc(1, sizeof(NgModelTables));
    NgPairTable *pt = (NgPairTable *)calloc(1, sizeof(NgPairTable));
    uint64_t *bitmap = (uint64_t *)calloc((size_t)NG_BITMAP_WORDS, sizeof(uint64_t));
    if (!reg || !mt || !pt || !bitmap) {
        fprintf(stderr, "Allocation failure\n");
        return 1;
    }

    ng_registry_init(reg, cfg.base_seed);
    ng_model_tables_init(mt);
    if (!ng_pairs_init(pt, reg)) {
        fprintf(stderr, "Pair table allocation failure\n");
        return 1;
    }

    uint64_t obs_pairs = 0, miss_pairs = 0, self_pairs = 0;
    ng_pairs_verify_bitmap(pt, bitmap, &obs_pairs, &miss_pairs, &self_pairs);

    NgScenarioBatch batch;
    if (!ng_scenarios_run_batch(&cfg, reg, pt, mt, cfg.limit_scenarios, &batch)) {
        fprintf(stderr, "Scenario batch failure\n");
        return 1;
    }

    NgAuditBundle audits;
    ng_audit_run_sentinels(reg, pt, mt, cfg.base_seed, &audits);

    NgValidationReport vrep;
    memset(&vrep, 0, sizeof(vrep));
    ng_validation_check_batch(&batch, &vrep);

    NgRunSummary summary;
    memset(&summary, 0, sizeof(summary));
    summary.scenarios_hash = batch.scenarios_hash;
    summary.spec_hash_ok = (uint64_t)verify_spec_lock();
    summary.logical_c_lines = DJ_LOGICAL_C_LINES;
    summary.total_c_lines = DJ_TOTAL_C_LINES;
    summary.ledger_failures = batch.ledger_failures;
    summary.nan_inf_failures = batch.nan_inf_failures;
    summary.missing_pair_failures = (int)miss_pairs;
    summary.self_pair_failures = (int)self_pairs;
    summary.svgs_generated = (cfg.mode == NG_MODE_FULL) ? NG_NUM_SVGS : 0;
    summary.manifest_entries = NG_MANIFEST_TARGET;
    summary.convergence_drift_pct = audits.max_drift_pct;

    uint64_t gh = ng_fnv1a_init();
    gh = ng_fnv1a_u64(gh, batch.scenarios_hash);
    gh = ng_fnv1a_u64(gh, obs_pairs);
    gh = ng_fnv1a_f64(gh, audits.max_drift_pct);
    summary.global_hash = gh;

    NgStageRecord *stages = (NgStageRecord *)calloc(NG_NUM_STAGES, sizeof(NgStageRecord));
    NgCriterion *criteria = (NgCriterion *)calloc(NG_NUM_CRITERIA, sizeof(NgCriterion));

    if (cfg.mode == NG_MODE_FULL || cfg.mode == NG_MODE_SMALL) {
        int write_svgs_flag = (cfg.mode == NG_MODE_FULL) ? 1 : 0;
        ng_stages_execute_all(&cfg, reg, pt, mt, &batch, &audits, &vrep, stages);
        ng_criteria_evaluate_all(&cfg, reg, pt, &batch, &audits, &vrep, &summary, stages, criteria);
        if (!ng_output_write_all(&cfg, reg, mt, &batch, &audits, stages, criteria, &summary, write_svgs_flag)) {
            fprintf(stderr, "Output write failure\n");
            return 1;
        }
        ng_validation_check_files(cfg.out_dir, &vrep);
        ng_stages_execute_all(&cfg, reg, pt, mt, &batch, &audits, &vrep, stages);
        clock_gettime(CLOCK_MONOTONIC, &t1);
        summary.elapsed_sec = wall_seconds(t0, t1);
        summary.peak_rss_mb = get_peak_rss_mb();
        ng_criteria_evaluate_all(&cfg, reg, pt, &batch, &audits, &vrep, &summary, stages, criteria);
        ng_output_write_results_json(cfg.out_dir, stages, criteria, &summary, &audits);
        if (verbose) print_verbose_summary(stages, criteria, &audits);
    } else {
        clock_gettime(CLOCK_MONOTONIC, &t1);
        summary.elapsed_sec = wall_seconds(t0, t1);
        summary.peak_rss_mb = get_peak_rss_mb();
    }

    printf("[NAGARE] mode=%d workers=%d scenarios=%d pairs=%llu ledger_fail=%d "
           "scenarios_hash=%016llx global_hash=%016llx rss=%.2fMB elapsed=%.2fs\n",
           (int)cfg.mode, cfg.workers, batch.num_rows, (unsigned long long)obs_pairs,
           batch.ledger_failures, (unsigned long long)summary.scenarios_hash,
           (unsigned long long)summary.global_hash, summary.peak_rss_mb, summary.elapsed_sec);

    free(stages);
    free(criteria);
    ng_scenarios_batch_free(&batch);
    ng_pairs_free(pt);
    free(bitmap);
    free(pt);
    free(mt);
    free(reg);
    return (batch.ledger_failures == 0 && batch.nan_inf_failures == 0) ? 0 : 1;
}
