#ifndef SHAKKEI_PIRACY_AUDIT_H
#define SHAKKEI_PIRACY_AUDIT_H

#include "pairs.h"
#include "registry.h"

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    double qual_loss_ratio[SH_NUM_QUALITIES];
    double qual_rights_reject[SH_NUM_QUALITIES];
    double dis_leakage_idx[SH_NUM_DISRUPTIONS];
    double dis_loss_ratio[SH_NUM_DISRUPTIONS];
    double meta_cliff_slope;
    double orphan_risk_ratio;
    double piracy_elasticity;
    bool monotonicity_ok;
} ShPiracyAuditReport;

ShPiracyAuditReport sh_build_piracy_audit_report(const ShScenarioResult *results, uint32_t n_jobs);
bool sh_verify_piracy_audit_invariants(const ShPiracyAuditReport *pa);
bool sh_write_piracy_audit_json(const char *out_dir, const ShPiracyAuditReport *pa);

#endif
