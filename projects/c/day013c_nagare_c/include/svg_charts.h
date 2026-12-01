#ifndef NG_SVG_CHARTS_H
#define NG_SVG_CHARTS_H

#include "model.h"
#include "nagare.h"
#include "registry.h"
#include "scenarios.h"

typedef enum {
    NG_CHART_FLOW_BARS = 0,
    NG_CHART_STRESS_SERIES = 1,
    NG_CHART_POLICY_SCATTER = 2,
    NG_CHART_WATERFALL = 3,
    NG_CHART_ECO_HEATMAP = 4,
    NG_CHART_RING_SUMMARY = 5
} NgChartKind;

int ng_svg_write_chart(const char *path, NgChartKind kind, const NgScenarioRow *row,
                       const NgRegistry *reg, const NgModelTables *mt, int chart_idx);

#endif /* NG_SVG_CHARTS_H */
