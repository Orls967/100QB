#ifndef DAY011E_STAGES_H
#define DAY011E_STAGES_H

#include "config.h"
#include "pairs.h"
#include "registry.h"
#include <stdint.h>

typedef struct {
    int stages_completed;
    int scenario_rows;
    int svg_count;
    int max_svg_bytes;
    int64_t logical_manifest_entries;
    int constant_columns;
    int vacuous_flags;
    uint64_t det_csv_fnv1a;
    uint64_t det_svg_fnv1a;
    double elapsed_sec;
} PipelineRunSummary;

PipelineRunSummary run_full_110_stages(
    const char *out_dir,
    int small_mode,
    int workers,
    int effective_c_lines,
    int check_worker_parity
);

#endif
