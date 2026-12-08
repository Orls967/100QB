#ifndef CLOACA_REPORT_SVG_H
#define CLOACA_REPORT_SVG_H

#include "model.h"

#define CL_TARGET_SVG_COUNT 6555

typedef struct {
    int count;
    int chart_types;
    int min_bytes;
    int med_bytes;
    int max_bytes;
    int unique_hashes;
    char det_svg_fnv1a[17];
} cl_svg_summary_t;

cl_svg_summary_t cl_generate_all_svgs(const char *svg_dir, const cl_scenario_result_t *results, int count);

#endif
