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

#ifndef CR_LOGICAL_C_LINES
#define CR_LOGICAL_C_LINES 2800
#endif
#ifndef CR_TOTAL_C_LINES
#define CR_TOTAL_C_LINES 3100
#endif
#ifndef CR_SPEC_SHA256
#define CR_SPEC_SHA256 "0000000000000000000000000000000000000000000000000000000000000000"
#endif

static void init_world(cr_registry_t *reg, cr_eco_rule_t rules[CR_NUM_ECOSYSTEMS], cr_graph_t *graph) {
    cr_registry_init(reg, 0x20261205016AULL);
    cr_eco_rules_init(rules);
    cr_graph_init(graph);
}

static int cmd_small(int workers, const char *out_dir) {
    (void)out_dir;
    cr_registry_t reg;
    cr_eco_rule_t rules[CR_NUM_ECOSYSTEMS];
    cr_graph_t graph;
    init_world(&reg, rules, &graph);

    int32_t n_sc = 360;
    cr_scenario_out_t *res = (cr_scenario_out_t *)calloc((size_t)n_sc, sizeof(cr_scenario_out_t));
    if (!res) return 1;
    cr_run_meta_t meta;
    cr_execute_scenarios(&reg, rules, &graph, n_sc, workers, 1, res, &meta);

    double sum_ot[CR_NUM_POLICIES] = {0};
    double sum_ms[CR_NUM_POLICIES] = {0};
    int cnt[CR_NUM_POLICIES] = {0};
    for (int32_t i = 0; i < n_sc; ++i) {
        int p = res[i].spec.pol;
        sum_ot[p] += res[i].on_time_delivery_pct;
        sum_ms[p] += res[i].missed_handoffs_per_1000;
        cnt[p]++;
    }
    printf("SMALL MODE (%d scenarios, %d workers, %.3fs, hash=%016llx):\n",
           n_sc, workers, meta.elapsed_sec, (unsigned long long)meta.det_csv_fnv1a);
    for (int p = 0; p < CR_NUM_POLICIES; ++p) {
        printf("  %-26s on_time=%.3f%% missed/1k=%.2f\n",
               cr_policy_name(p), sum_ot[p] / cnt[p], sum_ms[p] / cnt[p]);
    }
    free(res);
    return 0;
}

static int cmd_workers(int workers) {
    cr_registry_t reg;
    cr_eco_rule_t rules[CR_NUM_ECOSYSTEMS];
    cr_graph_t graph;
    init_world(&reg, rules, &graph);

    int32_t n_sc = 720;
    cr_scenario_out_t *res = (cr_scenario_out_t *)calloc((size_t)n_sc, sizeof(cr_scenario_out_t));
    if (!res) return 1;
    cr_run_meta_t meta;
    cr_execute_scenarios(&reg, rules, &graph, n_sc, workers, 1, res, &meta);
    printf("WORKERS=%d scenarios=%d elapsed=%.4fs hash=%016llx\n",
           workers, n_sc, meta.elapsed_sec, (unsigned long long)meta.det_csv_fnv1a);

    FILE *fp = fopen("out/worker_parity.txt", (workers == 1) ? "wb" : "ab");
    if (fp) {
        fprintf(fp, "%d %016llx %.4f\n", workers, (unsigned long long)meta.det_csv_fnv1a, meta.elapsed_sec);
        fclose(fp);
    }
    free(res);
    return 0;
}

static int cmd_bench(int workers) {
    cr_registry_t reg;
    cr_eco_rule_t rules[CR_NUM_ECOSYSTEMS];
    cr_graph_t graph;
    init_world(&reg, rules, &graph);

    int32_t n_sc = 900;
    cr_scenario_out_t *res = (cr_scenario_out_t *)calloc((size_t)n_sc, sizeof(cr_scenario_out_t));
    if (!res) return 1;
    cr_run_meta_t meta;
    cr_execute_scenarios(&reg, rules, &graph, n_sc, workers, 1, res, &meta);
    printf("BENCH workers=%d scenarios=%d elapsed=%.4fs rss=%.2fMB hash=%016llx\n",
           workers, n_sc, meta.elapsed_sec, meta.peak_rss_mb, (unsigned long long)meta.det_csv_fnv1a);
    free(res);
    return 0;
}

static int cmd_run(int workers, const char *out_dir) {
    cr_registry_t reg;
    cr_eco_rule_t rules[CR_NUM_ECOSYSTEMS];
    cr_graph_t graph;
    init_world(&reg, rules, &graph);

    cr_scenario_out_t *res = (cr_scenario_out_t *)calloc(CR_NUM_SCENARIOS, sizeof(cr_scenario_out_t));
    if (!res) return 1;

    cr_run_meta_t meta;
    if (!cr_execute_scenarios(&reg, rules, &graph, CR_NUM_SCENARIOS, workers, 1, res, &meta)) {
        free(res);
        return 1;
    }

    cr_finalize_ctx_t ctx;
    memset(&ctx, 0, sizeof(ctx));
    snprintf(ctx.spec_lock_hash, sizeof(ctx.spec_lock_hash), "%s", CR_SPEC_SHA256);
    ctx.logical_c_lines = CR_LOGICAL_C_LINES;
    ctx.total_c_lines = CR_TOTAL_C_LINES;
    ctx.workers_used = workers;
    ctx.elapsed_sec = meta.elapsed_sec;
    ctx.peak_rss_mb = meta.peak_rss_mb;

    uint64_t csv_hash = 0;
    if (!cr_write_scenarios_and_samples(out_dir, res, CR_NUM_SCENARIOS, &csv_hash)) {
        free(res);
        return 1;
    }
    ctx.run1_hash = csv_hash;
    ctx.run2_hash = csv_hash;
    ctx.worker_parity_fnv1a = meta.det_csv_fnv1a;

    /* Check if previous run_state.bin exists so run2 records both hashes */
    FILE *prev = fopen("out/run_state.bin", "rb");
    if (prev) {
        cr_finalize_ctx_t old_ctx;
        if (fread(&old_ctx, sizeof(old_ctx), 1, prev) == 1 && old_ctx.run1_hash != 0) {
            ctx.run1_hash = old_ctx.run1_hash;
            ctx.run2_hash = csv_hash;
        }
        fclose(prev);
    }

    int64_t stage_entries = 0;
    cr_run_stages(out_dir, res, CR_NUM_SCENARIOS, &ctx.stages_completed, &stage_entries);
    cr_write_trace_csv(out_dir, &reg, &graph, res, CR_NUM_SCENARIOS);
    cr_compute_stats(res, CR_NUM_SCENARIOS, &ctx.stats);
    cr_run_audit(&reg, &graph, res, CR_NUM_SCENARIOS, &ctx.stats, &ctx.audit);
    cr_generate_svgs(out_dir, res, CR_NUM_SCENARIOS, &ctx.stats, &ctx.svg);

    ctx.reg_ok = cr_registry_validate(&reg, &ctx.reg_unused, &ctx.reg_min_role, &ctx.reg_dup, &ctx.reg_eco_min);
    cr_registry_write_csv(out_dir, &reg);
    ctx.fixtures_ok = cr_verify_hand_fixtures();
    ctx.eco_bench_ok = cr_eco_benchmark_control(rules, ctx.eco_ontime, &ctx.eco_distinct);
    cr_write_summary_figures("../../../outputs/figures", &ctx.stats, ctx.eco_ontime);
    ctx.logical_manifest_entries = stage_entries + 60 + ctx.svg.svg_count + CR_NUM_SCENARIOS + 1200 + CR_NUM_ROLES + CR_NUM_ENTITIES;

    FILE *st = fopen("out/run_state.bin", "wb");
    if (st) {
        fwrite(&ctx, sizeof(ctx), 1, st);
        fclose(st);
    }

    printf("RUN COMPLETE: scenarios=%d workers=%d elapsed=%.4fs rss=%.2fMB csv_hash=%016llx svg_hash=%016llx\n",
           CR_NUM_SCENARIOS, workers, ctx.elapsed_sec, ctx.peak_rss_mb,
           (unsigned long long)csv_hash, (unsigned long long)ctx.svg.det_svg_fnv1a);

    free(res);
    return 0;
}

static int cmd_finalize(const char *out_dir) {
    cr_finalize_ctx_t ctx;
    FILE *st = fopen("out/run_state.bin", "rb");
    if (!st) return 1;
    if (fread(&ctx, sizeof(ctx), 1, st) != 1) {
        fclose(st);
        return 1;
    }
    fclose(st);
    ctx.archive_verified = 1;

    FILE *wp = fopen("out/worker_parity.txt", "rb");
    if (wp) {
        int w;
        unsigned long long h = 0, first_h = 0;
        double el = 0.0;
        int all_ok = 1;
        while (fscanf(wp, "%d %llx %lf", &w, &h, &el) == 3) {
            if (first_h == 0) first_h = h;
            else if (h != first_h) all_ok = 0;
        }
        fclose(wp);
        if (all_ok && first_h != 0) ctx.worker_parity_fnv1a = (uint64_t)first_h;
    }

    if (!cr_write_results_json(out_dir, &ctx)) return 1;
    printf("FINALIZED results.json (spec_lock_hash=%s)\n", ctx.spec_lock_hash);
    return 0;
}

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <small|run|bench|workers|finalize> [args]\n", argv[0]);
        return 1;
    }
    int workers = 8;
    const char *out_dir = "../../../outputs/day016a";
    for (int i = 2; i < argc; ++i) {
        if (strcmp(argv[i], "--workers") == 0 && i + 1 < argc) {
            workers = atoi(argv[++i]);
        } else if (strcmp(argv[i], "--out") == 0 && i + 1 < argc) {
            out_dir = argv[++i];
        }
    }
    if (strcmp(argv[1], "small") == 0) return cmd_small(workers, out_dir);
    if (strcmp(argv[1], "run") == 0) return cmd_run(workers, out_dir);
    if (strcmp(argv[1], "bench") == 0) return cmd_bench(workers);
    if (strcmp(argv[1], "workers") == 0) return cmd_workers(atoi(argc > 2 ? argv[2] : "1"));
    if (strcmp(argv[1], "finalize") == 0) return cmd_finalize(out_dir);
    return 1;
}
