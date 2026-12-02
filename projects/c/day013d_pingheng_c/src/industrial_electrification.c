#include "grid_extensions.h"

#include <math.h>
#include <string.h>

void ph_industrial_electrification_eval(const PhRegistry *reg, const PhModelTables *mt, int d, int m,
                                        int p, PhIndustrialElecResult *out) {
    memset(out, 0, sizeof(*out));
    const PhDisruptionProfile *dp = &mt->disruptions[d];
    const PhMixRegime *mr = &mt->mixes[m];
    const PhPolicySpec *ps = &mt->policies[p];

    double eaf_mw = (double)reg->ecosystems[64].base_capacity_mw * 36.0;
    double smelter_mw = (double)reg->ecosystems[65].base_capacity_mw * 36.0;
    double cement_mw = (double)reg->ecosystems[66].base_capacity_mw * 36.0;
    double fert_mw = (double)reg->ecosystems[67].base_capacity_mw * 36.0;

    out->eaf_flicker_pst = ph_clamp_f64(0.65 + (eaf_mw / 30000.0) * 0.45 * dp->demand_mult *
                                        (1.0 - 0.25 * ps->storage_boost), 0.3, 2.5);
    out->smelter_curtail_mw = smelter_mw * ph_clamp_f64(0.06 + 0.22 * ps->dr_peak_shave, 0.02, 0.35);
    out->cement_fuel_switch_pct = ph_clamp_f64(18.0 + 38.0 * ps->emission_enforce +
                                               (cement_mw > 100.0 ? 4.0 : 0.0), 10.0, 75.0);
    out->ammonia_h2_mwh = fert_mw * 24.0 * (0.35 + 0.45 * ((double)mr->vre_share_pct / 100.0));
}
