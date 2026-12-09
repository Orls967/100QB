#ifndef IRIAI_REPORT_SVG_H
#define IRIAI_REPORT_SVG_H

#include "model.h"

#define IRIAI_TARGET_SVGS 6555
#define IRIAI_CHART_TYPES 6

typedef struct {
    int count;
    int chart_types;
    int min_bytes;
    int med_bytes;
    int max_bytes;
    int unique_hashes;
    char det_svg_fnv1a[17];
} IriaiSVGSummary;

IriaiSVGSummary iriai_generate_all_svgs(const char* dir, const IriaiScenarioResult* results, int n_res);

#endif
