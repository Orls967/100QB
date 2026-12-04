#ifndef CURSUS_OUTPUT_H
#define CURSUS_OUTPUT_H

#include "audit.h"
#include "model.h"
#include "stats.h"
#include <stdint.h>

#define CR_TARGET_SVGS 6555

typedef struct {
    int32_t svg_count;
    int32_t chart_types;
    int32_t unique_hashes;
    int32_t min_bytes;
    int32_t med_bytes;
    int32_t max_bytes;
    uint64_t det_svg_fnv1a;
} cr_svg_summary_t;

int cr_generate_svgs(const char *out_dir,
                     const cr_scenario_out_t *results,
                     int32_t n_scenarios,
                     const cr_stats_report_t *stats,
                     cr_svg_summary_t *out);

int cr_write_summary_figures(const char *fig_dir,
                             const cr_stats_report_t *stats,
                             const double eco_ontime[CR_NUM_ECOSYSTEMS]);

#endif
