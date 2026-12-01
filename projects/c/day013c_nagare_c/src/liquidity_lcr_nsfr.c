#include "liquidity_lcr_nsfr.h"

#include <math.h>
#include <string.h>

static double hqla_weight_for_tier(int tier) {
    switch (tier) {
        case 1: return 1.00;
        case 2: return 0.85;
        case 3: return 0.50;
        default: return 0.15;
    }
}

static double runoff_rate_for_category(NgEcoCategory cat, double shock) {
    double base = 0.25;
    switch (cat) {
        case NG_ECO_TIER_SOVEREIGN: base = 0.08; break;
        case NG_ECO_TIER_MONEY_MKT: base = 0.36; break;
        case NG_ECO_TIER_CAPITAL_MKT: base = 0.28; break;
        case NG_ECO_TIER_DERIVATIVES: base = 0.42; break;
        case NG_ECO_TIER_INFRA_CLEARING: base = 0.14; break;
        case NG_ECO_TIER_BANKING_CREDIT: base = 0.24; break;
        case NG_ECO_TIER_NONBANK_ALT: base = 0.48; break;
        default: base = 0.30; break;
    }
    return base * (1.0 + (1.0 - shock) * 0.85);
}

double ng_lcr_ecosystem(const NgEcoRule *er, const NgDisruptionProfile *dp, const NgQualityRegime *qr,
                        const NgPolicySpec *ps, double *out_nsfr) {
    double gross_assets = 100.0 * er->liquidity_scale;
    double w = hqla_weight_for_tier(er->collateral_tier);
    double hqla = gross_assets * w * qr->tier1_share * (1.0 + 0.24 * ps->collateral_upgrade + 0.18 * ps->buffer_pool_boost);

    double runoff = runoff_rate_for_category(er->category, dp->liquidity_shock);
    double gross_outflow = gross_assets * runoff * (er->tenor_days <= 30 ? 1.15 : 0.72);
    double capped_inflow = fmin(gross_outflow * 0.75, gross_assets * 0.18 * (1.0 + 0.20 * ps->repo_backstop));
    double net_outflow = fmax(gross_outflow * 0.25, gross_outflow - capped_inflow);

    double asf = gross_assets * (0.68 + 0.16 * ps->repo_backstop + 0.12 * ps->buffer_pool_boost);
    double rsf = gross_assets * (0.48 + 0.12 * (double)er->collateral_tier + 0.18 * (1.0 - dp->liquidity_shock));
    if (out_nsfr) *out_nsfr = (rsf > 1e-9) ? (asf / rsf) : 1.5;

    return (net_outflow > 1e-9) ? (hqla / net_outflow) : 2.0;
}

NgLcrNsfrReport ng_lcr_nsfr_evaluate(const NgRegistry *reg, const NgModelTables *mt, int d, int q, int p) {
    NgLcrNsfrReport rep;
    memset(&rep, 0, sizeof(rep));

    const NgDisruptionProfile *dp = &mt->disruptions[d];
    const NgQualityRegime *qr = &mt->qualities[q];
    const NgPolicySpec *ps = &mt->policies[p];

    double sum_lcr = 0.0, sum_nsfr = 0.0;
    for (int e = 0; e < NG_NUM_ECOSYSTEMS; ++e) {
        const NgEcoRule *er = &reg->ecosystems[e];
        double nsfr = 0.0;
        double lcr = ng_lcr_ecosystem(er, dp, qr, ps, &nsfr);
        sum_lcr += lcr;
        sum_nsfr += nsfr;
        if (lcr < 1.0) rep.ecosystems_below_100pct++;

        double gross = 100.0 * er->liquidity_scale;
        if (er->collateral_tier == 1) rep.hqla_level1 += gross;
        else if (er->collateral_tier == 2) rep.hqla_level2a += gross * 0.85;
        else rep.hqla_level2b += gross * 0.50;
        rep.net_cash_outflow_30d += gross * runoff_rate_for_category(er->category, dp->liquidity_shock);
    }

    rep.lcr_ratio = sum_lcr / (double)NG_NUM_ECOSYSTEMS;
    rep.nsfr_ratio = sum_nsfr / (double)NG_NUM_ECOSYSTEMS;
    return rep;
}
