#ifndef NG_FEDERATION_GOVERNANCE_H
#define NG_FEDERATION_GOVERNANCE_H

#include "model.h"
#include "nagare.h"
#include "registry.h"

typedef struct {
    int compliant_ecosystems;
    int compliant_roles;
    int escalation_tier; /* 0=Routine, 1=Elevated, 2=CrisisCollege, 3=Resolution */
    double coordination_score;
    int policy_conflicts;
} NgGovernanceReport;

NgGovernanceReport ng_federation_governance_audit(const NgRegistry *reg, const NgModelTables *mt,
                                                  int d, int m, int p);

#endif /* NG_FEDERATION_GOVERNANCE_H */
