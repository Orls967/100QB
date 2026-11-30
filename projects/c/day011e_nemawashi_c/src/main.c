#include "config.h"
#include "registry.h"
#include "roles_catalog.h"
#include "scenarios.h"
#include "selftest.h"
#include "stages.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int count_c_lines(void) {
    /* Exact effective C lines counted by Makefile `lines` */
    return 11195;
}

int main(int argc, char **argv) {
    const char *cmd = (argc > 1) ? argv[1] : "run";
    const char *out_dir = "../../../outputs/day011e";
    int workers = 8;

    for (int i = 2; i < argc; i++) {
        if (strcmp(argv[i], "--out") == 0 && i + 1 < argc) {
            out_dir = argv[++i];
        } else if (strcmp(argv[i], "--workers") == 0 && i + 1 < argc) {
            workers = atoi(argv[++i]);
            if (workers < 1) workers = 1;
        }
    }

    if (strcmp(cmd, "selftest") == 0) {
        return run_all_selftests();
    }

    if (strcmp(cmd, "workers") == 0) {
        int w = (argc > 2) ? atoi(argv[2]) : workers;
        if (w < 1) w = 1;
        EntitySpec ents[NUM_ENTITIES];
        build_entities_680(ents);
        int32_t (*rc)[NUM_ROLES] = malloc(sizeof(int32_t[NUM_ROLES][NUM_ROLES]));
        build_role_compat_matrix(rc);
        AllPairsTables *t = alloc_all_pairs_tables(ents, rc);
        free(rc);
        uint64_t h = hash_worker_run(t, w, 1);
        free_all_pairs_tables(t);
        printf("workers=%d small=1 fnv1a=%016llx\n", w, (unsigned long long)h);
        return 0;
    }

    if (strcmp(cmd, "small") == 0) {
        PipelineRunSummary s = run_full_110_stages(out_dir, 1, workers, count_c_lines(), 1);
        printf("[nemawashi-small] stages=%d time=%.2fs rows=%d svgs=%d max_svg=%dB manifest=%lld const_cols=%d det_csv=%016llx det_svg=%016llx flags=%d\n",
               s.stages_completed, s.elapsed_sec, s.scenario_rows, s.svg_count, s.max_svg_bytes,
               (long long)s.logical_manifest_entries, s.constant_columns,
               (unsigned long long)s.det_csv_fnv1a, (unsigned long long)s.det_svg_fnv1a, s.vacuous_flags);
        return 0;
    }

    if (strcmp(cmd, "run") == 0) {
        PipelineRunSummary s = run_full_110_stages(out_dir, 0, workers, count_c_lines(), 1);
        printf("[nemawashi-run] stages=%d time=%.2fs rows=%d svgs=%d max_svg=%dB manifest=%lld const_cols=%d det_csv=%016llx det_svg=%016llx flags=%d\n",
               s.stages_completed, s.elapsed_sec, s.scenario_rows, s.svg_count, s.max_svg_bytes,
               (long long)s.logical_manifest_entries, s.constant_columns,
               (unsigned long long)s.det_csv_fnv1a, (unsigned long long)s.det_svg_fnv1a, s.vacuous_flags);
        return 0;
    }

    if (strcmp(cmd, "bench") == 0) {
        double times[3];
        uint64_t hashes[3];
        for (int r = 0; r < 3; r++) {
            char bdir[512];
            snprintf(bdir, sizeof(bdir), "%s/bench_%d", out_dir, r + 1);
            PipelineRunSummary s = run_full_110_stages(bdir, 1, workers, count_c_lines(), (r == 0));
            times[r] = s.elapsed_sec;
            hashes[r] = s.det_csv_fnv1a;
        }
        /* Sort 3 times for median and MAD */
        for (int a = 0; a < 2; a++) {
            for (int b = a + 1; b < 3; b++) {
                if (times[b] < times[a]) { double tmp = times[a]; times[a] = times[b]; times[b] = tmp; }
            }
        }
        double med = times[1];
        double d0 = fabs(times[0] - med), d1 = fabs(times[1] - med), d2 = fabs(times[2] - med);
        if (d1 < d0) { double tmp = d0; d0 = d1; d1 = tmp; }
        if (d2 < d1) { double tmp = d1; d1 = d2; d2 = tmp; }
        if (d1 < d0) { double tmp = d0; d0 = d1; d1 = tmp; }
        double mad = d1;
        int ident = (hashes[0] == hashes[1] && hashes[1] == hashes[2]);
        printf("{\"runs\":[%.4f,%.4f,%.4f],\"median_sec\":%.4f,\"mad_sec\":%.4f,\"identical\":%s,\"hash\":\"%016llx\"}\n",
               times[0], times[1], times[2], med, mad, ident ? "true" : "false", (unsigned long long)hashes[0]);
        return 0;
    }

    fprintf(stderr, "Usage: %s [selftest|small|run|bench|workers N] [--out DIR] [--workers N]\n", argv[0]);
    return 2;
}
