#include "grid_extensions.h"

#include <math.h>
#include <string.h>

static void sim_p2h_salt_cavern(const PhRegistry *reg, const PhDisruptionProfile *dp,
                                const PhMixRegime *mr, const PhPolicySpec *ps,
                                double *out_h2_kg, double *out_soc_pct) {
    double h2_mw = (double)reg->ecosystems[18].base_capacity_mw * 36.0;
    double cavern_cap_kg = (double)reg->ecosystems[19].base_capacity_mw * 36.0 * 45.0;
    double soc_kg = cavern_cap_kg * 0.42;
    double total_kg = 0.0;

    for (int hr = 0; hr < 24; ++hr) {
        double vre_wave = 0.5 + 0.5 * sin(((double)hr - 6.0) / 12.0 * 3.141592653589793);
        if (vre_wave < 0.0) vre_wave = 0.0;
        double load_f = ph_clamp_f64(((double)mr->vre_share_pct / 100.0) * dp->vre_mult * vre_wave +
                                     0.15 * ps->storage_boost, 0.05, 0.98);
        /* PEM polarization efficiency drops slightly at high current density */
        double eff_kwh_per_kg = 49.5 + 6.5 * load_f;
        double p_mw = h2_mw * load_f;
        double prod_kg = (p_mw * 1000.0) / eff_kwh_per_kg;
        double draw_kg = (hr >= 17 && hr <= 21) ? (cavern_cap_kg * 0.025) : (cavern_cap_kg * 0.008);

        soc_kg = ph_clamp_f64(soc_kg + prod_kg - draw_kg, cavern_cap_kg * 0.10, cavern_cap_kg * 0.96);
        total_kg += prod_kg;
    }

    *out_h2_kg = total_kg / 24.0;
    *out_soc_pct = (cavern_cap_kg > 1.0) ? (soc_kg / cavern_cap_kg * 100.0) : 50.0;
}

static double sim_ev_v2g_depots(const PhRegistry *reg, const PhDisruptionProfile *dp,
                                const PhPolicySpec *ps) {
    double v2g_cap = (double)reg->ecosystems[22].base_capacity_mw * 36.0;
    double depot_cap = (double)reg->ecosystems[59].base_capacity_mw * 36.0;
    double soc = 0.65;
    double dispatched = 0.0;

    for (int hr = 0; hr < 24; ++hr) {
        double avail_frac = (hr >= 18 || hr <= 7) ? 0.82 : 0.35;
        if (hr >= 17 && hr <= 21) {
            double disch = (v2g_cap + depot_cap * 0.4) * avail_frac *
                           (0.25 + 0.35 * ps->dr_peak_shave + 0.25 * ps->storage_boost) * dp->demand_mult;
            double max_out = soc * v2g_cap * 0.5;
            if (disch > max_out) disch = max_out;
            soc -= disch / (v2g_cap * 3.0 + 1.0);
            dispatched += disch;
        } else if (hr >= 1 && hr <= 5) {
            soc = ph_clamp_f64(soc + 0.08, 0.15, 0.92);
        }
    }
    return dispatched / 5.0;
}

static void sim_thermal_chp_heatpumps(const PhRegistry *reg, const PhDisruptionProfile *dp,
                                      const PhPolicySpec *ps,
                                      double *out_dh_mwh, double *out_cop) {
    double dh_cap = (double)reg->ecosystems[48].base_capacity_mw * 36.0;
    double chp_cap = (double)reg->ecosystems[50].base_capacity_mw * 36.0;
    double t_amb = (dp->id == 3) ? 38.0 : 10.0;
    double t_sink = 55.0;
    double carnot = (t_sink + 273.15) / ((t_sink - t_amb) > 8.0 ? (t_sink - t_amb) : 8.0);
    double cop = ph_clamp_f64(carnot * 0.45, 2.0, 4.4);

    *out_dh_mwh = (dh_cap * 0.55 + chp_cap * 0.35) * (1.0 + 0.12 * ps->storage_boost);
    *out_cop = cop;
}

void ph_sector_coupling_eval(const PhRegistry *reg, const PhModelTables *mt, int d, int m, int p,
                             PhSectorCouplingResult *out) {
    memset(out, 0, sizeof(*out));
    const PhDisruptionProfile *dp = &mt->disruptions[d];
    const PhMixRegime *mr = &mt->mixes[m];
    const PhPolicySpec *ps = &mt->policies[p];

    sim_p2h_salt_cavern(reg, dp, mr, ps, &out->h2_produced_kg, &out->h2_cavern_soc_pct);
    out->v2g_dispatched_mwh = sim_ev_v2g_depots(reg, dp, ps);
    sim_thermal_chp_heatpumps(reg, dp, ps, &out->district_heat_served_mwh, &out->heat_pump_cop_avg);

    double ind_dr = (double)reg->ecosystems[26].base_capacity_mw * 36.0;
    double eaf_dr = (double)reg->ecosystems[64].base_capacity_mw * 36.0;
    double alum_dr = (double)reg->ecosystems[65].base_capacity_mw * 36.0;
    out->industrial_dr_curtailed_mwh = (ind_dr * 0.45 + eaf_dr * 0.30 + alum_dr * 0.15) *
                                       (0.12 + 0.42 * ps->dr_peak_shave) * dp->demand_mult;

    double desal = (double)reg->ecosystems[63].base_capacity_mw * 36.0;
    double water = (double)reg->ecosystems[62].base_capacity_mw * 36.0;
    out->desalination_shifted_mwh = (desal + water * 0.5) * (0.25 + 0.35 * ps->dr_peak_shave);

    out->sector_flex_score = ph_clamp_f64(
        (out->h2_cavern_soc_pct / 100.0) * 0.30 +
        (out->heat_pump_cop_avg / 4.4) * 0.25 +
        (0.25 + 0.35 * ps->dr_peak_shave + 0.25 * ps->storage_boost) * 0.45,
        0.0, 1.0);
}
