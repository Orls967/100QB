#include "market_microstructure.h"

#include <math.h>
#include <string.h>

NgMicrostructureReport ng_market_microstructure_eval(const NgRegistry *reg, const NgModelTables *mt,
                                                     int d, int q, int p) {
    NgMicrostructureReport rep;
    memset(&rep, 0, sizeof(rep));

    const NgDisruptionProfile *dp = &mt->disruptions[d];
    const NgQualityRegime *qr = &mt->qualities[q];
    const NgPolicySpec *ps = &mt->policies[p];

    double sum_ba = 0.0, sum_kl = 0.0, sum_dp = 0.0, sum_mm = 0.0;
    for (int e = 0; e < NG_NUM_ECOSYSTEMS; ++e) {
        const NgEcoRule *er = &reg->ecosystems[e];
        double ba = (4.0 + er->base_haircut_bps * 0.04) * (1.0 + (1.0 - dp->liquidity_shock) * 2.2)
                  * (1.0 - 0.30 * ps->repo_backstop);
        double depth = fmax(0.15, (1.0 - (1.0 - dp->liquidity_shock) * 0.75) * qr->tier1_share
                                  + 0.18 * ps->collateral_upgrade);
        double kyle = (ba / 100.0) / (depth + 0.1);
        double mm_util = fmin(1.0, (0.45 + (1.0 - dp->liquidity_shock) * 0.65) * (1.0 - 0.25 * ps->buffer_pool_boost));

        sum_ba += ba;
        sum_kl += kyle;
        sum_dp += depth;
        sum_mm += mm_util;
    }

    rep.mean_bid_ask_bps = sum_ba / (double)NG_NUM_ECOSYSTEMS;
    rep.kyle_lambda_impact = sum_kl / (double)NG_NUM_ECOSYSTEMS;
    rep.order_book_depth_ratio = sum_dp / (double)NG_NUM_ECOSYSTEMS;
    rep.market_maker_inventory_util = sum_mm / (double)NG_NUM_ECOSYSTEMS;
    return rep;
}
