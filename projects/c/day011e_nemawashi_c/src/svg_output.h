#ifndef DAY011E_SVG_OUTPUT_H
#define DAY011E_SVG_OUTPUT_H

#include "config.h"
#include <stdint.h>

typedef struct {
    int svg_count;
    int max_svg_bytes;
    int oversized_count;
    uint64_t det_svg_fnv1a;
} SvgSuiteSummary;

SvgSuiteSummary generate_4320_svgs(
    const char *out_dir,
    const double eco_align[NUM_ECOSYSTEMS],
    const double pol_align[NUM_POLICY]
);

#endif
