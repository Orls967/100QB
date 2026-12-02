#include "grid_extensions.h"

#include <math.h>
#include <string.h>

typedef struct {
    double imbal_mw;
    double ace_mw;
    double price_spread;
    double netted_mw;
} ZoneImbalState;

static void step_imbalance_netting_4zones(ZoneImbalState z[4], double ntc_mw,
                                          double coord_f) {
    double pos_sum = 0.0;
    double neg_sum = 0.0;
    for (int i = 0; i < 4; ++i) {
        if (z[i].imbal_mw > 0.0) pos_sum += z[i].imbal_mw;
        else neg_sum += -z[i].imbal_mw;
    }
    double max_net = (pos_sum < neg_sum) ? pos_sum : neg_sum;
    double allowed = max_net * coord_f;
    if (allowed > ntc_mw) allowed = ntc_mw;
    for (int i = 0; i < 4; ++i) {
        z[i].netted_mw = allowed * 0.25;
        z[i].ace_mw = z[i].imbal_mw * (1.0 - 0.35 * coord_f);
    }
}

double ph_cross_border_balancing_net(const PhRegistry *reg, const PhModelTables *mt, int d, int p) {
    const PhDisruptionProfile *dp = &mt->disruptions[d];
    const PhPolicySpec *ps = &mt->policies[p];

    double ntc_mw = (double)reg->ecosystems[31].base_capacity_mw * 12.0 * dp->line_cap_mult *
                    (1.0 + 0.32 * ps->interconnector_coord);
    double coord_f = 0.40 + 0.58 * ps->interconnector_coord;
    double sum_net = 0.0;

    for (int hr = 0; hr < 24; ++hr) {
        ZoneImbalState z[4];
        for (int i = 0; i < 4; ++i) {
            double ph = ((double)hr + (double)i * 3.5) / 24.0 * 6.283185307;
            z[i].imbal_mw = 420.0 * sin(ph) * dp->demand_mult * ((i % 2 == 0) ? 1.0 : -0.9);
            z[i].price_spread = 15.0 + fabs(z[i].imbal_mw) * 0.04;
            z[i].netted_mw = 0.0;
            z[i].ace_mw = z[i].imbal_mw;
        }
        step_imbalance_netting_4zones(z, ntc_mw, coord_f);
        for (int i = 0; i < 4; ++i) sum_net += z[i].netted_mw;
    }
    return sum_net;
}
