#ifndef DAY011E_ECOSYSTEMS_H
#define DAY011E_ECOSYSTEMS_H

#include "config.h"
#include "model.h"
#include <stdint.h>

typedef struct {
    int eco_id;
    const char *code;
    const char *name;
    const char *primary_metric_name;
    double primary_metric_val;
    const char *secondary_metric_name;
    double secondary_metric_val;
    int64_t flow_in;
    int64_t aligned_reused;
    int64_t recovered;
    int64_t rejected;
    int64_t rule_lost;
    int64_t stored;
    double align_ratio;
    double cap_util;
    double synth_impact;
    double benchmark_delta;
} EcosystemMetricResult;

EcosystemMetricResult compute_ecosystem_metrics(
    int eco_id,
    int64_t flow_in,
    int64_t reused,
    int64_t recovered,
    int64_t rejected,
    int64_t lost,
    int64_t stored,
    double avg_noise_ppm,
    double cap_util,
    double cross_eco_share
);

void run_ecosystem_control_benchmarks(EcosystemMetricResult out[NUM_ECOSYSTEMS]);
int verify_60_ecosystem_fixtures(void);

#endif
