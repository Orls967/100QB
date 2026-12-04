#ifndef CURSUS_STAGES_H
#define CURSUS_STAGES_H

#include "model.h"
#include <stdint.h>

#define CR_NUM_STAGES 165

typedef struct {
    int32_t stage_id;
    char code[8];
    int32_t scenario_count;
    int64_t total_delivered;
    int64_t total_missed_relay;
    double mean_ontime_pct;
    uint64_t stage_hash;
} cr_stage_summary_t;

int cr_run_stages(const char *out_dir,
                  const cr_scenario_out_t *results,
                  int32_t n_scenarios,
                  int *out_stages_completed,
                  int64_t *out_manifest_entries);

#endif
