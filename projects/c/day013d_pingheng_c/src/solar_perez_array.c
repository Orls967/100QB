#include "grid_extensions.h"

#include <math.h>
#include <string.h>

typedef struct {
    int eco_id;
    double tilt_deg;
    double inv_dc_ac;
    double temp_coeff;
    double albedo;
    double mwh_out;
    double clipped_mwh;
} PvArraySpec;

static void eval_pv_array_24h(PvArraySpec *arr, double cap_mw, double vre_mult,
                              double t_amb_base, double curt_frac) {
    double sum_mwh = 0.0;
    double sum_clip = 0.0;
    for (int hr = 0; hr < 24; ++hr) {
        if (hr < 6 || hr > 18) continue;
        double el = sin((double)(hr - 6) / 12.0 * 3.14159265) * 1.15;
        double sin_el = sin(el);
        double am = 1.0 / (sin_el + 0.50572 * pow(el * 57.29578 + 6.07995, -1.6364));
        double tau_b = 0.72 * exp(-0.11 * am) * vre_mult;
        double dni = 1361.0 * tau_b;
        double dhi = 1361.0 * (0.271 - 0.294 * tau_b) * sin_el;
        if (dhi < 0.0) dhi = 0.0;
        double ghi = dni * sin_el + dhi;

        double tilt_rad = arr->tilt_deg * 0.01745329;
        double poa = dni * sin(el + tilt_rad * 0.4) + dhi * (1.0 + cos(tilt_rad)) * 0.5 +
                     ghi * arr->albedo * (1.0 - cos(tilt_rad)) * 0.5;
        double t_cell = t_amb_base + (45.0 - 20.0) / 800.0 * poa;
        double derate = ph_clamp_f64(1.0 + arr->temp_coeff * (t_cell - 25.0), 0.70, 1.08);
        double dc_mw = cap_mw * (poa / 1000.0) * derate;
        double ac_mw = dc_mw / arr->inv_dc_ac;
        if (ac_mw > cap_mw) {
            sum_clip += (ac_mw - cap_mw);
            ac_mw = cap_mw;
        }
        sum_mwh += ac_mw * (1.0 - curt_frac);
    }
    arr->mwh_out = sum_mwh;
    arr->clipped_mwh = sum_clip;
}

double ph_solar_perez_array_eval(const PhRegistry *reg, const PhModelTables *mt, int d, int m) {
    const PhDisruptionProfile *dp = &mt->disruptions[d];
    const PhMixRegime *mr = &mt->mixes[m];
    double t_amb = (d == 3) ? 39.0 : 22.0;
    double curt = ph_clamp_f64((double)mr->variability_bps / 15000.0, 0.01, 0.30);

    PvArraySpec specs[3] = {
        {11, 28.0, 1.25, -0.0040, 0.22, 0.0, 0.0},
        {12, 22.0, 1.15, -0.0044, 0.18, 0.0, 0.0},
        {13, 15.0, 1.20, -0.0035, 0.08, 0.0, 0.0}
    };

    double tot = 0.0;
    for (int i = 0; i < 3; ++i) {
        double cap = (double)reg->ecosystems[specs[i].eco_id].base_capacity_mw * 36.0;
        double t_loc = (specs[i].eco_id == 13) ? (t_amb - 4.0) : t_amb;
        eval_pv_array_24h(&specs[i], cap, dp->vre_mult, t_loc, curt);
        tot += specs[i].mwh_out;
    }
    return tot;
}
