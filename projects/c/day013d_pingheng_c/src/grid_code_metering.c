#include "grid_extensions.h"
#include "rng.h"

#include <math.h>
#include <string.h>

static double eval_lvrt_hvrt_envelope(double vre_share, const PhDisruptionProfile *dp) {
    const double t_pts[6] = {0.0, 0.14, 0.50, 1.50, 3.00, 5.00};
    const double lvrt_min[6] = {0.05, 0.25, 0.70, 0.85, 0.90, 0.92};
    const double hvrt_max[6] = {1.25, 1.20, 1.15, 1.12, 1.10, 1.10};

    int pass = 0;
    for (int i = 0; i < 6; ++i) {
        double v_bus = 0.15 + 0.26 * t_pts[i] - 0.10 * (dp->outage_mult - 1.0) - 0.06 * vre_share;
        if (v_bus > 1.05) v_bus = 1.05;
        if (v_bus >= lvrt_min[i] * 0.80 && v_bus <= hvrt_max[i]) pass++;
    }
    return ph_clamp_f64(74.0 + (double)pass * 4.2 - vre_share * 3.8, 65.0, 100.0);
}

static double eval_harmonic_thd_spectrum(double vre_share, double cyber_noise) {
    const int orders[7] = {3, 5, 7, 11, 13, 17, 19};
    const double filter_atten[7] = {0.85, 0.55, 0.60, 0.75, 0.78, 0.88, 0.90};
    double sum_sq = 0.0;
    for (int i = 0; i < 7; ++i) {
        double raw_h = (0.014 + 0.030 * vre_share + 0.015 * cyber_noise) / (double)orders[i] * 3.0;
        double filt_h = raw_h * filter_atten[i];
        sum_sq += filt_h * filt_h;
    }
    return ph_clamp_f64(sqrt(sum_sq) * 100.0, 0.5, 8.5);
}

static void eval_lindistflow_36_nodes(const PhRegistry *reg, const PhGridCapRegime *kr,
                                      const PhDisruptionProfile *dp,
                                      double *out_vmin, double *out_vmax) {
    double v_sq = 1.0;
    double min_v = 1.0, max_v = 1.0;
    double oltc_tap = (dp->demand_mult > 1.15) ? 1.025 : 1.00;
    v_sq = oltc_tap * oltc_tap;

    for (int node = 0; node < PH_ENTITIES_PER_ECO; ++node) {
        const PhEntity *ent = &reg->entities[30 * PH_ENTITIES_PER_ECO + node];
        double r_pu = 0.0022 / kr->cap_mult;
        double x_pu = 0.0038 / kr->cap_mult;
        double p_net = ((double)ent->demand_bias_bps - (double)ent->supply_bias_bps) / 10000.0;
        double q_net = p_net * 0.32;
        v_sq -= 2.0 * (r_pu * p_net + x_pu * q_net) * dp->demand_mult;
        double v_pu = sqrt(v_sq > 0.75 ? v_sq : 0.75);
        if (v_pu < min_v) min_v = v_pu;
        if (v_pu > max_v) max_v = v_pu;
    }
    *out_vmin = min_v;
    *out_vmax = max_v;
}

static void audit_ami_smart_meters(const PhDisruptionProfile *dp, PhXoshiro256 *rng,
                                   double *out_completeness, int *out_disc) {
    int disc = 0;
    int missing_pkts = 0;
    for (int i = 0; i < 180; ++i) {
        double err = fabs(ph_rng_normal_approx(rng)) * (0.005 + 0.08 * dp->cyber_noise);
        double pkt_drop = ph_rng_uniform01(rng);
        if (err > 0.05) disc++;
        if (pkt_drop < dp->cyber_noise * 0.15) missing_pkts++;
    }
    *out_completeness = ph_clamp_f64(1.0 - (double)(disc + missing_pkts) / 180.0, 0.45, 1.0);
    *out_disc = disc;
}

void ph_grid_code_metering_eval(const PhRegistry *reg, const PhModelTables *mt,
                                int d, int m, int k, uint64_t seed,
                                PhGridCodeMeterResult *out) {
    memset(out, 0, sizeof(*out));
    const PhDisruptionProfile *dp = &mt->disruptions[d];
    const PhMixRegime *mr = &mt->mixes[m];
    const PhGridCapRegime *kr = &mt->caps[k];

    PhXoshiro256 rng;
    ph_rng_seed(&rng, seed ^ 0x6C0DE123ULL ^ ((uint64_t)d << 12));

    double vre_share = (double)mr->vre_share_pct / 100.0;
    out->lvrt_compliance_pct = eval_lvrt_hvrt_envelope(vre_share, dp);
    out->thd_voltage_pct = eval_harmonic_thd_spectrum(vre_share, dp->cyber_noise);
    eval_lindistflow_36_nodes(reg, kr, dp, &out->feeder_min_voltage_pu, &out->feeder_max_voltage_pu);
    audit_ami_smart_meters(dp, &rng, &out->ami_interval_completeness, &out->metering_discrepancies);
    out->grid_code_passed = (out->lvrt_compliance_pct >= 85.0 && out->thd_voltage_pct <= 5.0 &&
                             out->feeder_min_voltage_pu >= 0.90 && out->feeder_max_voltage_pu <= 1.10) ? 1 : 0;
}
