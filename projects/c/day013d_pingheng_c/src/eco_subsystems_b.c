#include "grid_extensions.h"

#include <math.h>
#include <string.h>

static void sim_24h_grid_flow(double cap, double line_avail, double loss_frac,
                              double *out_net, double *out_loss) {
    double sum_net = 0.0;
    double sum_loss = 0.0;
    for (int hr = 0; hr < 24; ++hr) {
        double wave = 0.70 + 0.30 * sin(((double)hr - 8.0) / 24.0 * 6.283185307);
        double flow = cap * wave * ph_clamp_f64(line_avail, 0.30, 1.15);
        double loss = flow * loss_frac * wave;
        sum_net += (flow - loss);
        sum_loss += loss;
    }
    *out_net = sum_net / 24.0;
    *out_loss = sum_loss / 24.0;
}

static void eval_dr_microgrid(const PhEcoRule *er, const PhDisruptionProfile *dp,
                              const PhPolicySpec *ps, PhEcoSubsystemMetrics *out) {
    double cap = (double)er->base_capacity_mw * 36.0;
    double dr_resp = 0.20 + 0.45 * ps->dr_peak_shave;
    if (er->id == 28) dr_resp += 0.15 * ps->storage_boost;
    sim_24h_grid_flow(cap, dr_resp * dp->demand_mult, 0.018, &out->net_output_mw, &out->auxiliary_loss_mw);
    out->thermal_or_rte_eff = 0.92;
    out->ramp_headroom_mw = cap * 0.40;
    out->reliability_factor = 0.91 * (1.0 - 0.12 * dp->cyber_noise);
    out->compliance_score = 0.93;
}

static void eval_grid_corridors(const PhEcoRule *er, const PhDisruptionProfile *dp,
                                const PhPolicySpec *ps, PhEcoSubsystemMetrics *out) {
    double cap = (double)er->base_capacity_mw * 36.0;
    double sag_derate = (dp->id == 3) ? 0.88 : 1.0;
    double line_avail = dp->line_cap_mult * sag_derate * (1.0 + 0.18 * ps->interconnector_coord);
    double loss_frac = ((double)er->line_loss_bps / 10000.0) * dp->demand_mult;
    sim_24h_grid_flow(cap, line_avail, loss_frac, &out->net_output_mw, &out->auxiliary_loss_mw);
    out->thermal_or_rte_eff = 1.0 - loss_frac;
    out->ramp_headroom_mw = cap * 0.25;
    out->reliability_factor = ph_clamp_f64(0.96 * dp->line_cap_mult + 0.04 * ps->nodal_relief, 0.45, 0.99);
    out->compliance_score = 0.95;
}

static void eval_market_ancillary(const PhEcoRule *er, const PhDisruptionProfile *dp,
                                  const PhMixRegime *mr, const PhPolicySpec *ps,
                                  PhEcoSubsystemMetrics *out) {
    double cap = (double)er->base_capacity_mw * 36.0;
    double cyber_pen = dp->cyber_noise * 0.35;
    double policy_lift = 0.12 * ps->contract_hedge + 0.10 * ps->nodal_relief + 0.10 * ps->emission_enforce;
    sim_24h_grid_flow(cap, 0.75 + policy_lift - cyber_pen, 0.009, &out->net_output_mw, &out->auxiliary_loss_mw);
    out->thermal_or_rte_eff = 0.98 - cyber_pen * 0.2;
    out->ramp_headroom_mw = cap * ((er->id == 37 || er->id == 38) ? 0.60 : 0.20);
    out->reliability_factor = ph_clamp_f64(0.95 - cyber_pen + 0.04 * ps->reserve_margin, 0.50, 0.99);
    out->compliance_score = ph_clamp_f64(0.92 + 0.06 * (1.0 - (double)mr->variability_bps / 5000.0), 0.7, 1.0);
}

static void eval_fuel_infra(const PhEcoRule *er, const PhDisruptionProfile *dp,
                            const PhPolicySpec *ps, PhEcoSubsystemMetrics *out) {
    double cap = (double)er->base_capacity_mw * 36.0;
    double squeeze = (dp->id == 6 || dp->id == 7) ? 0.68 : 1.0;
    sim_24h_grid_flow(cap, squeeze * (0.78 + 0.12 * ps->contract_hedge), 0.025 * dp->fuel_mult * 0.5,
                      &out->net_output_mw, &out->auxiliary_loss_mw);
    out->thermal_or_rte_eff = 0.94;
    out->ramp_headroom_mw = cap * 0.15;
    out->reliability_factor = 0.90 * squeeze;
    out->compliance_score = 0.85;
}

static void eval_heating_chp(const PhEcoRule *er, const PhDisruptionProfile *dp,
                             const PhPolicySpec *ps, PhEcoSubsystemMetrics *out) {
    double cap = (double)er->base_capacity_mw * 36.0;
    double cop = (er->id == 49) ? (3.3 - 0.3 * (dp->demand_mult - 1.0)) : 0.85;
    sim_24h_grid_flow(cap, 0.70 + 0.12 * ps->storage_boost, 0.032, &out->net_output_mw, &out->auxiliary_loss_mw);
    out->thermal_or_rte_eff = ph_clamp_f64(cop / 4.0, 0.35, 0.96);
    out->ramp_headroom_mw = cap * 0.14;
    out->reliability_factor = 0.92;
    out->compliance_score = 0.91;
}

void ph_eval_subsystem_b_grid_market(const PhEcoRule *er, const PhDisruptionProfile *dp,
                                     const PhMixRegime *mr, const PhPolicySpec *ps,
                                     PhEcoSubsystemMetrics *out) {
    memset(out, 0, sizeof(*out));
    if (er->id >= 26 && er->id <= 28) eval_dr_microgrid(er, dp, ps, out);
    else if (er->id >= 29 && er->id <= 32) eval_grid_corridors(er, dp, ps, out);
    else if (er->id >= 33 && er->id <= 42) eval_market_ancillary(er, dp, mr, ps, out);
    else if (er->id >= 43 && er->id <= 47) eval_fuel_infra(er, dp, ps, out);
    else eval_heating_chp(er, dp, ps, out);
}
