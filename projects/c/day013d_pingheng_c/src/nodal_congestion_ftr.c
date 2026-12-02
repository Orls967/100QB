#include "grid_extensions.h"

#include <math.h>
#include <string.h>

typedef struct {
    int corridor_id;
    double flow_mw;
    double ftr_mw;
    double nodal_spread;
    double rent_usd;
    double payout_usd;
    double virtual_bid_mw;
} FtrCorridor;

static void build_ftr_corridors(const PhRegistry *reg, const PhDisruptionProfile *dp,
                                const PhGridCapRegime *kr, const PhPolicySpec *ps,
                                FtrCorridor corr[PH_NUM_ECOSYSTEMS]) {
    for (int e = 0; e < PH_NUM_ECOSYSTEMS; ++e) {
        const PhEcoRule *er = &reg->ecosystems[e];
        int nxt = (e + 1) % PH_NUM_ECOSYSTEMS;
        double imb = fabs(er->demand_scale - reg->ecosystems[nxt].supply_scale);
        double spread = (12.0 * imb * dp->demand_mult / kr->cap_mult) *
                        (1.0 - 0.38 * ps->nodal_relief);
        if (spread < 0.2) spread = 0.2;

        corr[e].corridor_id = e;
        corr[e].flow_mw = (double)er->base_capacity_mw * 0.44 * kr->cap_mult * dp->line_cap_mult;
        corr[e].ftr_mw = (double)er->base_capacity_mw * 0.40;
        corr[e].nodal_spread = spread;
        corr[e].rent_usd = corr[e].flow_mw * spread * 24.0;
        corr[e].payout_usd = corr[e].ftr_mw * spread * 24.0;
        corr[e].virtual_bid_mw = corr[e].flow_mw * (0.08 + 0.14 * ps->nodal_relief);
    }
}

static void eval_virtual_bidding_convergence(const FtrCorridor corr[PH_NUM_ECOSYSTEMS],
                                             const PhDisruptionProfile *dp,
                                             const PhPolicySpec *ps,
                                             double *out_conv_pct) {
    double da_rt_gap = 0.0;
    double tot_flow = 0.0;
    for (int e = 0; e < PH_NUM_ECOSYSTEMS; ++e) {
        double damp = 1.0 / (1.0 + corr[e].virtual_bid_mw / (corr[e].flow_mw + 1.0));
        da_rt_gap += corr[e].nodal_spread * damp;
        tot_flow += corr[e].nodal_spread;
    }
    double conv = (1.0 - da_rt_gap / (tot_flow + 1.0)) * 100.0 + 55.0 + 18.0 * ps->nodal_relief -
                  12.0 * dp->cyber_noise;
    *out_conv_pct = ph_clamp_f64(conv, 35.0, 99.0);
}

void ph_nodal_congestion_ftr_eval(const PhRegistry *reg, const PhModelTables *mt, int d, int k, int p,
                                  PhNodalFtrResult *out) {
    memset(out, 0, sizeof(*out));
    const PhDisruptionProfile *dp = &mt->disruptions[d];
    const PhGridCapRegime *kr = &mt->caps[k];
    const PhPolicySpec *ps = &mt->policies[p];

    FtrCorridor corr[PH_NUM_ECOSYSTEMS];
    build_ftr_corridors(reg, dp, kr, ps, corr);

    double rent_musd = 0.0;
    double payout_musd = 0.0;
    for (int e = 0; e < PH_NUM_ECOSYSTEMS; ++e) {
        rent_musd += corr[e].rent_usd / 1e6;
        payout_musd += corr[e].payout_usd / 1e6;
    }

    out->congestion_rent_musd = rent_musd;
    out->ftr_payout_musd = payout_musd;
    out->ftr_scale_factor = (payout_musd > 1e-9)
                                ? ph_clamp_f64(rent_musd / payout_musd, 0.50, 1.25) : 1.0;
    eval_virtual_bidding_convergence(corr, dp, ps, &out->virtual_bid_conv_pct);
}
