#ifndef SHAKKEI_DISPUTE_MEDIATION_H
#define SHAKKEI_DISPUTE_MEDIATION_H

#include "pairs.h"
#include "registry.h"

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    double family_conflict_idx[SH_NUM_FAMILIES];
    double pol_dispute_mean[SH_NUM_POLICIES];
    double dis_dispute_mean[SH_NUM_DISRUPTIONS];
    double mediation_stress_reduction;
    double max_family_conflict;
    double min_family_conflict;
    bool mediation_invariants_ok;
} ShDisputeMediationReport;

ShDisputeMediationReport sh_build_dispute_mediation_report(const ShScenarioResult *results, uint32_t n_jobs,
                                                           const ShRegistry *reg, const ShPairTable *pt);
bool sh_verify_dispute_mediation_invariants(const ShDisputeMediationReport *dm);
bool sh_write_dispute_mediation_json(const char *out_dir, const ShDisputeMediationReport *dm);

#endif
