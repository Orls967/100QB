#ifndef SHAKKEI_DIAGNOSTICS_H
#define SHAKKEI_DIAGNOSTICS_H

#include "pairs.h"
#include "registry.h"
#include "scenarios.h"

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    bool role_actions_ok;
    bool se_floor_neg_ctrl_ok;
    bool ledger_totals_ok;
    bool factor_sweep_ok;
    bool non_degenerate_loop_ok;
    double nondeg_rel_diff;
} ShDiagnosticsReport;

ShDiagnosticsReport sh_run_diagnostics(const ShRegistry *reg, const ShPairTable *pt,
                                       const ShScenarioResult *results, uint32_t n_jobs);

#endif
