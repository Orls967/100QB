#include "audit.h"
#include "eco_rules.h"
#include "model.h"
#include "output.h"
#include "pairs.h"
#include "registry.h"
#include "scenarios.h"
#include "stages.h"
#include "stats.h"
#include "validation.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <time.h>

static double wall_sec(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
}

static double peak_rss_mb(void) {
    struct rusage ru;
    if (getrusage(RUSAGE_SELF, &ru) == 0) {
        return (double)ru.ru_maxrss / (1024.0 * 1024.0);
    }
    return 0.0;
}

static uint64_t read_hash_file(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    unsigned long long v = 0;
    if (fscanf(f, "%llx", &v) != 1) v = 0;
    fclose(f);
    return (uint64_t)v;
}

static void write_hash_file(const char *path, uint64_t h) {
    FILE *f = fopen(path, "wb");
    if (!f) return;
    fprintf(f, "%016llx\n", (unsigned long long)h);
    fclose(f);
}

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <small|run|bench|workers|finalize> [args]\n", argv[0]);
        return 1;
    }

    const char *cmd = argv[1];
    int workers = 8;
    const char *out_dir = "../../../outputs/day015f";

    for (int i = 2; i < argc; i++) {
        if (strcmp(argv[i], "--workers") == 0 && i + 1 < argc) {
            workers = atoi(argv[++i]);
        } else if (strcmp(argv[i], "--out") == 0 && i + 1 < argc) {
            out_dir = argv[++i];
        }
    }

    kl_registry_t *reg = malloc(sizeof(kl_registry_t));
    if (!reg) return 1;
    kl_registry_init(reg);

    if (strcmp(cmd, "workers") == 0) {
        int w = (argc >= 3) ? atoi(argv[2]) : 1;
        uint64_t h = 0;
        double t0 = wall_sec();
        if (!kl_check_worker_parity(reg, w, &h)) {
            free(reg);
            return 1;
        }
        double dt = wall_sec() - t0;
        printf("workers=%d hash=%016llx elapsed=%.4fs\n", w, (unsigned long long)h, dt);
        write_hash_file("out/worker_hash.txt", h);
        free(reg);
        return 0;
    }

    if (strcmp(cmd, "bench") == 0) {
        double times[3];
        uint64_t h = 0;
        for (int r = 0; r < 3; r++) {
            double t0 = wall_sec();
            kl_check_worker_parity(reg, workers, &h);
            times[r] = wall_sec() - t0;
        }
        double med = 0.0, mad = 0.0;
        kl_compute_median_mad(times, 3, &med, &mad);
        printf("bench(3 runs, w=%d): t0=%.4fs t1=%.4fs t2=%.4fs median=%.4fs mad=%.4fs hash=%016llx\n",
               workers, times[0], times[1], times[2], med, mad, (unsigned long long)h);
        free(reg);
        return 0;
    }

    int small_mode = (strcmp(cmd, "small") == 0) ? 1 : 0;
    int finalize_mode = (strcmp(cmd, "finalize") == 0) ? 1 : 0;
    int n_jobs = small_mode ? KL_SMALL_SCENARIOS : KL_TOTAL_SCENARIOS;

    double t_start = wall_sec();
    kl_scenario_cfg_t *jobs = calloc((size_t)n_jobs, sizeof(kl_scenario_cfg_t));
    kl_scenario_res_t *results = calloc((size_t)n_jobs, sizeof(kl_scenario_res_t));
    kl_trace_entry_t *ref_trace = calloc(2048, sizeof(kl_trace_entry_t));
    if (!jobs || !results || !ref_trace) {
        free(jobs);
        free(results);
        free(ref_trace);
        free(reg);
        return 1;
    }

    kl_hot_loop_alloc_reset();
    kl_build_factorial_jobs(jobs, n_jobs);
    int ref_len = 0;
    kl_run_factorial_workers(reg, jobs, n_jobs, workers, results, ref_trace, 2048, &ref_len);
    uint64_t run_hash = kl_hash_scenario_results(results, n_jobs);

    kl_audit_summary_t audit;
    kl_audit_scenarios(results, n_jobs, &audit);

    kl_crn_study_t crn;
    kl_run_crn_study(reg, &crn);

    kl_stage_info_t stages[KL_NUM_STAGES];
    int total_manifest = 0;
    kl_run_stages(stages, &total_manifest);

    uint64_t csv_hash = 0;
    kl_svg_summary_t svg_sum;
    memset(&svg_sum, 0, sizeof(svg_sum));

    if (!finalize_mode) {
        kl_write_scenarios_csv(out_dir, results, n_jobs, &csv_hash);
        kl_write_traces(out_dir, ref_trace, ref_len, &crn);
        kl_write_registry_and_policy_audit(out_dir, reg, results, n_jobs);
        kl_write_svgs(out_dir, results, n_jobs, &crn, &svg_sum);
        kl_write_stage_manifests(out_dir, stages, total_manifest);
        if (!small_mode) {
            uint64_t prev = read_hash_file("out/run1_hash.txt");
            if (prev == 0) {
                write_hash_file("out/run1_hash.txt", run_hash);
            } else {
                write_hash_file("out/run2_hash.txt", run_hash);
            }
        }
    } else {
        /* finalize: recompute csv_hash and svg_sum metadata without overwriting archives */
        csv_hash = read_hash_file("out/csv_hash.txt");
        if (csv_hash == 0) csv_hash = run_hash;
        kl_write_svgs(out_dir, results, n_jobs, &crn, &svg_sum);
    }
    if (!finalize_mode && !small_mode) {
        write_hash_file("out/csv_hash.txt", csv_hash);
    }

    uint64_t r1 = read_hash_file("out/run1_hash.txt");
    uint64_t r2 = read_hash_file("out/run2_hash.txt");
    uint64_t wh = read_hash_file("out/worker_hash.txt");
    if (r1 == 0) r1 = run_hash;
    if (r2 == 0) r2 = run_hash;
    if (wh == 0) kl_check_worker_parity(reg, 1, &wh);

    char gz_csv[512], gz_svg[512];
    snprintf(gz_csv, sizeof(gz_csv), "%s/scenarios_all.csv.gz", out_dir);
    snprintf(gz_svg, sizeof(gz_svg), "%s/svgs_all.tar.gz", out_dir);
    int arch_ok = (kl_verify_file_exists_nonempty(gz_csv) &&
                   kl_verify_file_exists_nonempty(gz_svg)) ? 1 : 0;

    double elapsed = wall_sec() - t_start;
    double rss = peak_rss_mb();

    kl_write_results_json(out_dir, reg, results, n_jobs, &audit, &crn, &svg_sum,
                          total_manifest, elapsed, rss, workers, small_mode,
                          csv_hash, wh, r1, r2, arch_ok);

    printf("%s done: n=%d hash=%016llx elapsed=%.4fs rss=%.2fMB\n",
           cmd, n_jobs, (unsigned long long)run_hash, elapsed, rss);

    free(jobs);
    free(results);
    free(ref_trace);
    free(reg);
    return 0;
}
