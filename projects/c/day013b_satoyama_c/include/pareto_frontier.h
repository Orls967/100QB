#ifndef SY_PARETO_FRONTIER_H
#define SY_PARETO_FRONTIER_H

#include "tourism_report.h"

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    bool pareto_3d[SY_NUM_POLICIES];
    double max_regret[SY_NUM_POLICIES];
    uint16_t minimax_regret_policy;
    uint32_t eco_tier_counts[5];
    uint32_t pareto_3d_count;
} SyParetoReport;

void sy_analyze_pareto_and_regret(const SyAnalyticsSummary *ana,
                                  const SyTourismReport *trep,
                                  SyParetoReport *out);

bool sy_verify_pareto_report_invariants(const SyParetoReport *rep);

#endif /* SY_PARETO_FRONTIER_H */
