#include "collateral_eligibility_rules.h"

#include <math.h>
#include <string.h>

static double clamp_el(double v, double lo, double hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static int check_central_bank_eligibility(const NgEcoRule *er, const NgQualityRegime *qr,
                                          const NgPolicySpec *ps, double eff_hc) {
    if (qr->grade_floor < 25.0) return 0;
    if (er->collateral_tier <= 2 && eff_hc <= 1600.0) return 1;
    if (er->collateral_tier == 3 && ps->collateral_upgrade > 0.25 && eff_hc <= 2100.0) return 1;
    if (er->id == 29 || er->id == 30) return 1;
    return 0;
}

static int check_ccp_eligibility(const NgEcoRule *er, double eff_hc, int d) {
    double max_hc = (d == 2 || d == 8) ? 2600.0 : 2400.0;
    if (er->collateral_tier <= 3 && eff_hc <= max_hc) return 1;
    if (er->collateral_tier == 4 && er->netting_affinity > 0.55 && eff_hc <= 2000.0) return 1;
    return 0;
}

static int check_bilateral_csa_eligibility(const NgEcoRule *er, double eff_hc, const NgPolicySpec *ps) {
    double limit = 3800.0 + 450.0 * ps->haircut_cap_dampener;
    if (er->category == NG_ECO_TIER_NONBANK_ALT && eff_hc > 3200.0) return 0;
    return (eff_hc <= limit) ? 1 : 0;
}

static double currency_mismatch_addon_bps(const NgEcoRule *er, int d) {
    double base = (er->id >= 13 && er->id <= 15) ? 120.0 : 45.0;
    if (d == 5) base *= 2.1;
    return base;
}

static double wrong_way_exclusion_penalty_bps(const NgEcoRule *er, int d) {
    if (d == 6 && er->category == NG_ECO_TIER_SOVEREIGN) return 95.0;
    if (d == 7 && er->category == NG_ECO_TIER_BANKING_CREDIT) return 130.0;
    if (d == 8 && er->category == NG_ECO_TIER_CAPITAL_MKT) return 150.0;
    return 15.0;
}

static double concentration_cap_haircut_bps(const NgEcoRule *er, const NgPolicySpec *ps) {
    double base = (er->liquidity_scale > 1.05) ? 65.0 : 25.0;
    return base * (1.0 - 0.30 * ps->collateral_upgrade);
}

static double compute_total_eligibility_haircut(const NgEcoRule *er, int d, int q, const NgPolicySpec *ps) {
    double base_hc = ng_eco_effective_haircut_bps(er, q, d);
    double fx_add = currency_mismatch_addon_bps(er, d);
    double wwr_add = wrong_way_exclusion_penalty_bps(er, d);
    double conc_add = concentration_cap_haircut_bps(er, ps);
    double gross = base_hc + fx_add * 0.20 + wwr_add * 0.25 + conc_add * 0.15;
    double damped = gross * (1.0 - 0.30 * ps->haircut_cap_dampener);
    return clamp_el(damped, 15.0, 6500.0);
}

NgEligibilityReport ng_collateral_eligibility_audit(const NgRegistry *reg, const NgModelTables *mt,
                                                    int d, int q, int p) {
    NgEligibilityReport rep;
    memset(&rep, 0, sizeof(rep));

    const NgQualityRegime *qr = &mt->qualities[q];
    const NgPolicySpec *ps = &mt->policies[p];

    double sum_hc = 0.0;
    for (int e = 0; e < NG_NUM_ECOSYSTEMS; ++e) {
        const NgEcoRule *er = &reg->ecosystems[e];
        double hc = compute_total_eligibility_haircut(er, d, q, ps);
        sum_hc += hc;

        int cb_ok = check_central_bank_eligibility(er, qr, ps, hc);
        int ccp_ok = check_ccp_eligibility(er, hc, d);
        int bil_ok = check_bilateral_csa_eligibility(er, hc, ps);

        if (cb_ok) rep.cb_eligible_count++;
        if (ccp_ok) rep.ccp_eligible_count++;
        if (bil_ok) rep.bilateral_eligible_count++;
        else rep.rejected_count++;
    }

    rep.mean_effective_haircut_bps = sum_hc / (double)NG_NUM_ECOSYSTEMS;
    rep.cross_border_accept_rate = (double)rep.ccp_eligible_count / (double)NG_NUM_ECOSYSTEMS;
    return rep;
}
