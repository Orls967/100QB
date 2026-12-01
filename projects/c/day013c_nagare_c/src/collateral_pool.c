#include "collateral_pool.h"

#include <math.h>
#include <string.h>

static double clamp_d(double v, double lo, double hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

double ng_collateral_wrong_way_risk_bps(const NgEcoRule *pledger, const NgEcoRule *receiver, int d) {
    if (!pledger || !receiver) return 0.0;
    double same_cat = (pledger->category == receiver->category) ? 1.0 : 0.25;
    double tier_risk = (double)pledger->collateral_tier * 28.0;
    double dis_mult = 1.0 + 0.22 * (double)d;
    if (d == 2 || d == 6 || d == 8) dis_mult += 0.45;
    double wwr = same_cat * tier_risk * dis_mult;
    return clamp_d(wwr, 0.0, 1200.0);
}

double ng_collateral_concentration_penalty(const double eco_weights[NG_NUM_ECOSYSTEMS]) {
    double sum = 0.0;
    for (int i = 0; i < NG_NUM_ECOSYSTEMS; ++i) {
        if (eco_weights[i] > 0.0) sum += eco_weights[i];
    }
    if (sum <= 1e-12) return 0.0;

    double hhi = 0.0;
    for (int i = 0; i < NG_NUM_ECOSYSTEMS; ++i) {
        double s = (eco_weights[i] > 0.0) ? (eco_weights[i] / sum) : 0.0;
        hhi += s * s;
    }
    double baseline_hhi = 1.0 / (double)NG_NUM_ECOSYSTEMS;
    double excess = hhi - baseline_hhi;
    if (excess < 0.0) excess = 0.0;
    return clamp_d(excess * 4500.0, 0.0, 650.0);
}

static double tier_eligibility_limit(int tier, int quality_idx, int policy_idx) {
    double base = 1.0;
    switch (tier) {
        case 1: base = 1.00; break;
        case 2: base = 0.85; break;
        case 3: base = 0.62; break;
        default: base = 0.35; break;
    }
    double q_drag = (double)quality_idx * 0.015;
    double p_lift = (policy_idx == 6) ? 0.16 : ((policy_idx == 1) ? 0.10 : ((policy_idx == 8) ? 0.12 : 0.0));
    return clamp_d(base - q_drag + p_lift, 0.10, 1.00);
}

static double compute_rehypothecation_chain(int tier, double haircut_bps, int d, int p) {
    double base_vel = 1.0;
    switch (tier) {
        case 1: base_vel = 2.85; break;
        case 2: base_vel = 2.05; break;
        case 3: base_vel = 1.35; break;
        default: base_vel = 0.75; break;
    }
    double hc_drag = 1.0 - clamp_d(haircut_bps / 6000.0, 0.0, 0.75);
    double stress_drag = (d == 1 || d == 8 || d == 9) ? 0.68 : 0.90;
    double pol_lift = (p == 6) ? 1.18 : ((p == 8) ? 1.12 : 1.0);
    return clamp_d(base_vel * hc_drag * stress_drag * pol_lift, 0.25, 3.50);
}

NgCollateralPoolReport ng_collateral_pool_evaluate(const NgRegistry *reg, const NgModelTables *mt,
                                                   int d, int q, int p) {
    NgCollateralPoolReport rep;
    memset(&rep, 0, sizeof(rep));

    const NgDisruptionProfile *dp = &mt->disruptions[d];
    const NgPolicySpec *ps = &mt->policies[p];

    double eco_weights[NG_NUM_ECOSYSTEMS];
    double tier_val[4] = {0.0, 0.0, 0.0, 0.0};
    double total_gross = 0.0;
    double total_eff = 0.0;
    double sum_hc = 0.0;
    double sum_wwr = 0.0;
    double sum_vel = 0.0;

    for (int e = 0; e < NG_NUM_ECOSYSTEMS; ++e) {
        const NgEcoRule *er = &reg->ecosystems[e];
        double gross = 100.0 * er->liquidity_scale;
        eco_weights[e] = gross;
        total_gross += gross;

        int t_idx = er->collateral_tier - 1;
        if (t_idx < 0) t_idx = 0;
        if (t_idx > 3) t_idx = 3;
        tier_val[t_idx] += gross;

        double eff_hc = ng_eco_effective_haircut_bps(er, q, d) + dp->haircut_shock_bps * 0.40;
        eff_hc *= (1.0 - 0.48 * ps->haircut_cap_dampener - 0.24 * ps->collateral_upgrade);
        if (eff_hc < 15.0) eff_hc = 15.0;

        double wwr = ng_collateral_wrong_way_risk_bps(er, &reg->ecosystems[(e + 7) % NG_NUM_ECOSYSTEMS], d);
        double elig = tier_eligibility_limit(er->collateral_tier, q, p);
        if (elig < 0.40) rep.eligibility_breaches++;

        double vel = compute_rehypothecation_chain(er->collateral_tier, eff_hc, d, p);
        double net_pledge = gross * elig * (1.0 - clamp_d((eff_hc + wwr * 0.25) / 10000.0, 0.0, 0.80));

        total_eff += net_pledge;
        sum_hc += eff_hc;
        sum_wwr += wwr;
        sum_vel += vel;
    }

    for (int t = 0; t < 4; ++t) {
        rep.tier_shares[t] = (total_gross > 0.0) ? (tier_val[t] / total_gross) : 0.0;
    }
    rep.weighted_haircut_bps = sum_hc / (double)NG_NUM_ECOSYSTEMS;
    rep.wrong_way_penalty_bps = sum_wwr / (double)NG_NUM_ECOSYSTEMS;
    rep.concentration_penalty_bps = ng_collateral_concentration_penalty(eco_weights);
    rep.rehypothecation_velocity = sum_vel / (double)NG_NUM_ECOSYSTEMS;
    rep.effective_pledge_value = total_eff;
    return rep;
}

int ng_collateral_substitution_pass(const NgRegistry *reg, int q, int p, double *out_gain_bps) {
    double gain = 0.0;
    int swaps = 0;
    double upgrade_factor = (p == 6) ? 0.45 : ((p == 8) ? 0.30 : ((p == 1) ? 0.20 : 0.08));

    for (int e = 0; e < NG_NUM_ECOSYSTEMS; ++e) {
        const NgEcoRule *er = &reg->ecosystems[e];
        if (er->collateral_tier >= 3) {
            double hc_before = ng_eco_effective_haircut_bps(er, q, 2);
            double hc_after = hc_before * (1.0 - upgrade_factor);
            if (hc_after < 50.0) hc_after = 50.0;
            gain += (hc_before - hc_after);
            swaps++;
        }
    }
    if (out_gain_bps) *out_gain_bps = (swaps > 0) ? (gain / (double)swaps) : 0.0;
    return swaps;
}

double ng_collateral_pool_stress_sweep(const NgRegistry *reg, const NgModelTables *mt, int p) {
    double min_pledge = 1e12;
    for (int d = 0; d < NG_NUM_DISRUPTIONS; ++d) {
        for (int q = 0; q < NG_NUM_QUALITIES; q += 4) {
            NgCollateralPoolReport rep = ng_collateral_pool_evaluate(reg, mt, d, q, p);
            if (rep.effective_pledge_value < min_pledge) {
                min_pledge = rep.effective_pledge_value;
            }
        }
    }
    return min_pledge;
}
