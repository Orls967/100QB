#include "grid_extensions.h"

#include <math.h>
#include <string.h>

typedef struct {
    int eco_id;
    double strike_usd;
    double floor_usd;
    double cap_usd;
    double volume_mw;
    double spot_usd;
    double net_payout;
    double collat_req_kusd;
} CfdTranche;

static double eval_cfd_collar_tranches(const PhRegistry *reg, const PhFuelRegime *fr,
                                       const PhContractRule *cr, const PhPolicySpec *ps,
                                       double spot_mult, int hr) {
    CfdTranche tr[6];
    double tot_payout = 0.0;
    const int ecos[6] = {11, 12, 14, 15, 3, 5};
    double pv_shape = (hr >= 7 && hr <= 17) ? sin((double)(hr - 7) / 10.0 * 3.14159265) : 0.05;

    for (int i = 0; i < 6; ++i) {
        int e = ecos[i];
        tr[i].eco_id = e;
        tr[i].strike_usd = 52.0 + (double)i * 3.5;
        tr[i].floor_usd = 18.0;
        tr[i].cap_usd = 95.0;
        double shape = (i < 2) ? pv_shape : 0.85;
        tr[i].volume_mw = (double)reg->ecosystems[e].base_capacity_mw * 6.0 * shape *
                          (0.30 + 0.50 * cr->price_dampener + 0.20 * ps->contract_hedge);
        tr[i].spot_usd = ((double)fr->fuel_cost_bps / 100.0) * spot_mult;

        /* Negative-price suspension rule for CfD */
        if (tr[i].spot_usd < 0.0) {
            tr[i].net_payout = 0.0;
        } else {
            double eff_spot = ph_clamp_f64(tr[i].spot_usd, tr[i].floor_usd, tr[i].cap_usd);
            double diff = tr[i].strike_usd - eff_spot;
            if (diff > 35.0) diff = 35.0;
            if (diff < -35.0) diff = -35.0;
            tr[i].net_payout = diff * tr[i].volume_mw;
        }
        tr[i].collat_req_kusd = fabs(tr[i].net_payout) * 0.15 / 1000.0;
        tot_payout += tr[i].net_payout - tr[i].collat_req_kusd * 0.05;
    }
    return tot_payout / 1000.0;
}

double ph_wholesale_ppa_cfd_clearing(const PhRegistry *reg, const PhModelTables *mt, int d, int f, int c, int p) {
    const PhDisruptionProfile *dp = &mt->disruptions[d];
    const PhFuelRegime *fr = &mt->fuels[f];
    const PhContractRule *cr = &mt->contracts[c];
    const PhPolicySpec *ps = &mt->policies[p];

    double sum = 0.0;
    for (int hr = 0; hr < 24; ++hr) {
        double mult = dp->fuel_mult * (0.80 + 0.35 * sin(((double)hr - 8.0) / 24.0 * 6.283185307));
        sum += eval_cfd_collar_tranches(reg, fr, cr, ps, mult, hr);
    }
    return sum / 24.0;
}
