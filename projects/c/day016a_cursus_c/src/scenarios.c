#if !defined(__APPLE__)
#define _POSIX_C_SOURCE 200809L
#endif
#include "scenarios.h"
#include "rng.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <time.h>

typedef struct {
    const cr_registry_t *reg;
    const cr_eco_rule_t *rules;
    const cr_graph_t *graph;
    cr_scenario_out_t *results;
    int32_t start_idx;
    int32_t end_idx;
    int full_pairs_eval;
} cr_worker_arg_t;

static void *worker_fn(void *arg) {
    cr_worker_arg_t *w = (cr_worker_arg_t *)arg;
    cr_pair_scratch_t *scratch = (cr_pair_scratch_t *)calloc(1, sizeof(cr_pair_scratch_t));
    if (!scratch) return NULL;
    for (int32_t i = w->start_idx; i < w->end_idx; ++i) {
        cr_scenario_spec_t spec;
        cr_decode_scenario(i, &spec);
        cr_run_scenario(w->reg, w->rules, w->graph, scratch, &spec, w->full_pairs_eval, &w->results[i]);
    }
    free(scratch);
    return NULL;
}

double cr_get_peak_rss_mb(void) {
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

static double monotonic_sec(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
}

int cr_execute_scenarios(const cr_registry_t *reg,
                         const cr_eco_rule_t rules[CR_NUM_ECOSYSTEMS],
                         const cr_graph_t *graph,
                         int32_t n_scenarios,
                         int32_t n_workers,
                         int full_pairs_eval,
                         cr_scenario_out_t *results,
                         cr_run_meta_t *meta) {
    if (n_workers < 1) n_workers = 1;
    if (n_workers > 16) n_workers = 16;

    double t0 = monotonic_sec();
    if (n_workers == 1) {
        cr_worker_arg_t arg = {reg, rules, graph, results, 0, n_scenarios, full_pairs_eval};
        worker_fn(&arg);
    } else {
        pthread_t threads[16];
        cr_worker_arg_t args[16];
        for (int32_t w = 0; w < n_workers; ++w) {
            args[w].reg = reg;
            args[w].rules = rules;
            args[w].graph = graph;
            args[w].results = results;
            args[w].start_idx = (int32_t)(((int64_t)w * n_scenarios) / n_workers);
            args[w].end_idx = (int32_t)(((int64_t)(w + 1) * n_scenarios) / n_workers);
            args[w].full_pairs_eval = full_pairs_eval;
            if (pthread_create(&threads[w], NULL, worker_fn, &args[w]) != 0) {
                return 0;
            }
        }
        for (int32_t w = 0; w < n_workers; ++w) {
            pthread_join(threads[w], NULL);
        }
    }
    double t1 = monotonic_sec();

    uint64_t h = 14695981039346656037ULL;
    for (int32_t i = 0; i < n_scenarios; ++i) {
        h ^= results[i].row_hash;
        h *= 1099511628211ULL;
    }

    if (meta) {
        meta->n_scenarios = n_scenarios;
        meta->n_workers = n_workers;
        meta->elapsed_sec = t1 - t0;
        meta->peak_rss_mb = cr_get_peak_rss_mb();
        meta->det_csv_fnv1a = h;
    }
    return 1;
}

int cr_write_scenarios_and_samples(const char *out_dir,
                                   const cr_scenario_out_t *results,
                                   int32_t n_scenarios,
                                   uint64_t *out_csv_hash) {
    char csv_path[512];
    snprintf(csv_path, sizeof(csv_path), "%s/scenarios_all.csv", out_dir);
    FILE *fp = fopen(csv_path, "wb");
    if (!fp) return 0;

    static const char *HDR =
        "scenario_id,dis,sch,dem,cap,rule,pol,"
        "parcels_entered,parcels_delivered,parcels_on_time,parcels_missed_relay,"
        "parcels_in_transit_wait,parcels_lost_rule,parcels_end_queue,"
        "on_time_delivery_pct,missed_handoffs_per_1000,median_delivery_hours,"
        "p95_delivery_hours,queue_load_parcel_hours,throughput_per_step,"
        "mean_graph_dist_su,cluster_disparity_idx,disrupted_on_time_pct,routed_pairs";

    fprintf(fp, "_scenario,%s\n", HDR);

    for (int32_t i = 0; i < n_scenarios; ++i) {
        const cr_scenario_out_t *r = &results[i];
        char row_buf[1024];
        snprintf(row_buf, sizeof(row_buf),
                 "%d,%d,%d,%d,%d,%d,%d,"
                 "%lld,%lld,%lld,%lld,%lld,%lld,%lld,"
                 "%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%llu",
                 r->spec.scenario_id, r->spec.dis, r->spec.sch, r->spec.dem,
                 r->spec.cap, r->spec.rule, r->spec.pol,
                 (long long)r->ledger.parcels_entered,
                 (long long)r->ledger.parcels_delivered,
                 (long long)r->ledger.parcels_on_time,
                 (long long)r->ledger.parcels_missed_relay,
                 (long long)r->ledger.parcels_in_transit_wait,
                 (long long)r->ledger.parcels_lost_rule,
                 (long long)r->ledger.parcels_end_queue,
                 r->on_time_delivery_pct, r->missed_handoffs_per_1000,
                 r->median_delivery_hours, r->p95_delivery_hours,
                 r->queue_load_parcel_hours, r->throughput_per_step,
                 r->mean_graph_dist_su, r->cluster_disparity_idx,
                 r->disrupted_on_time_pct, (unsigned long long)r->routed_pairs);

        fprintf(fp, "sc_%05d,%s\n", i, row_buf);

        if (i < 60) {
            char spath[512];
            snprintf(spath, sizeof(spath), "%s/samples/sc_%05d.csv", out_dir, i);
            FILE *sf = fopen(spath, "wb");
            if (sf) {
                fprintf(sf, "%s\n%s\n", HDR, row_buf);
                fclose(sf);
            }
        }
    }
    fclose(fp);
    if (out_csv_hash) *out_csv_hash = cr_fnv1a_file(csv_path);
    return 1;
}
