#include "stage_groups.h"
#include "rng.h"

#include <math.h>
#include <string.h>

static bool sh_verify_group_a_registry(const ShRunState *st) {
    return st->reg_ok &&
           st->unused_roles == 0 &&
           st->min_role_use >= 3 &&
           st->min_eco_cnt == SH_ENTITIES_PER_ECO &&
           st->dup_jobdesks == 0 &&
           st->bad_entities == 0;
}

static bool sh_verify_group_b_quality_loss(const ShRunState *st) {
    return st->fixtures_ok &&
           st->neg_ctrls_ok &&
           st->audit.ledger_unbalanced_count == 0 &&
           st->diag.ledger_totals_ok;
}

static bool sh_verify_group_c_ecosystems(const ShRunState *st) {
    if (st->distinct_eco < 35) return false;
    double mn = 1.0, mx = 0.0;
    for (int e = 0; e < SH_NUM_ECOSYSTEMS; ++e) {
        double v = st->eco_lic_ratios[e];
        if (!isfinite(v) || v < 0.0 || v > 1.0) return false;
        if (v < mn) mn = v;
        if (v > mx) mx = v;
    }
    return (mx - mn) > 0.02;
}

static bool sh_verify_group_d_all_pairs(const ShRunState *st) {
    return st->audit.pair_mismatch_count == 0 &&
           st->audit.total_missing_pairs == 0 &&
           st->audit.total_self_pairs == 0 &&
           st->hole_ok &&
           st->pair_sens_ok &&
           st->diag.non_degenerate_loop_ok &&
           sh_hot_loop_alloc_count() == 0;
}

static bool sh_verify_group_e_grid(const ShRunState *st, const ShContractReport *cr) {
    return st->audit.total_scenarios >= 240U &&
           st->audit.non_finite_count == 0 &&
           st->audit.out_of_bounds_count == 0 &&
           st->audit.constant_columns_count == 0 &&
           sh_verify_contract_report(cr);
}

static bool sh_verify_group_f_crn(const ShRunState *st, const ShRoyaltyReport *rr) {
    bool q_ok = !st->qsens.is_hampa && st->qsens.ge_3se;
    bool crn_ok = (st->crn_sig_cnt >= 1);
    bool rr_ok = sh_verify_royalty_report_invariants(rr);
    return q_ok && crn_ok && rr_ok;
}

static bool sh_verify_group_g_outputs(const ShRunState *st) {
    if (st->small_mode) {
        return st->worker_parity_ok;
    }
    return st->val.svgs_valid &&
           st->val.gallery_valid &&
           st->worker_parity_ok &&
           st->max_svg_bytes <= 15360U;
}

static bool sh_verify_group_h_integrity(const ShRunState *st) {
    return st->val.scale_parity_13a_ok &&
           st->diag.role_actions_ok &&
           st->diag.se_floor_neg_ctrl_ok &&
           st->analytics_ok;
}

ShStageGroupReport sh_execute_all_stage_groups(const ShRunState *st,
                                               const ShRoyaltyReport *rr,
                                               const ShContractReport *cr) {
    ShStageGroupReport rep;
    memset(&rep, 0, sizeof(rep));

    rep.group_a_ok = sh_verify_group_a_registry(st);
    rep.group_b_ok = sh_verify_group_b_quality_loss(st);
    rep.group_c_ok = sh_verify_group_c_ecosystems(st);
    rep.group_d_ok = sh_verify_group_d_all_pairs(st);
    rep.group_e_ok = sh_verify_group_e_grid(st, cr);
    rep.group_f_ok = sh_verify_group_f_crn(st, rr);
    rep.group_g_ok = sh_verify_group_g_outputs(st);
    rep.group_h_ok = sh_verify_group_h_integrity(st);

    rep.groups_passed = (uint32_t)rep.group_a_ok + (uint32_t)rep.group_b_ok +
                        (uint32_t)rep.group_c_ok + (uint32_t)rep.group_d_ok +
                        (uint32_t)rep.group_e_ok + (uint32_t)rep.group_f_ok +
                        (uint32_t)rep.group_g_ok + (uint32_t)rep.group_h_ok;
    return rep;
}
