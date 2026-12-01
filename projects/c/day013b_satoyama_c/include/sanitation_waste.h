#ifndef SY_SANITATION_WASTE_H
#define SY_SANITATION_WASTE_H

#include "audit.h"
#include "scenarios.h"

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint16_t eco_id;
    double waste_load_ph;
    double sanitation_coverage;
    double medical_buffer_ratio;
    bool overload_risk;
} SyEcoSanitationStat;

typedef struct {
    SyEcoSanitationStat sites[SY_NUM_ECOSYSTEMS];
    double total_waste_load_ph;
    double mean_sanitation_coverage;
    double mean_medical_buffer;
    uint32_t overload_risk_count;
} SySanitationWasteReport;

void sy_analyze_sanitation_waste(const SyRegistry *reg,
                                 const SyEcoAgg *eco_agg,
                                 const SyAnalyticsSummary *ana,
                                 SySanitationWasteReport *out);

bool sy_verify_sanitation_waste_invariants(const SySanitationWasteReport *rep);

#endif /* SY_SANITATION_WASTE_H */
