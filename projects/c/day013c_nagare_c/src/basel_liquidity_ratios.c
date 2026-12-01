#include "basel_liquidity_ratios.h"

#include <math.h>
#include <string.h>

static double clamp_bl(double v, double lo, double hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

double ng_basel_asf_factor(const NgEcoRule *er, const NgPolicySpec *ps) {
    double base = 0.50;
    switch (er->category) {
        case NG_ECO_TIER_SOVEREIGN: base = 0.90; break;
        case NG_ECO_TIER_BANKING_CREDIT: base = 0.78; break;
        case NG_ECO_TIER_INFRA_CLEARING: base = 0.85; break;
        case NG_ECO_TIER_MONEY_MKT: base = 0.52; break;
        case NG_ECO_TIER_CAPITAL_MKT: base = 0.68; break;
        case NG_ECO_TIER_DERIVATIVES: base = 0.55; break;
        default: base = 0.44; break;
    }
    if (er->tenor_days >= 365) base += 0.08;
    else if (er->tenor_days <= 7) base -= 0.06;
    base += 0.10 * ps->repo_backstop + 0.08 * ps->buffer_pool_boost;
    return clamp_bl(base, 0.20, 1.00);
}

double ng_basel_rsf_factor(const NgEcoRule *er, const NgDisruptionProfile *dp) {
    double base = 0.50;
    switch (er->collateral_tier) {
        case 1: base = 0.05; break;
        case 2: base = 0.15; break;
        case 3: base = 0.50; break;
        default: base = 0.85; break;
    }
    if (er->tenor_days >= 365) base += 0.12;
    base += (1.0 - dp->liquidity_shock) * 0.15;
    return clamp_bl(base, 0.05, 1.00);
}

static double eco_runoff_rate(const NgEcoRule *er, const NgDisruptionProfile *dp, const NgFundingRegime *fr) {
    double base = 0.25;
    if (er->category == NG_ECO_TIER_SOVEREIGN) base = 0.05;
    else if (er->category == NG_ECO_TIER_INFRA_CLEARING) base = 0.10;
    else if (er->category == NG_ECO_TIER_BANKING_CREDIT) base = 0.22;
    else if (er->category == NG_ECO_TIER_MONEY_MKT) base = 0.35;
    else if (er->category == NG_ECO_TIER_DERIVATIVES) base = 0.40;
    else if (er->category == NG_ECO_TIER_CAPITAL_MKT) base = 0.30;
    else base = 0.48;

    double stress = 1.0 + (1.0 - dp->liquidity_shock) * 0.80 + (fr->spread_bps / 5000.0);
    return clamp_bl(base * stress, 0.03, 0.95);
}

static double eco_inflow_rate(const NgEcoRule *er, const NgDisruptionProfile *dp, const NgPolicySpec *ps) {
    double base = 0.18 + 0.12 * er->netting_affinity;
    double shock = dp->liquidity_shock;
    double lift = 0.15 * ps->repo_backstop + 0.10 * ps->fx_swap_bridge;
    return clamp_bl(base * shock + lift, 0.04, 0.65);
}

static void apply_basel_hqla_caps(double l1, double l2a, double l2b,
                                  double *out_l2b_cut, double *out_l2_cut, double *out_total) {
    double total_pre = l1 + l2a + l2b;
    double max_l2b = (total_pre > 0.0) ? (l1 * (15.0 / 85.0)) : 0.0;
    double l2b_cut = (l2b > max_l2b) ? (l2b - max_l2b) : 0.0;
    double l2b_after = l2b - l2b_cut;

    double max_l2 = l1 * (40.0 / 60.0);
    double l2_sum = l2a + l2b_after;
    double l2_cut = (l2_sum > max_l2) ? (l2_sum - max_l2) : 0.0;
    double total = l1 + l2_sum - l2_cut;

    *out_l2b_cut = l2b_cut;
    *out_l2_cut = l2_cut;
    *out_total = total;
}

static double compute_leverage_exposure_addon(const NgEcoRule *er, const NgDisruptionProfile *dp) {
    double pfe = (er->category == NG_ECO_TIER_DERIVATIVES) ? 0.15 : 0.04;
    double sft = (er->id <= 1 || er->id == 39) ? 0.08 : 0.02;
    return (1.0 + pfe + sft) * (1.0 + (1.0 - dp->liquidity_shock) * 0.20);
}

NgBaselLiquidityReport ng_basel_liquidity_evaluate(const NgRegistry *reg, const NgModelTables *mt,
                                                   int d, int q, int f, int p) {
    NgBaselLiquidityReport rep;
    memset(&rep, 0, sizeof(rep));

    const NgDisruptionProfile *dp = &mt->disruptions[d];
    const NgQualityRegime *qr = &mt->qualities[q];
    const NgFundingRegime *fr = &mt->fundings[f];
    const NgPolicySpec *ps = &mt->policies[p];

    double total_asf = 0.0;
    double total_rsf = 0.0;
    double total_tier1_cap = 0.0;
    double total_lev_exp = 0.0;

    for (int e = 0; e < NG_NUM_ECOSYSTEMS; ++e) {
        const NgEcoRule *er = &reg->ecosystems[e];
        double bal = 100.0 * er->liquidity_scale;
        double q_adj = qr->tier1_share;

        if (er->collateral_tier == 1) {
            rep.l1_unadjusted += bal * (0.85 + 0.15 * q_adj);
        } else if (er->collateral_tier == 2) {
            rep.l2a_adjusted += bal * 0.85 * q_adj;
        } else if (er->collateral_tier == 3) {
            rep.l2b_adjusted += bal * 0.50 * q_adj;
        }

        double out_r = eco_runoff_rate(er, dp, fr);
        double in_r = eco_inflow_rate(er, dp, ps);
        double eco_out = bal * out_r;
        double eco_in = bal * in_r;
        rep.gross_outflows += eco_out;
        rep.gross_inflows += eco_in;

        double eco_hqla = (er->collateral_tier == 1) ? bal : ((er->collateral_tier == 2) ? bal * 0.85 : bal * 0.35);
        double eco_net = fmax(eco_out * 0.25, eco_out - fmin(eco_in, eco_out * 0.75));
        if (eco_net > 1e-9 && (eco_hqla / eco_net) >= 1.0) rep.lcr_compliant_count++;

        double asf = bal * ng_basel_asf_factor(er, ps);
        double rsf = bal * ng_basel_rsf_factor(er, dp);
        total_asf += asf;
        total_rsf += rsf;
        if (rsf > 1e-9 && (asf / rsf) >= 1.0) rep.nsfr_compliant_count++;

        total_tier1_cap += bal * (0.065 + 0.015 * ps->buffer_pool_boost);
        total_lev_exp += bal * compute_leverage_exposure_addon(er, dp);
    }

    apply_basel_hqla_caps(rep.l1_unadjusted, rep.l2a_adjusted, rep.l2b_adjusted,
                          &rep.l2b_cap_haircut, &rep.l2_total_cap_haircut, &rep.total_hqla_capped);

    rep.capped_inflows = fmin(rep.gross_inflows, rep.gross_outflows * 0.75);
    rep.net_outflows = fmax(rep.gross_outflows * 0.25, rep.gross_outflows - rep.capped_inflows);
    rep.basel_lcr = (rep.net_outflows > 1e-9) ? (rep.total_hqla_capped / rep.net_outflows) : 2.0;
    rep.basel_nsfr = (total_rsf > 1e-9) ? (total_asf / total_rsf) : 2.0;
    rep.leverage_ratio_pct = (total_lev_exp > 1e-9) ? (total_tier1_cap / total_lev_exp) * 100.0 : 0.0;
    return rep;
}

int ng_basel_category_breakdown(const NgRegistry *reg, const NgModelTables *mt, int d, int q, int p,
                                double out_cat_lcr[7], double out_cat_nsfr[7]) {
    const NgDisruptionProfile *dp = &mt->disruptions[d];
    const NgQualityRegime *qr = &mt->qualities[q];
    const NgPolicySpec *ps = &mt->policies[p];

    double hqla_c[7] = {0}, out_c[7] = {0}, asf_c[7] = {0}, rsf_c[7] = {0};
    for (int e = 0; e < NG_NUM_ECOSYSTEMS; ++e) {
        const NgEcoRule *er = &reg->ecosystems[e];
        int c = (int)er->category;
        if (c < 0 || c >= 7) continue;
        double bal = 100.0 * er->liquidity_scale;
        double w = (er->collateral_tier == 1) ? 1.0 : ((er->collateral_tier == 2) ? 0.85 : 0.40);
        hqla_c[c] += bal * w * qr->tier1_share;
        out_c[c] += bal * (0.20 + (1.0 - dp->liquidity_shock) * 0.35);
        asf_c[c] += bal * ng_basel_asf_factor(er, ps);
        rsf_c[c] += bal * ng_basel_rsf_factor(er, dp);
    }
    int compliant = 0;
    for (int c = 0; c < 7; ++c) {
        out_cat_lcr[c] = (out_c[c] > 1e-9) ? (hqla_c[c] / out_c[c]) : 1.0;
        out_cat_nsfr[c] = (rsf_c[c] > 1e-9) ? (asf_c[c] / rsf_c[c]) : 1.0;
        if (out_cat_lcr[c] >= 1.0 && out_cat_nsfr[c] >= 1.0) compliant++;
    }
    return compliant;
}
