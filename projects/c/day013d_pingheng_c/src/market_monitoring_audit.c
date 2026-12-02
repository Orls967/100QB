#include "grid_extensions.h"

#include <math.h>
#include <string.h>

void ph_market_monitoring_eval(const PhRegistry *reg, const PhModelTables *mt, int d, int f, int p,
                               PhMarketMonitorResult *out) {
    memset(out, 0, sizeof(*out));
    const PhDisruptionProfile *dp = &mt->disruptions[d];
    const PhFuelRegime *fr = &mt->fuels[f];
    const PhPolicySpec *ps = &mt->policies[p];

    double tot_sup = 0.0;
    double max_sup = 0.0;
    for (int e = 0; e < PH_NUM_ECOSYSTEMS; ++e) {
        const PhEcoRule *er = &reg->ecosystems[e];
        if (er->profile_type == PROFILE_MARKET_OP || er->profile_type == PROFILE_FLEX_LOAD) continue;
        double s = (double)er->base_capacity_mw * er->supply_scale;
        tot_sup += s;
        if (s > max_sup) max_sup = s;
    }

    double hhi = 0.0;
    for (int e = 0; e < PH_NUM_ECOSYSTEMS; ++e) {
        const PhEcoRule *er = &reg->ecosystems[e];
        if (er->profile_type == PROFILE_MARKET_OP || er->profile_type == PROFILE_FLEX_LOAD) continue;
        double share_pct = ((double)er->base_capacity_mw * er->supply_scale / (tot_sup + 1.0)) * 100.0;
        hhi += share_pct * share_pct;
    }

    double tot_dem = tot_sup * 0.78 * dp->demand_mult * (1.0 - 0.14 * ps->dr_peak_shave);
    double rsi = (tot_sup - max_sup) / (tot_dem > 1.0 ? tot_dem : 1.0);
    double lerner = ph_clamp_f64((0.12 + 0.08 * (double)f * 0.25) * (1.0 - 0.40 * ps->contract_hedge -
                                                                     0.25 * ps->nodal_relief) *
                                 (double)fr->fuel_cost_bps / 4200.0 * 0.5,
                                 0.01, 0.65);

    out->hhi_index = hhi;
    out->rsi_min = rsi;
    out->lerner_index = lerner;
    out->pivotal_supplier_flag = (rsi < 1.10) ? 1 : 0;
}
