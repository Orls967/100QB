#include "funding_liquidity_risk.h"

#include <math.h>
#include <string.h>

NgFundingRiskReport ng_funding_liquidity_risk_eval(const NgRegistry *reg, const NgModelTables *mt,
                                                   int d, int f, int p) {
    NgFundingRiskReport rep;
    memset(&rep, 0, sizeof(rep));

    const NgDisruptionProfile *dp = &mt->disruptions[d];
    const NgFundingRegime *fr = &mt->fundings[f];
    const NgPolicySpec *ps = &mt->policies[p];

    double sum_cliff = 0.0, sum_dep = 0.0, sum_dw = 0.0, sum_gap = 0.0;
    for (int e = 0; e < NG_NUM_ECOSYSTEMS; ++e) {
        const NgEcoRule *er = &reg->ecosystems[e];
        double cliff = (er->tenor_days <= 30 ? 0.32 : 0.14) * (1.0 - dp->liquidity_shock + fr->spread_bps / 3500.0);
        cliff *= (1.0 - 0.38 * ps->repo_backstop);
        double dep_out = (d == 7 ? 0.28 : 0.06) * (1.0 - 0.25 * ps->buffer_pool_boost);
        double dw = fmax(0.0, (cliff + dep_out) * 0.65 * (0.25 + 0.75 * ps->repo_backstop));
        double gap = fmax(0.0, cliff + dep_out - dw);

        sum_cliff += cliff * 100.0;
        sum_dep += dep_out * 100.0;
        sum_dw += dw;
        sum_gap += gap;
    }

    rep.wholesale_rollover_cliff_pct = sum_cliff / (double)NG_NUM_ECOSYSTEMS;
    rep.deposit_outflow_pct = sum_dep / (double)NG_NUM_ECOSYSTEMS;
    rep.discount_window_draw = sum_dw / (double)NG_NUM_ECOSYSTEMS;
    rep.funding_gap_ratio = sum_gap / (double)NG_NUM_ECOSYSTEMS;
    return rep;
}
