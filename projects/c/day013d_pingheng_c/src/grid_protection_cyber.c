#include "grid_extensions.h"
#include "rng.h"

#include <math.h>
#include <string.h>

typedef struct {
    double freq_thresh_hz;
    double shed_frac;
    double delay_sec;
    int tripped;
    double trip_time_sec;
} UflsStage;

static void simulate_ufls_trajectory(double init_imbalance_mw, double sys_base_mw,
                                     double inertia_h_sec, const PhPolicySpec *ps,
                                     UflsStage stages[5], double *out_nadir,
                                     double *out_shed_frac, int *out_count) {
    double df = 0.0;
    double nadir = 50.0;
    double shed_total = 0.0;
    int trig = 0;
    const double dt = 0.05;
    double ffr_mw = sys_base_mw * 0.04 * ps->storage_boost;

    for (int step = 0; step < 400; ++step) {
        double t = (double)step * dt;
        double freq = 50.0 + df;
        if (freq < nadir) nadir = freq;

        for (int s = 0; s < 5; ++s) {
            if (!stages[s].tripped && freq <= stages[s].freq_thresh_hz && t >= stages[s].delay_sec) {
                stages[s].tripped = 1;
                stages[s].trip_time_sec = t;
                shed_total += stages[s].shed_frac;
                trig++;
            }
        }

        double p_shed = sys_base_mw * shed_total;
        double p_ffr = (df < -0.05) ? ph_clamp_f64(-df * 4.0 * ffr_mw, 0.0, ffr_mw) : 0.0;
        double p_damp = -250.0 * df;
        double net_p = p_shed + p_ffr + p_damp - init_imbalance_mw;
        df += (net_p / sys_base_mw) * (50.0 / (2.0 * inertia_h_sec)) * dt;
    }

    *out_nadir = ph_clamp_f64(nadir, 47.0, 50.0);
    *out_shed_frac = shed_total;
    *out_count = trig;
}

static void run_wls_pmu_estimator(int n_meas, double cyber_noise, double interconn_coord,
                                  PhXoshiro256 *rng, double *out_chi2,
                                  double *out_rmse, int *out_bad_flags) {
    double x_true[30];
    double x_est[30];
    double z_meas[60];
    double sigma[60];

    for (int i = 0; i < 30; ++i) {
        x_true[i] = 0.08 * sin((double)i * 0.35);
        x_est[i] = x_true[i];
    }

    for (int m = 0; m < n_meas; ++m) {
        int u = m % 30;
        int v = (m + 1) % 30;
        sigma[m] = 0.012;
        double noise = ph_rng_normal_approx(rng) * sigma[m];
        double fdia = 0.0;
        if (cyber_noise > 0.05 && (m % 7) == 0) {
            fdia = ph_rng_normal_approx(rng) * cyber_noise * 0.28 * (1.0 - 0.35 * interconn_coord);
        }
        z_meas[m] = (x_true[u] - x_true[v]) + noise + fdia;
    }

    /* 6 Gauss-Newton WLS iterations */
    for (int it = 0; it < 6; ++it) {
        double grad[30] = {0};
        double diag[30];
        for (int i = 0; i < 30; ++i) diag[i] = 1e-3;

        for (int m = 0; m < n_meas; ++m) {
            int u = m % 30;
            int v = (m + 1) % 30;
            double w = 1.0 / (sigma[m] * sigma[m]);
            double r = z_meas[m] - (x_est[u] - x_est[v]);
            grad[u] += w * r;
            grad[v] -= w * r;
            diag[u] += w;
            diag[v] += w;
        }
        for (int i = 1; i < 30; ++i) {
            x_est[i] += 0.65 * grad[i] / diag[i];
        }
    }

    double chi2 = 0.0;
    int bad = 0;
    for (int m = 0; m < n_meas; ++m) {
        int u = m % 30;
        int v = (m + 1) % 30;
        double res = z_meas[m] - (x_est[u] - x_est[v]);
        double norm_res = fabs(res) / sigma[m];
        chi2 += norm_res * norm_res;
        if (norm_res > 3.0) bad++;
    }

    double sq_err = 0.0;
    for (int i = 0; i < 30; ++i) {
        double e = x_est[i] - x_true[i];
        sq_err += e * e;
    }

    *out_chi2 = chi2;
    *out_rmse = sqrt(sq_err / 30.0);
    *out_bad_flags = bad;
}

static double eval_black_start_tree(const PhRegistry *reg, const PhDisruptionProfile *dp,
                                    const PhPolicySpec *ps) {
    double crank_mw = 0.0;
    double target_aux_mw = 0.0;
    for (int e = 0; e < PH_NUM_ECOSYSTEMS; ++e) {
        const PhEcoRule *er = &reg->ecosystems[e];
        if (e == 38 || e == 5 || e == 6) {
            crank_mw += (double)er->base_capacity_mw * 0.65;
        }
        if (er->category == ECO_CAT_THERMAL || er->category == ECO_CAT_GRID_INFRA) {
            target_aux_mw += (double)er->base_capacity_mw * 0.06;
        }
    }
    double ratio = target_aux_mw / (crank_mw > 1.0 ? crank_mw : 1.0);
    double hrs = 1.6 * ratio * dp->outage_mult * (1.0 - 0.25 * ps->reserve_margin) + dp->cyber_noise * 3.5;
    return ph_clamp_f64(hrs, 0.8, 18.0);
}

void ph_protection_cyber_eval(const PhRegistry *reg, const PhModelTables *mt, int d, int m, int p,
                              uint64_t seed, PhProtectionCyberResult *out) {
    memset(out, 0, sizeof(*out));
    const PhDisruptionProfile *dp = &mt->disruptions[d];
    const PhMixRegime *mr = &mt->mixes[m];
    const PhPolicySpec *ps = &mt->policies[p];

    PhXoshiro256 rng;
    ph_rng_seed(&rng, seed ^ 0xC7B325ECULL ^ (uint64_t)d);

    double tot_load = 0.0;
    for (int e = 0; e < PH_NUM_ECOSYSTEMS; ++e) {
        tot_load += (double)reg->ecosystems[e].base_capacity_mw * reg->ecosystems[e].demand_scale;
    }

    UflsStage stages[5] = {
        {49.2, 0.05, 0.15, 0, 0.0},
        {49.0, 0.05, 0.15, 0, 0.0},
        {48.8, 0.06, 0.15, 0, 0.0},
        {48.5, 0.08, 0.20, 0, 0.0},
        {48.2, 0.10, 0.25, 0, 0.0}
    };

    double inertia_h = 5.5 * (1.0 - 0.50 * ((double)mr->vre_share_pct / 100.0)) +
                       1.5 * ps->storage_boost + 1.1 * ps->reserve_margin;
    if (inertia_h < 1.5) inertia_h = 1.5;

    double dist_mw = tot_load * (0.04 + 0.08 * (dp->outage_mult - 1.0));
    double nadir = 50.0, shed_frac = 0.0;
    int trig = 0;
    simulate_ufls_trajectory(dist_mw, tot_load, inertia_h, ps, stages, &nadir, &shed_frac, &trig);

    double chi2 = 0.0, rmse = 0.0;
    int bad = 0;
    run_wls_pmu_estimator(60, dp->cyber_noise, ps->interconnector_coord, &rng, &chi2, &rmse, &bad);

    out->ufls_stages_triggered = trig;
    out->shed_load_mw = tot_load * shed_frac;
    out->rocof_trip_margin = ph_clamp_f64((nadir - 47.5) / 2.5, 0.05, 1.0);
    out->black_start_path_hours = eval_black_start_tree(reg, dp, ps);
    out->scada_chi2_residual = chi2;
    out->pmu_state_est_rmse = rmse;
    out->bad_data_flags = bad;
}
