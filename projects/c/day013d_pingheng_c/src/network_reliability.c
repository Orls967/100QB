#include "grid_extensions.h"
#include "rng.h"

#include <math.h>
#include <string.h>

typedef struct {
    int up;
    double mttf_hr;
    double mttr_hr;
    double cap_mw;
} MarkovUnit;

static void run_sequential_mc_adequacy(const PhRegistry *reg, const PhDisruptionProfile *dp,
                                       const PhMixRegime *mr, const PhGridCapRegime *kr,
                                       const PhPolicySpec *ps, PhXoshiro256 *rng,
                                       double *out_lolp, double *out_lole,
                                       double *out_eens, double *out_cascade) {
    MarkovUnit units[PH_NUM_ECOSYSTEMS];
    double total_peak = 0.0;
    for (int e = 0; e < PH_NUM_ECOSYSTEMS; ++e) {
        const PhEcoRule *er = &reg->ecosystems[e];
        units[e].up = 1;
        units[e].mttf_hr = (er->category == ECO_CAT_THERMAL) ? 420.0 : 680.0;
        units[e].mttr_hr = (18.0 * dp->outage_mult) * (1.0 - 0.18 * ps->reserve_margin);
        double firm = (er->profile_type == PROFILE_VARIABLE) ? 0.30 : 0.90;
        units[e].cap_mw = (double)er->base_capacity_mw * er->supply_scale * firm *
                          kr->cap_mult * dp->hydro_mult *
                          (1.0 + 0.16 * ps->reserve_margin + 0.10 * ps->storage_boost);
        total_peak += (double)er->base_capacity_mw * er->demand_scale * 0.65;
    }
    total_peak *= dp->demand_mult * (1.0 - 0.14 * ps->dr_peak_shave);

    int loss_hrs = 0;
    double eens = 0.0;
    double casc = 0.0;
    const int hours = 720; /* 1 synthetic month sequential */

    for (int h = 0; h < hours; ++h) {
        double avail = 0.0;
        for (int e = 0; e < PH_NUM_ECOSYSTEMS; ++e) {
            double u = ph_rng_uniform01(rng);
            if (units[e].up) {
                if (u < (1.0 / units[e].mttf_hr) * dp->outage_mult) units[e].up = 0;
            } else {
                if (u < (1.0 / units[e].mttr_hr)) units[e].up = 1;
            }
            if (units[e].up) avail += units[e].cap_mw;
        }
        double vre_drop = ((double)mr->vre_share_pct / 100.0) * 0.14 * ph_rng_uniform01(rng);
        avail *= (1.0 - vre_drop);

        double diurnal = 0.80 + 0.22 * sin(((double)(h % 24) - 8.0) / 24.0 * 6.283185307);
        double load_h = total_peak * diurnal;
        if (avail < load_h) {
            loss_hrs++;
            double def = load_h - avail;
            eens += def;
            casc += 1.0 + (def / (load_h + 1.0)) * 4.2;
        }
    }

    *out_lolp = (double)loss_hrs / (double)hours;
    *out_lole = (*out_lolp) * 8760.0 * 0.04;
    *out_eens = eens / (double)hours * 12.0;
    *out_cascade = (loss_hrs > 0) ? (casc / (double)loss_hrs) : 0.0;
}

static double eval_ieee_c5791_hotspot(double load_pu, int d) {
    double t_amb = (d == 3) ? 40.0 : 25.0;
    double d_theta_to = 36.0 * pow((load_pu * load_pu * 5.0 + 1.0) / 6.0, 0.8);
    double d_theta_hs = 22.0 * pow(load_pu, 1.6);
    return t_amb + d_theta_to + d_theta_hs;
}

void ph_network_reliability_eval(const PhRegistry *reg, const PhModelTables *mt, int d, int m, int k,
                                 int p, uint64_t seed, PhReliabilityResult *out) {
    memset(out, 0, sizeof(*out));
    const PhDisruptionProfile *dp = &mt->disruptions[d];
    const PhMixRegime *mr = &mt->mixes[m];
    const PhGridCapRegime *kr = &mt->caps[k];
    const PhPolicySpec *ps = &mt->policies[p];

    PhXoshiro256 rng;
    ph_rng_seed(&rng, seed ^ 0x9E311A8177ULL ^ ((uint64_t)d << 8) ^ (uint64_t)k);

    run_sequential_mc_adequacy(reg, dp, mr, kr, ps, &rng,
                               &out->lolp, &out->lole_hours_per_yr,
                               &out->eens_mwh, &out->cascade_depth_avg);

    double load_pu = ph_clamp_f64(dp->demand_mult / kr->cap_mult * (1.0 - 0.12 * ps->dr_peak_shave),
                                  0.45, 1.45);
    out->xfmr_hotspot_temp_c = eval_ieee_c5791_hotspot(load_pu, d);
    out->maintenance_backlog_pct = ph_clamp_f64(4.5 * dp->outage_mult * (1.0 - 0.20 * ps->reserve_margin),
                                                1.0, 45.0);
    out->adequacy_index = ph_clamp_f64(1.0 - out->lolp * 0.85, 0.0, 1.0);
}
