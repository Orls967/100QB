#include "grid_extensions.h"

#include <math.h>
#include <string.h>

static void sim_24h_load_profile(double cap, double mult, double aux_frac,
                                 double *out_net, double *out_aux) {
    double sum_n = 0.0, sum_a = 0.0;
    for (int hr = 0; hr < 24; ++hr) {
        double wave = 0.74 + 0.26 * sin(((double)hr - 8.0) / 24.0 * 6.283185307);
        double p = cap * wave * ph_clamp_f64(mult, 0.20, 1.15);
        double a = p * aux_frac;
        sum_n += (p - a);
        sum_a += a;
    }
    *out_net = sum_n / 24.0;
    *out_aux = sum_a / 24.0;
}

static void eval_community_cooling(const PhEcoRule *er, const PhDisruptionProfile *dp,
                                   const PhPolicySpec *ps, PhEcoSubsystemMetrics *out) {
    double cap = (double)er->base_capacity_mw * 36.0;
    double heat_peak = (er->id == 51 && dp->id == 3) ? 1.28 : 1.0;
    sim_24h_load_profile(cap, 0.72 * heat_peak * (1.0 - 0.14 * ps->dr_peak_shave), 0.028,
                         &out->net_output_mw, &out->auxiliary_loss_mw);
    out->thermal_or_rte_eff = 0.88;
    out->ramp_headroom_mw = cap * 0.22;
    out->reliability_factor = 0.90 * (1.0 - 0.10 * dp->cyber_noise);
    out->compliance_score = 0.92;
}

static void eval_transport_compute_loads(const PhEcoRule *er, const PhDisruptionProfile *dp,
                                         const PhPolicySpec *ps, PhEcoSubsystemMetrics *out) {
    double cap = (double)er->base_capacity_mw * 36.0;
    double flex = (er->id == 55) ? (0.08 + 0.12 * ps->storage_boost) : (0.18 + 0.30 * ps->dr_peak_shave);
    sim_24h_load_profile(cap, dp->demand_mult * (1.0 - flex * 0.35), 0.019,
                         &out->net_output_mw, &out->auxiliary_loss_mw);
    out->thermal_or_rte_eff = 0.93;
    out->ramp_headroom_mw = cap * flex;
    out->reliability_factor = (er->id == 55) ? 0.98 : 0.92;
    out->compliance_score = 0.94;
}

static void eval_municipal_loads(const PhEcoRule *er, const PhDisruptionProfile *dp,
                                 const PhPolicySpec *ps, PhEcoSubsystemMetrics *out) {
    double cap = (double)er->base_capacity_mw * 36.0;
    double shift = (er->id == 61) ? 0.05 : (0.20 + 0.32 * ps->dr_peak_shave);
    sim_24h_load_profile(cap, dp->demand_mult * (1.0 - shift * 0.28), 0.021,
                         &out->net_output_mw, &out->auxiliary_loss_mw);
    out->thermal_or_rte_eff = 0.91;
    out->ramp_headroom_mw = cap * shift;
    out->reliability_factor = 0.93;
    out->compliance_score = 0.93;
}

static void eval_heavy_industry(const PhEcoRule *er, const PhDisruptionProfile *dp,
                                const PhMixRegime *mr, const PhPolicySpec *ps,
                                PhEcoSubsystemMetrics *out) {
    double cap = (double)er->base_capacity_mw * 36.0;
    double eaf_flicker = (er->id == 64) ? 0.04 : 0.015;
    double shed = (0.10 + 0.28 * ps->dr_peak_shave) * (dp->id == 1 || dp->id == 7 ? 1.25 : 1.0);
    double green_h2_boost = (er->id == 67) ? (0.18 * ((double)mr->vre_share_pct / 100.0)) : 0.0;
    sim_24h_load_profile(cap, 0.84 - shed * 0.4 + green_h2_boost, eaf_flicker,
                         &out->net_output_mw, &out->auxiliary_loss_mw);
    out->thermal_or_rte_eff = 0.87;
    out->ramp_headroom_mw = cap * shed;
    out->reliability_factor = 0.91;
    out->compliance_score = ph_clamp_f64(0.85 - (double)er->emission_gco2_kwh / 2000.0 * ps->emission_enforce, 0.4, 0.98);
}

static void eval_governance_audit(const PhEcoRule *er, const PhDisruptionProfile *dp,
                                  const PhPolicySpec *ps, PhEcoSubsystemMetrics *out) {
    double cap = (double)er->base_capacity_mw * 36.0;
    double cyber_impact = (er->id == 71) ? (dp->cyber_noise * 0.20) : (dp->cyber_noise * 0.45);
    sim_24h_load_profile(cap, 0.92 - cyber_impact + 0.05 * ps->interconnector_coord, 0.008,
                         &out->net_output_mw, &out->auxiliary_loss_mw);
    out->thermal_or_rte_eff = 0.98 - cyber_impact * 0.15;
    out->ramp_headroom_mw = cap * 0.15;
    out->reliability_factor = ph_clamp_f64(0.97 - cyber_impact, 0.55, 0.995);
    out->compliance_score = 0.98;
}

void ph_eval_subsystem_c_loads_gov(const PhEcoRule *er, const PhDisruptionProfile *dp,
                                   const PhMixRegime *mr, const PhPolicySpec *ps,
                                   PhEcoSubsystemMetrics *out) {
    memset(out, 0, sizeof(*out));
    if (er->id >= 51 && er->id <= 54) eval_community_cooling(er, dp, ps, out);
    else if (er->id >= 55 && er->id <= 59) eval_transport_compute_loads(er, dp, ps, out);
    else if (er->id >= 60 && er->id <= 63) eval_municipal_loads(er, dp, ps, out);
    else if (er->id >= 64 && er->id <= 67) eval_heavy_industry(er, dp, mr, ps, out);
    else eval_governance_audit(er, dp, ps, out);
}
