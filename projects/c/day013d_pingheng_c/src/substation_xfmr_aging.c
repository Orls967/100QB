#include "grid_extensions.h"

#include <math.h>
#include <string.h>

void ph_substation_xfmr_aging_eval(const PhRegistry *reg, const PhModelTables *mt, int d, int k,
                                   PhXfmrAgingResult *out) {
    memset(out, 0, sizeof(*out));
    const PhDisruptionProfile *dp = &mt->disruptions[d];
    const PhGridCapRegime *kr = &mt->caps[k];
    (void)reg;

    double t_amb = (d == 3) ? 40.0 : 24.0;
    double k_pu = ph_clamp_f64(dp->demand_mult / kr->cap_mult, 0.45, 1.45);
    double top_oil = t_amb + 38.0 * pow((k_pu * k_pu * 5.0 + 1.0) / 6.0, 0.8);
    double hotspot = top_oil + 22.0 * pow(k_pu, 1.6);

    /* IEEE C57.91 aging acceleration factor F_AA */
    double f_aa = exp(15000.0 / 383.0 - 15000.0 / (hotspot + 273.0));
    double lol_pct = ph_clamp_f64(f_aa * 0.012, 0.0001, 5.0);

    out->top_oil_temp_c = top_oil;
    out->hotspot_temp_c = hotspot;
    out->insulation_lol_pct = lol_pct;
    out->breaker_margin_ka = ph_clamp_f64(42.0 * kr->cap_mult - 8.5 * dp->demand_mult, 8.0, 63.0);
}
