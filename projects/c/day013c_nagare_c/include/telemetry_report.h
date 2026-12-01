#ifndef NG_TELEMETRY_REPORT_H
#define NG_TELEMETRY_REPORT_H

#include "nagare.h"
#include "scenarios.h"

typedef struct {
    double mean;
    double sd;
    double min_val;
    double p05;
    double p50;
    double p95;
    double max_val;
} NgQuantileStats;

typedef struct {
    NgQuantileStats settled;
    NgQuantileStats netted;
    NgQuantileStats rejected;
    NgQuantileStats lost;
    NgQuantileStats contagion;
    NgQuantileStats latency;
} NgTelemetrySummary;

NgTelemetrySummary ng_telemetry_compute(const NgScenarioBatch *batch);
int ng_telemetry_write_json(const char *out_dir, const NgTelemetrySummary *ts);
int ng_telemetry_write_breakdowns(const char *out_dir, const NgScenarioBatch *batch);

#endif /* NG_TELEMETRY_REPORT_H */
