#include "counterparty_credit.h"

#include <math.h>
#include <string.h>

static double clamp_cc(double v, double lo, double hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static double rating_migration_prob(const NgEcoRule *er, const NgDisruptionProfile *dp, int q) {
    double base = 0.02 + (double)(er->collateral_tier - 1) * 0.045 + (double)q * 0.008;
    double stress = dp->default_mult * (1.0 + (1.0 - dp->liquidity_shock) * 0.8);
    return clamp_cc(base * stress, 0.01, 0.85);
}

static double credit_line_cut_rate(double mig_prob, const NgPolicySpec *ps) {
    double raw = mig_prob * 0.65 * (1.0 - 0.35 * ps->repo_backstop - 0.20 * ps->fx_swap_bridge);
    return clamp_cc(raw, 0.0, 0.75);
}

NgCounterpartyCreditReport ng_counterparty_credit_eval(const NgRegistry *reg, const NgModelTables *mt,
                                                       int d, int q, int p) {
    NgCounterpartyCreditReport rep;
    memset(&rep, 0, sizeof(rep));

    const NgDisruptionProfile *dp = &mt->disruptions[d];
    const NgPolicySpec *ps = &mt->policies[p];

    double sum_pd = 0.0, sum_mig = 0.0, sum_cut = 0.0, sum_el = 0.0;
    for (int e = 0; e < NG_NUM_ECOSYSTEMS; ++e) {
        const NgEcoRule *er = &reg->ecosystems[e];
        double pd_bps = er->default_loss_bps * dp->default_mult * (1.0 + 0.04 * (double)q);
        double mig = rating_migration_prob(er, dp, q);
        double cut = credit_line_cut_rate(mig, ps);
        double lgd = 0.45 + 0.08 * (double)er->collateral_tier;
        if (lgd > 0.85) lgd = 0.85;
        double el = (pd_bps / 10000.0) * lgd * (1.0 - 0.30 * ps->buffer_pool_boost);

        if (pd_bps > 350.0) rep.high_risk_ecos++;
        sum_pd += pd_bps;
        sum_mig += mig * 100.0;
        sum_cut += cut * 100.0;
        sum_el += el;
    }

    rep.mean_pd_bps = sum_pd / (double)NG_NUM_ECOSYSTEMS;
    rep.downgrade_migration_pct = sum_mig / (double)NG_NUM_ECOSYSTEMS;
    rep.credit_line_withdrawal_pct = sum_cut / (double)NG_NUM_ECOSYSTEMS;
    rep.expected_loss_rate = sum_el / (double)NG_NUM_ECOSYSTEMS;
    return rep;
}
