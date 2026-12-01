#ifndef SY_DIVERSION_GRAPH_H
#define SY_DIVERSION_GRAPH_H

#include "audit.h"
#include "scenarios.h"

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    double cat_flow[3][3];
    double eco_net_balance[SY_NUM_ECOSYSTEMS];
    double total_diversion_eff;
    double waitlist_overflow_ratio;
    uint16_t top_sink_eco;
    uint16_t top_source_eco;
} SyDiversionGraphReport;

void sy_analyze_diversion_graph(const SyRegistry *reg,
                                const SyEcoAgg *eco_agg,
                                const SyAnalyticsSummary *ana,
                                SyDiversionGraphReport *out);

bool sy_verify_diversion_graph_invariants(const SyDiversionGraphReport *rep);

#endif /* SY_DIVERSION_GRAPH_H */
