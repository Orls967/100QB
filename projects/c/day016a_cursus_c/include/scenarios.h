#ifndef CURSUS_SCENARIOS_H
#define CURSUS_SCENARIOS_H

#include "model.h"
#include <stdint.h>

typedef struct {
    int32_t n_scenarios;
    int32_t n_workers;
    double elapsed_sec;
    double peak_rss_mb;
    uint64_t det_csv_fnv1a;
} cr_run_meta_t;

int cr_execute_scenarios(const cr_registry_t *reg,
                         const cr_eco_rule_t rules[CR_NUM_ECOSYSTEMS],
                         const cr_graph_t *graph,
                         int32_t n_scenarios,
                         int32_t n_workers,
                         int full_pairs_eval,
                         cr_scenario_out_t *results,
                         cr_run_meta_t *meta);

int cr_write_scenarios_and_samples(const char *out_dir,
                                   const cr_scenario_out_t *results,
                                   int32_t n_scenarios,
                                   uint64_t *out_csv_hash);

double cr_get_peak_rss_mb(void);

#endif
