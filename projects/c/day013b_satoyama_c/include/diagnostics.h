#ifndef SY_DIAGNOSTICS_H
#define SY_DIAGNOSTICS_H

#include "analytics.h"
#include "community_equity.h"
#include "cross_validation.h"
#include "diversion_graph.h"
#include "eco_capacity.h"
#include "experience_index.h"
#include "heritage_buffers.h"
#include "pareto_frontier.h"
#include "permit_clearing.h"
#include "policy_matrix.h"
#include "quota_forecast.h"
#include "safety_audit.h"
#include "sanitation_waste.h"
#include "scenarios.h"
#include "seasonality.h"
#include "transport_hubs.h"

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    double max_policy_resilience;
    double min_policy_resilience;
    double quality_spread;
    double disruption_spread;
    bool all_ok;
} SyDiagnosticsSummary;

SyDiagnosticsSummary sy_compute_diagnostics(const SyDeepAnalytics *deep);

bool sy_check_role_action_coverage(const SyRegistry *reg, uint32_t *action_counts_out);
bool sy_check_policy_dominance_sanity(const SyDeepAnalytics *deep);
bool sy_check_crn_invariants(const SyCrnSummary *crn);
bool sy_check_factor_sweep_totals(const SyDeepAnalytics *deep, uint32_t n_rows);
bool sy_check_ledger_conservation_totals(const SyScenarioRow *rows, uint32_t n_rows);

bool sy_write_extended_audits_summary(const char *out_dir,
                                      const SyHubNetworkReport *hub,
                                      const SySeasonalityReport *seas,
                                      const SyEcoCapacityReport *ecap,
                                      const SyPolicyMatrix *pm,
                                      const SySafetyAuditReport *saf,
                                      const SyCommunityEquityReport *com,
                                      const SyParetoReport *par,
                                      const SyDiversionGraphReport *divg,
                                      const SyExperienceReport *exp,
                                      const SyQuotaForecastReport *qf,
                                      const SyCrossValidationReport *cv,
                                      const SyPermitClearingReport *pc,
                                      const SySanitationWasteReport *sw,
                                      const SyHeritageBufferReport *hb);

bool sy_verify_all_extended_reports(const SyHubNetworkReport *hub,
                                    const SySeasonalityReport *seas,
                                    const SyEcoCapacityReport *ecap,
                                    const SyPolicyMatrix *pm,
                                    const SySafetyAuditReport *saf,
                                    const SyCommunityEquityReport *com,
                                    const SyParetoReport *par,
                                    const SyDiversionGraphReport *divg,
                                    const SyExperienceReport *exp,
                                    const SyQuotaForecastReport *qf,
                                    const SyCrossValidationReport *cv,
                                    const SyPermitClearingReport *pc,
                                    const SySanitationWasteReport *sw,
                                    const SyHeritageBufferReport *hb,
                                    uint32_t n_rows);

#endif /* SY_DIAGNOSTICS_H */
