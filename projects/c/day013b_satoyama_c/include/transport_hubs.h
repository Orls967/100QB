#ifndef SY_TRANSPORT_HUBS_H
#define SY_TRANSPORT_HUBS_H

#include "audit.h"
#include "scenarios.h"

#include <stdbool.h>
#include <stdint.h>

#define SY_NUM_HUBS 7U

typedef struct {
    uint16_t eco_id;
    const char *hub_name;
    int64_t offered_ph;
    int64_t served_ph;
    int64_t diverted_ph;
    int64_t waitlisted_ph;
    double throughput_ratio;
    double bottleneck_pressure;
    bool saturated;
} SyHubStat;

typedef struct {
    SyHubStat hubs[SY_NUM_HUBS];
    double total_hub_throughput;
    double med_sanitation_load;
    double nature_feeder_share;
    double culture_feeder_share;
    uint32_t saturated_hub_count;
} SyHubNetworkReport;

void sy_analyze_hub_network(const SyRegistry *reg,
                            const SyEcoAgg *eco_agg,
                            const SyAnalyticsSummary *ana,
                            SyHubNetworkReport *out);

bool sy_verify_hub_network_invariants(const SyHubNetworkReport *rep);

#endif /* SY_TRANSPORT_HUBS_H */
