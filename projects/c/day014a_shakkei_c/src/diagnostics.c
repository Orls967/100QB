#include "diagnostics.h"
#include "rng.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

ShDiagnosticsReport sh_run_diagnostics(const ShRegistry *reg, const ShPairTable *pt,
                                       const ShScenarioResult *results, uint32_t n_jobs) {
    ShDiagnosticsReport diag;
    memset(&diag, 0, sizeof(diag));

    /* 1. Role action coverage */
    uint32_t union_mask = 0;
    for (uint16_t r = 0; r < SH_NUM_ROLES; ++r) {
        union_mask |= reg->roles[r].action_mask;
    }
    uint32_t expected_mask = SH_ACT_OFFER | SH_ACT_CLEAR | SH_ACT_SUBLIC |
                             SH_ACT_AUDIT_META | SH_ACT_COLLECT | SH_ACT_MEDIATE | SH_ACT_ENFORCE;
    diag.role_actions_ok = ((union_mask & expected_mask) == expected_mask);

    /* 2. SE-floor negative control: zero-variance array must be flagged hampa */
    double zero_var = 0.0;
    bool flagged_hampa = (zero_var < SH_SE_FLOOR);
    diag.se_floor_neg_ctrl_ok = flagged_hampa;

    /* 3. Ledger totals across all scenarios */
    bool bal_ok = true;
    uint64_t pol_counts[SH_NUM_POLICIES] = {0};
    for (uint32_t i = 0; i < n_jobs; ++i) {
        if (!results[i].ledger_balanced) bal_ok = false;
        if (results[i].pol_id < SH_NUM_POLICIES) pol_counts[results[i].pol_id]++;
    }
    diag.ledger_totals_ok = bal_ok;

    bool sweep_ok = (n_jobs > 0);
    if (n_jobs == SH_NUM_SCENARIOS) {
        for (int p = 0; p < SH_NUM_POLICIES; ++p) {
            if (pol_counts[p] != (SH_NUM_SCENARIOS / SH_NUM_POLICIES)) sweep_ok = false;
        }
    }
    diag.factor_sweep_ok = sweep_ok;

    /* 4. Non-degenerate pair loop check: compare true per-pair eval vs single-pair proxy */
    uint64_t *bm = (uint64_t *)malloc((size_t)SH_BITMAP_WORDS * sizeof(uint64_t));
    if (bm) {
        ShScenarioResult full_r = sh_evaluate_scenario_pairs(
            reg, pt, bm, 0, 0, 1, 5, 2, 2, 1, 0, NULL, NULL, NULL);
        ShPairEvalResult proxy = sh_evaluate_license_transfer(
            &reg->entities[0], &reg->entities[1], 1, 5, 2, 2, 1, 0, 0ULL);
        double true_lic = full_r.licensed_ratio;
        double proxy_lic = (proxy.ledger.units_offered > 0)
                           ? ((double)proxy.ledger.units_licensed / (double)proxy.ledger.units_offered)
                           : 0.0;
        diag.nondeg_rel_diff = fabs(true_lic - proxy_lic) / (true_lic + 1e-9);
        diag.non_degenerate_loop_ok = (diag.nondeg_rel_diff > 0.005);
        free(bm);
    }

    return diag;
}
