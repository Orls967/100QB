#include "grid_extensions.h"
#include "rng.h"

#include <math.h>
#include <string.h>

typedef struct {
    double ghi_wm2;
    double dni_wm2;
    double dhi_wm2;
    double cell_temp_c;
    double pv_cf_utility;
    double pv_cf_rooftop;
    double pv_cf_floating;
} SolarIrradianceSample;

typedef struct {
    double hub_wind_ms;
    double wake_wind_ms;
    double onshore_cf;
    double offshore_cf;
    int storm_cutout_active;
} WindTurbineSample;

typedef struct {
    double tide_velocity_ms;
    double wave_height_m;
    double wave_period_s;
    double tidal_cf;
    double wave_cf;
} MarineSample;

double ph_renewable_weibull_power(double wind_ms, double cut_in, double rated, double cut_out) {
    if (wind_ms < cut_in || wind_ms >= cut_out) return 0.0;
    if (wind_ms >= rated) return 1.0;
    double x = (wind_ms - cut_in) / (rated - cut_in);
    return x * x * x;
}

static void eval_solar_perez_step(double hour_of_day, double ambient_c, double cloud_idx,
                                  const PhDisruptionProfile *dp, SolarIrradianceSample *out) {
    double elev_rad = 0.0;
    if (hour_of_day > 5.5 && hour_of_day < 18.5) {
        elev_rad = sin((hour_of_day - 5.5) / 13.0 * 3.141592653589793) * 1.18;
    }
    double sin_el = sin(elev_rad);
    if (sin_el <= 0.02) {
        memset(out, 0, sizeof(*out));
        out->cell_temp_c = ambient_c;
        return;
    }

    double air_mass = 1.0 / (sin_el + 0.50572 * pow(elev_rad * 57.29578 + 6.07995, -1.6364));
    double tau_b = 0.72 * exp(-0.11 * air_mass) * cloud_idx * dp->vre_mult;
    double dni = 1361.0 * tau_b;
    double dhi = 1361.0 * (0.271 - 0.294 * tau_b) * sin_el;
    if (dhi < 0.0) dhi = 0.0;
    double ghi = dni * sin_el + dhi;

    /* NOCT thermal derating */
    double t_cell_util = ambient_c + (45.0 - 20.0) / 800.0 * ghi;
    double t_cell_roof = ambient_c + (48.0 - 20.0) / 800.0 * ghi;
    double t_cell_float = ambient_c - 3.5 + (38.0 - 20.0) / 800.0 * ghi;

    double derate_u = ph_clamp_f64(1.0 - 0.0042 * (t_cell_util - 25.0), 0.70, 1.08);
    double derate_r = ph_clamp_f64(1.0 - 0.0045 * (t_cell_roof - 25.0), 0.68, 1.08);
    double derate_f = ph_clamp_f64(1.0 - 0.0038 * (t_cell_float - 25.0), 0.75, 1.10);

    out->ghi_wm2 = ghi;
    out->dni_wm2 = dni;
    out->dhi_wm2 = dhi;
    out->cell_temp_c = t_cell_util;
    out->pv_cf_utility = ph_clamp_f64((ghi / 1000.0) * derate_u, 0.0, 1.0);
    out->pv_cf_rooftop = ph_clamp_f64((ghi / 1000.0) * derate_r * 0.94, 0.0, 1.0);
    out->pv_cf_floating = ph_clamp_f64((ghi / 1000.0) * derate_f * 1.04, 0.0, 1.0);
}

static void eval_wind_jensen_wake(double raw_wind_ms, int prev_cutout, const PhDisruptionProfile *dp,
                                  WindTurbineSample *out) {
    double storm_boost = (dp->id == 4) ? 1.85 : 1.0;
    double hub_w = raw_wind_ms * storm_boost;

    /* Storm high-wind hysteresis cut-out (cut out >= 25 m/s, re-cut-in <= 21 m/s) */
    int cutout = prev_cutout;
    if (hub_w >= 25.0) cutout = 1;
    else if (prev_cutout && hub_w <= 21.0) cutout = 0;

    /* Jensen wake deficit for multi-row offshore array */
    double ct = (hub_w > 4.0 && hub_w < 25.0) ? 0.78 : 0.0;
    double wake_k = 0.04;
    double x_over_d = 7.0;
    double denom = (1.0 + 2.0 * wake_k * x_over_d);
    double deficit = (1.0 - sqrt(1.0 - ct)) / (denom * denom);
    double wake_w = hub_w * (1.0 - deficit * 0.65);

    out->hub_wind_ms = hub_w;
    out->wake_wind_ms = wake_w;
    out->storm_cutout_active = cutout;
    if (cutout) {
        out->onshore_cf = 0.0;
        out->offshore_cf = 0.0;
    } else {
        out->onshore_cf = ph_renewable_weibull_power(hub_w * 0.88, 3.0, 12.0, 25.0);
        out->offshore_cf = ph_renewable_weibull_power(wake_w * 1.14, 3.5, 13.0, 26.0);
    }
}

static void eval_marine_harmonics(int step_idx, double wind_ms, const PhDisruptionProfile *dp,
                                  MarineSample *out) {
    double t_hr = (double)step_idx * 0.25;
    /* M2 (12.42h), S2 (12.00h), K1 (23.93h), O1 (25.82h) tidal constituents */
    double w_m2 = 6.283185307179586 / 12.42;
    double w_s2 = 6.283185307179586 / 12.00;
    double w_k1 = 6.283185307179586 / 23.93;
    double w_o1 = 6.283185307179586 / 25.82;

    double vel = 1.65 * sin(w_m2 * t_hr) + 0.55 * sin(w_s2 * t_hr + 0.4) +
                 0.35 * sin(w_k1 * t_hr - 0.3) + 0.25 * sin(w_o1 * t_hr + 0.9);
    double abs_v = fabs(vel);
    double tidal_cf = ph_renewable_weibull_power(abs_v, 0.7, 2.4, 4.5);

    /* Pierson-Moskowitz significant wave height & period proxy */
    double hs = 0.0246 * wind_ms * wind_ms * (dp->id == 4 ? 1.45 : 1.0);
    hs = ph_clamp_f64(hs, 0.3, 9.5);
    double tp = 4.2 * sqrt(hs);
    double wave_kw_m = 0.49 * hs * hs * tp;
    double wave_cf = ph_clamp_f64(wave_kw_m / 65.0, 0.0, 1.0);
    if (hs > 6.5) wave_cf *= 0.25; /* survival mode */

    out->tide_velocity_ms = vel;
    out->wave_height_m = hs;
    out->wave_period_s = tp;
    out->tidal_cf = tidal_cf;
    out->wave_cf = wave_cf;
}

static double eval_hydro_drought_markov(int steps, const PhDisruptionProfile *dp, PhXoshiro256 *rng) {
    /* 3-state Markov chain: 0=Wet, 1=Normal, 2=Drought */
    int state = (dp->id == 2) ? 2 : 1;
    double sum_inflow = 0.0;
    for (int t = 0; t < steps; ++t) {
        double u = ph_rng_uniform01(rng);
        if (state == 0) {
            if (u > 0.85) state = 1;
        } else if (state == 1) {
            if (u < 0.10) state = 0;
            else if (u > (dp->id == 2 ? 0.65 : 0.92)) state = 2;
        } else {
            if (u < (dp->id == 2 ? 0.08 : 0.25)) state = 1;
        }
        double mult = (state == 0) ? 1.18 : ((state == 1) ? 1.00 : 0.45);
        sum_inflow += mult;
    }
    return (sum_inflow / (double)steps) * dp->hydro_mult;
}

void ph_renewable_eval(const PhRegistry *reg, const PhModelTables *mt, int d, int m, uint64_t seed,
                       PhRenewableStats *out) {
    memset(out, 0, sizeof(*out));
    const PhDisruptionProfile *dp = &mt->disruptions[d];
    const PhMixRegime *mr = &mt->mixes[m];

    PhXoshiro256 rng;
    ph_rng_seed(&rng, seed ^ ((uint64_t)d << 16) ^ (uint64_t)m);

    double sol_sum = 0.0, wind_sum = 0.0, mar_sum = 0.0;
    double err_sum = 0.0, max_ramp = 0.0;
    double prev_net = 0.0;
    double err_m2 = 0.0, err_mean = 0.0;
    double ar_cloud = 0.85;
    double ar_wind = 7.5;
    int prev_cutout = 0;

    double ambient_c = (d == 3) ? 39.5 : 23.0;
    const int steps = 288;

    for (int t = 0; t < steps; ++t) {
        double hr = (double)(t % 96) / 4.0;
        ar_cloud = 0.78 * ar_cloud + 0.22 * (0.72 + 0.28 * ph_rng_uniform01(&rng));
        ar_cloud = ph_clamp_f64(ar_cloud, 0.15, 1.05);

        SolarIrradianceSample sol;
        eval_solar_perez_step(hr, ambient_c + 4.0 * sin((hr - 9.0) / 12.0 * 3.14159265), ar_cloud, dp, &sol);

        double u = ph_rng_uniform01(&rng);
        if (u < 1e-4) u = 1e-4;
        double w_target = 8.4 * pow(-log(u), 1.0 / 2.1) * (0.7 + 0.3 * dp->vre_mult);
        ar_wind = 0.70 * ar_wind + 0.30 * w_target;

        WindTurbineSample wnd;
        eval_wind_jensen_wake(ar_wind, prev_cutout, dp, &wnd);
        prev_cutout = wnd.storm_cutout_active;

        MarineSample mar;
        eval_marine_harmonics(t, ar_wind, dp, &mar);

        double sol_cf = (sol.pv_cf_utility * 0.50 + sol.pv_cf_rooftop * 0.30 + sol.pv_cf_floating * 0.20);
        double wind_cf = (wnd.onshore_cf * 0.45 + wnd.offshore_cf * 0.55);
        double mar_cf = (mar.tidal_cf * 0.55 + mar.wave_cf * 0.45);

        double net_vre = (sol_cf * 0.45 + wind_cf * 0.45 + mar_cf * 0.10) *
                         ((double)mr->vre_share_pct / 100.0) * 12000.0;
        if (t > 0) {
            double ramp = fabs(net_vre - prev_net);
            if (ramp > max_ramp) max_ramp = ramp;
        }
        prev_net = net_vre;

        double fc_err = ph_rng_normal_approx(&rng) * (0.04 + (double)mr->variability_bps / 50000.0);
        err_sum += fabs(fc_err);
        double delta = fc_err - err_mean;
        err_mean += delta / (double)(t + 1);
        err_m2 += delta * (fc_err - err_mean);

        sol_sum += sol_cf;
        wind_sum += wind_cf;
        mar_sum += mar_cf;
    }

    double hydro_markov = eval_hydro_drought_markov(steps, dp, &rng);
    double hydro_cap = 0.0;
    for (int e = 0; e < PH_NUM_ECOSYSTEMS; ++e) {
        if (reg->ecosystems[e].category == ECO_CAT_HYDRO_GEO) {
            hydro_cap += (double)reg->ecosystems[e].base_capacity_mw;
        }
    }

    out->solar_cf_mean = sol_sum / (double)steps;
    out->wind_cf_mean = wind_sum / (double)steps;
    out->marine_cf_mean = mar_sum / (double)steps;
    out->hydro_inflow_index = hydro_markov * (hydro_cap / 1600.0);
    out->forecast_mape_pct = (err_sum / (double)steps) * 100.0;
    out->net_load_ramp_max_mw = max_ramp;
    out->reserve_sizing_3sigma_mw = 3.0 * sqrt(err_m2 / (double)steps) * 12000.0 *
                                    ((double)mr->vre_share_pct / 100.0);
}
