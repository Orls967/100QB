#include "grid_extensions.h"

#include <math.h>
#include <string.h>

typedef struct {
    double freq_hz;
    double df_dt;
    double ace_mw;
    double integral_ace;
    double fcr_mw;
    double afrr_mw;
    double mfrr_mw;
    double gfm_vsm_mw;
    double syn_cond_mw;
} AreaFreqState;

static void compute_area_resources(const PhRegistry *reg, const PhMixRegime *mr,
                                   const PhPolicySpec *ps, double *out_h_eff,
                                   double *out_fcr_cap, double *out_afrr_cap,
                                   double *out_mfrr_cap, double *out_gfm_cap) {
    double sum_inertia = 0.0;
    double fcr = 0.0, afrr = 0.0, mfrr = 0.0, gfm = 0.0;
    for (int e = 0; e < PH_NUM_ECOSYSTEMS; ++e) {
        const PhEcoRule *er = &reg->ecosystems[e];
        sum_inertia += (double)er->freq_inertia_bps / 10000.0;
        if (er->category == ECO_CAT_STORAGE || e == 37) {
            fcr += (double)er->base_capacity_mw * 0.25;
        }
        if (er->category == ECO_CAT_HYDRO_GEO || e == 1) {
            afrr += (double)er->base_capacity_mw * 0.35;
        }
        if (e == 2 || e == 26 || e == 27) {
            mfrr += (double)er->base_capacity_mw * 0.45;
        }
        if (e == 20 || e == 23) {
            gfm += (double)er->base_capacity_mw * 0.30 * (1.0 + 0.50 * ps->storage_boost);
        }
    }
    double vre_frac = (double)mr->vre_share_pct / 100.0;
    double h_eff = (sum_inertia / (double)PH_NUM_ECOSYSTEMS) * 7.5 * (1.0 - 0.45 * vre_frac) +
                   1.8 * ps->storage_boost + 1.2 * ps->reserve_margin;
    if (h_eff < 1.5) h_eff = 1.5;

    *out_h_eff = h_eff;
    *out_fcr_cap = fcr * (1.0 + 0.35 * ps->storage_boost);
    *out_afrr_cap = afrr * (1.0 + 0.20 * ps->interconnector_coord);
    *out_mfrr_cap = mfrr * (1.0 + 0.25 * ps->reserve_margin);
    *out_gfm_cap = gfm;
}

static void step_fcr_droop_with_deadband(double df, double deadband_hz, double fcr_cap,
                                         double droop_pct, double *out_fcr) {
    double abs_df = fabs(df);
    if (abs_df <= deadband_hz) {
        *out_fcr = 0.0;
        return;
    }
    double eff_df = (df > 0.0) ? (df - deadband_hz) : (df + deadband_hz);
    double gain = fcr_cap / (50.0 * (droop_pct / 100.0));
    *out_fcr = ph_clamp_f64(-eff_df * gain, -fcr_cap, fcr_cap);
}

static void step_agc_tie_line_pi(AreaFreqState *st, double tie_dev_mw, double bias_b,
                                 double kp, double ki, double afrr_cap, double dt) {
    st->ace_mw = tie_dev_mw + bias_b * (st->freq_hz - 50.0);
    double next_int = st->integral_ace + st->ace_mw * dt;
    double raw = -kp * st->ace_mw - ki * next_int;
    if (raw > afrr_cap) {
        st->afrr_mw = afrr_cap;
    } else if (raw < -afrr_cap) {
        st->afrr_mw = -afrr_cap;
    } else {
        st->afrr_mw = raw;
        st->integral_ace = next_int; /* anti-windup conditional integration */
    }
}

static void step_gfm_virtual_synchronous(AreaFreqState *st, double gfm_cap, double dt) {
    double rocof = st->df_dt;
    double vsm_inertia = -rocof * (gfm_cap * 0.45);
    double vsm_droop = -(st->freq_hz - 50.0) * (gfm_cap * 0.35);
    double target = ph_clamp_f64(vsm_inertia + vsm_droop, -gfm_cap, gfm_cap);
    st->gfm_vsm_mw += (target - st->gfm_vsm_mw) * ph_clamp_f64(dt / 0.25, 0.0, 1.0);
}

void ph_ancillary_frequency_sim(const PhRegistry *reg, const PhModelTables *mt,
                                int d, int m, int p, double step_disturbance_mw,
                                PhAncillaryFreqResult *out) {
    memset(out, 0, sizeof(*out));
    const PhDisruptionProfile *dp = &mt->disruptions[d];
    const PhMixRegime *mr = &mt->mixes[m];
    const PhPolicySpec *ps = &mt->policies[p];

    double h_eff = 0.0, fcr_cap = 0.0, afrr_cap = 0.0, mfrr_cap = 0.0, gfm_cap = 0.0;
    compute_area_resources(reg, mr, ps, &h_eff, &fcr_cap, &afrr_cap, &mfrr_cap, &gfm_cap);

    AreaFreqState area1, area2;
    memset(&area1, 0, sizeof(area1));
    memset(&area2, 0, sizeof(area2));
    area1.freq_hz = 50.0;
    area2.freq_hz = 50.0;

    const double dt = 0.25;
    const double base_mw = 28000.0;
    const double tie_stiffness = 650.0 * (1.0 + 0.35 * ps->interconnector_coord);
    const double bias_b = 420.0;
    const double kp = 0.35 * (1.0 + 0.25 * ps->interconnector_coord);
    const double ki = 0.045 * (1.0 + 0.30 * ps->reserve_margin);

    double nadir = 50.0, zenith = 50.0;
    double fcr_peak = 0.0, afrr_mwh = 0.0;
    double settle_sec = 300.0;
    int settled = 0;

    double dist = step_disturbance_mw * dp->outage_mult;
    double angle_diff = 0.0;

    for (int step = 0; step < 1200; ++step) {
        double t_sec = (double)step * dt;
        double df1 = area1.freq_hz - 50.0;
        double df2 = area2.freq_hz - 50.0;

        angle_diff += (df1 - df2) * 6.283185307179586 * dt;
        double tie_flow = tie_stiffness * sin(ph_clamp_f64(angle_diff, -1.2, 1.2));

        step_fcr_droop_with_deadband(df1, 0.015, fcr_cap * 0.6, 4.0, &area1.fcr_mw);
        step_fcr_droop_with_deadband(df2, 0.015, fcr_cap * 0.4, 4.0, &area2.fcr_mw);

        step_agc_tie_line_pi(&area1, tie_flow, bias_b, kp, ki, afrr_cap * 0.6, dt);
        step_agc_tie_line_pi(&area2, -tie_flow, bias_b, kp, ki, afrr_cap * 0.4, dt);

        step_gfm_virtual_synchronous(&area1, gfm_cap * 0.6, dt);
        step_gfm_virtual_synchronous(&area2, gfm_cap * 0.4, dt);

        if (t_sec > 45.0) {
            area1.mfrr_mw = ph_clamp_f64(-df1 * 180.0, -mfrr_cap * 0.6, mfrr_cap * 0.6);
            area2.mfrr_mw = ph_clamp_f64(-df2 * 180.0, -mfrr_cap * 0.4, mfrr_cap * 0.4);
        }

        double p1 = area1.fcr_mw + area1.afrr_mw + area1.mfrr_mw + area1.gfm_vsm_mw -
                    tie_flow - dist - 180.0 * df1;
        double p2 = area2.fcr_mw + area2.afrr_mw + area2.mfrr_mw + area2.gfm_vsm_mw +
                    tie_flow - 150.0 * df2;

        area1.df_dt = (p1 / (base_mw * 0.6)) * (50.0 / (2.0 * h_eff));
        area2.df_dt = (p2 / (base_mw * 0.4)) * (50.0 / (2.0 * h_eff));
        area1.freq_hz += area1.df_dt * dt;
        area2.freq_hz += area2.df_dt * dt;

        if (area1.freq_hz < nadir) nadir = area1.freq_hz;
        if (area1.freq_hz > zenith) zenith = area1.freq_hz;
        double tot_fcr = fabs(area1.fcr_mw) + fabs(area2.fcr_mw);
        if (tot_fcr > fcr_peak) fcr_peak = tot_fcr;
        afrr_mwh += (fabs(area1.afrr_mw) + fabs(area2.afrr_mw)) * (dt / 3600.0);

        if (!settled && t_sec > 20.0 && fabs(df1) < 0.025 && fabs(df2) < 0.025) {
            settle_sec = t_sec;
            settled = 1;
        }
    }

    out->fcr_activated_mw = fcr_peak;
    out->afrr_energy_mwh = afrr_mwh;
    out->mfrr_reserve_mw = mfrr_cap;
    out->nadir_hz = ph_clamp_f64(nadir, 47.0, 50.0);
    out->zenith_hz = ph_clamp_f64(zenith, 50.0, 52.0);
    out->steady_state_dev_hz = fabs(area1.freq_hz - 50.0);
    out->settling_time_sec = settle_sec;
    out->agc_compliance_pct = ph_clamp_f64(100.0 - out->steady_state_dev_hz * 180.0 +
                                           4.0 * ps->storage_boost, 45.0, 100.0);
}
