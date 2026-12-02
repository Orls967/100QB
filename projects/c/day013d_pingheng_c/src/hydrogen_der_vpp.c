#include "grid_extensions.h"

#include <math.h>
#include <string.h>

typedef struct {
    double v_rev;
    double v_act;
    double v_ohm;
    double v_conc;
    double cell_v;
    double stack_eff;
} PemCellPoint;

static void eval_pem_polarization(double current_density_a_cm2, double temp_c, PemCellPoint *out) {
    double t_k = temp_c + 273.15;
    out->v_rev = 1.229 - 0.000846 * (t_k - 298.15);
    out->v_act = 0.048 * log((current_density_a_cm2 > 0.01 ? current_density_a_cm2 : 0.01) / 0.01);
    out->v_ohm = 0.145 * current_density_a_cm2;
    double j_lim = 2.6;
    double ratio = ph_clamp_f64(current_density_a_cm2 / j_lim, 0.0, 0.92);
    out->v_conc = -0.032 * log(1.0 - ratio);
    out->cell_v = out->v_rev + out->v_act + out->v_ohm + out->v_conc;
    out->stack_eff = ph_clamp_f64((1.253 / (out->cell_v > 1.2 ? out->cell_v : 1.2)) * 100.0, 45.0, 86.0);
}

static void sim_vpp_24h_dispatch(const PhRegistry *reg, const PhDisruptionProfile *dp,
                                 const PhPolicySpec *ps, double *out_agg_mw,
                                 double *out_shave_mwh, double *out_self_cons) {
    double rooftop = (double)reg->ecosystems[12].base_capacity_mw * 18.0;
    double home_bat = (double)reg->ecosystems[21].base_capacity_mw * 18.0;
    double ev_v2g = (double)reg->ecosystems[22].base_capacity_mw * 18.0;
    double bems = (double)reg->ecosystems[60].base_capacity_mw * 18.0;

    double agg_mw = (rooftop + home_bat + ev_v2g + bems) * (1.0 - 0.15 * dp->cyber_noise);
    double bat_soc = 0.50;
    double shave_mwh = 0.0;
    double self_sum = 0.0;

    for (int hr = 0; hr < 24; ++hr) {
        double pv = (hr >= 7 && hr <= 17) ? sin((double)(hr - 7) / 10.0 * 3.14159265) : 0.0;
        double load = 0.65 + 0.35 * sin(((double)hr - 8.0) / 24.0 * 6.283185307);
        if (pv > load) {
            bat_soc = ph_clamp_f64(bat_soc + (pv - load) * 0.35, 0.10, 0.95);
            self_sum += load;
        } else {
            double gap = (load - pv) * dp->demand_mult;
            double dis = ph_clamp_f64(gap * (0.4 + 0.4 * ps->storage_boost + 0.2 * ps->dr_peak_shave),
                                      0.0, bat_soc * 0.8);
            bat_soc -= dis * 0.4;
            shave_mwh += dis * agg_mw * 0.25;
            self_sum += pv + dis;
        }
    }

    *out_agg_mw = agg_mw;
    *out_shave_mwh = shave_mwh;
    *out_self_cons = ph_clamp_f64((self_sum / 16.0) * 100.0 + 18.0 * ps->storage_boost, 20.0, 94.0);
}

void ph_hydrogen_der_vpp_eval(const PhRegistry *reg, const PhModelTables *mt,
                              int d, int m, int p, PhHydrogenDerVppResult *out) {
    memset(out, 0, sizeof(*out));
    const PhDisruptionProfile *dp = &mt->disruptions[d];
    const PhMixRegime *mr = &mt->mixes[m];
    const PhPolicySpec *ps = &mt->policies[p];

    sim_vpp_24h_dispatch(reg, dp, ps, &out->vpp_aggregated_mw,
                         &out->vpp_peak_shave_mwh, &out->prosumer_self_cons_pct);

    double vre_frac = (double)mr->vre_share_pct / 100.0;
    double load_factor = ph_clamp_f64(0.35 + 0.55 * vre_frac + 0.15 * ps->storage_boost, 0.2, 0.98);

    PemCellPoint pem;
    eval_pem_polarization(load_factor * 2.1, 68.0, &pem);
    out->pem_efficiency_pct = pem.stack_eff;
    out->pem_stack_degrad_bps = 12.0 + 18.0 * ((double)mr->variability_bps / 3500.0);

    double h2_mwh = (double)reg->ecosystems[18].base_capacity_mw * 36.0 * load_factor;
    double fert_mwh = (double)reg->ecosystems[67].base_capacity_mw * 36.0 * 0.45;
    out->ammonia_output_tons = (h2_mwh + fert_mwh * 0.3) * (pem.stack_eff / 68.0) * 0.11;
}
