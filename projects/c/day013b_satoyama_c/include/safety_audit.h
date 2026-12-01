#ifndef SY_SAFETY_AUDIT_H
#define SY_SAFETY_AUDIT_H

#include "audit.h"
#include "scenarios.h"

#include <stdbool.h>
#include <stdint.h>

#define SY_RISK_ECOS 6U

typedef struct {
    uint16_t eco_id;
    const char *name;
    double safety_compliance;
    double diversion_fallback_ratio;
    double stress_score;
    bool alert;
} SyRiskEcoStat;

typedef struct {
    SyRiskEcoStat sites[SY_RISK_ECOS];
    double med_capacity_ratio;
    double san_capacity_ratio;
    double mean_risk_compliance;
    uint32_t alert_count;
} SySafetyAuditReport;

void sy_analyze_safety_audit(const SyRegistry *reg,
                             const SyAnalyticsSummary *ana,
                             const SyEcoAgg *eco_agg,
                             SySafetyAuditReport *out);

bool sy_verify_safety_audit_invariants(const SySafetyAuditReport *rep);

#endif /* SY_SAFETY_AUDIT_H */
