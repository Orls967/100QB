#include "federation_governance.h"

#include <string.h>

NgGovernanceReport ng_federation_governance_audit(const NgRegistry *reg, const NgModelTables *mt,
                                                  int d, int m, int p) {
    NgGovernanceReport rep;
    memset(&rep, 0, sizeof(rep));

    const NgDisruptionProfile *dp = &mt->disruptions[d];
    const NgContractRule *mr = &mt->contracts[m];
    const NgPolicySpec *ps = &mt->policies[p];

    for (int e = 0; e < NG_NUM_ECOSYSTEMS; ++e) {
        const NgEcoRule *er = &reg->ecosystems[e];
        if (er->exposure_limit_bps >= 5000.0 && er->base_haircut_bps >= 30.0) {
            rep.compliant_ecosystems++;
        }
    }
    for (int r = 0; r < NG_NUM_ROLES; ++r) {
        if (reg->roles[r].assigned_count >= NG_ENTITIES_PER_ROLE) {
            rep.compliant_roles++;
        }
    }

    if (d >= 8) rep.escalation_tier = 3;
    else if (d >= 5) rep.escalation_tier = 2;
    else if (d >= 1) rep.escalation_tier = 1;
    else rep.escalation_tier = 0;

    if (ps->exposure_strictness > 0.40 && mr->rejection_strictness > 0.50) {
        rep.policy_conflicts++;
    }
    if (ps->repo_backstop > 0.30 && dp->rtgs_congestion > 0.55) {
        rep.policy_conflicts++;
    }

    rep.coordination_score = 0.72 + 0.12 * ps->netting_boost + 0.10 * ps->fx_swap_bridge
                           - 0.06 * (double)rep.policy_conflicts;
    if (rep.coordination_score > 0.99) rep.coordination_score = 0.99;
    return rep;
}
