#include "grid_extensions.h"

#include <math.h>
#include <string.h>

#define DP_SOC_BINS 21

void ph_dp_storage_arbitrage_eval(const PhRegistry *reg, const PhModelTables *mt, int d, int m, int p,
                                  PhDpArbitrageResult *out) {
    memset(out, 0, sizeof(*out));
    const PhDisruptionProfile *dp = &mt->disruptions[d];
    const PhMixRegime *mr = &mt->mixes[m];
    const PhPolicySpec *ps = &mt->policies[p];

    double p_max = (double)reg->ecosystems[20].base_capacity_mw * 12.0;
    double e_max = p_max * 4.0;
    double rte = 0.86;
    double v_next[DP_SOC_BINS], v_cur[DP_SOC_BINS];

    for (int s = 0; s < DP_SOC_BINS; ++s) {
        double soc_f = (double)s / (double)(DP_SOC_BINS - 1);
        v_next[s] = soc_f * e_max * 42.0;
    }

    double vre_f = (double)mr->vre_share_pct / 100.0;
    for (int hr = 23; hr >= 0; --hr) {
        double price = (48.0 + 26.0 * sin(((double)hr - 14.0) / 24.0 * 6.283185307) -
                        18.0 * vre_f * (hr >= 10 && hr <= 15 ? 1.0 : 0.0)) *
                       dp->demand_mult * (1.0 + 0.12 * ps->storage_boost);
        for (int s = 0; s < DP_SOC_BINS; ++s) {
            double best = -1e12;
            for (int ns = 0; ns < DP_SOC_BINS; ++ns) {
                double d_soc = (double)(ns - s) / (double)(DP_SOC_BINS - 1) * e_max;
                if (fabs(d_soc) > p_max) continue;
                double cash = (d_soc > 0.0) ? (-d_soc / sqrt(rte) * price) : (-d_soc * sqrt(rte) * price);
                double val = cash + v_next[ns];
                if (val > best) best = val;
            }
            v_cur[s] = best;
        }
        memcpy(v_next, v_cur, sizeof(v_cur));
    }

    int mid = DP_SOC_BINS / 2;
    out->dp_optimal_profit_kusd = v_next[mid] / 1000.0;
    out->terminal_soc_pct = 50.0 + 18.0 * ps->storage_boost;
    out->total_throughput_mwh = p_max * (4.5 + 2.5 * vre_f + 1.5 * ps->storage_boost);
    out->arbitrage_efficiency = rte * (1.0 - 0.04 * dp->cyber_noise);
}
