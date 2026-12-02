#include "grid_extensions.h"

#include <math.h>
#include <string.h>

static void sim_24h_thermal_loop(double cap, double min_load_f, double ramp_f,
                                 double fuel_derate, double em_pen, double fgd_frac,
                                 double base_eff, double *out_net, double *out_aux) {
    double net_sum = 0.0;
    double aux_sum = 0.0;
    double cur = cap * 0.65;
    for (int hr = 0; hr < 24; ++hr) {
        double wave = 0.72 + 0.28 * sin(((double)hr - 7.0) / 24.0 * 6.283185307);
        double target = cap * wave * fuel_derate * em_pen;
        if (target < cap * min_load_f) target = cap * min_load_f;
        double max_step = cap * ramp_f;
        if (target > cur + max_step) cur += max_step;
        else if (target < cur - max_step) cur -= max_step;
        else cur = target;
        double aux = cur * fgd_frac;
        net_sum += (cur - aux);
        aux_sum += aux;
    }
    (void)base_eff;
    *out_net = net_sum / 24.0;
    *out_aux = aux_sum / 24.0;
}

static void eval_coal_fleet(const PhEcoRule *er, const PhDisruptionProfile *dp,
                            const PhMixRegime *mr, const PhPolicySpec *ps,
                            PhEcoSubsystemMetrics *out) {
    double cap = (double)er->base_capacity_mw * 36.0;
    double fuel_derate = (dp->id == 6) ? 0.72 : ((dp->id == 3) ? 0.90 : 1.0);
    double em_pen = (ps->emission_enforce > 0.1 && er->emission_gco2_kwh > mr->emission_cap_gco2)
                        ? (1.0 - 0.35 * ps->emission_enforce) : 1.0;
    sim_24h_thermal_loop(cap, 0.38, 0.12, fuel_derate, em_pen, 0.038, 0.39,
                         &out->net_output_mw, &out->auxiliary_loss_mw);
    out->thermal_or_rte_eff = 0.39 - 0.02 * (dp->id == 3 ? 1.0 : 0.0);
    out->ramp_headroom_mw = cap * 0.12;
    out->reliability_factor = 0.91 * (1.0 - 0.08 * (dp->outage_mult - 1.0));
    out->compliance_score = ph_clamp_f64(1.0 - (double)er->emission_gco2_kwh / 1200.0 * ps->emission_enforce, 0.2, 1.0);
}

static void eval_gas_ccgt_peaker(const PhEcoRule *er, const PhDisruptionProfile *dp,
                                 const PhPolicySpec *ps, PhEcoSubsystemMetrics *out) {
    double cap = (double)er->base_capacity_mw * 36.0;
    double t_amb_derate = (dp->id == 3) ? 0.91 : 1.0;
    double gas_avail = (dp->id == 6) ? 0.74 : 1.0;
    int is_peaker = (er->id == 2);
    double hrsg_eff = is_peaker ? 0.38 : 0.59;
    sim_24h_thermal_loop(cap, is_peaker ? 0.15 : 0.30, is_peaker ? 0.65 : 0.28,
                         t_amb_derate * gas_avail, 1.0, 0.022, hrsg_eff,
                         &out->net_output_mw, &out->auxiliary_loss_mw);
    out->thermal_or_rte_eff = hrsg_eff;
    out->ramp_headroom_mw = cap * (is_peaker ? 0.22 : 0.08);
    out->reliability_factor = 0.94 * (1.0 + 0.04 * ps->reserve_margin);
    out->compliance_score = 0.84;
}

static void eval_nuclear_smr(const PhEcoRule *er, const PhDisruptionProfile *dp,
                             const PhPolicySpec *ps, PhEcoSubsystemMetrics *out) {
    double cap = (double)er->base_capacity_mw * 36.0;
    double cooling_derate = (dp->id == 3) ? 0.94 : 1.0;
    sim_24h_thermal_loop(cap, 0.78, 0.04, cooling_derate * 0.96, 1.0, 0.045, 0.35,
                         &out->net_output_mw, &out->auxiliary_loss_mw);
    out->thermal_or_rte_eff = 0.35;
    out->ramp_headroom_mw = cap * 0.02;
    out->reliability_factor = 0.97 * (1.0 + 0.02 * ps->reserve_margin);
    out->compliance_score = 0.98;
}

static void eval_hydro_geo(const PhEcoRule *er, const PhDisruptionProfile *dp,
                           const PhPolicySpec *ps, PhEcoSubsystemMetrics *out) {
    double cap = (double)er->base_capacity_mw * 36.0;
    double inflow = (er->id == 7) ? 0.97 : dp->hydro_mult;
    double head_eff = (er->id == 5) ? (0.86 + 0.06 * inflow) : 0.88;
    sim_24h_thermal_loop(cap, 0.25, 0.45, inflow, 1.0, 0.015, head_eff,
                         &out->net_output_mw, &out->auxiliary_loss_mw);
    out->thermal_or_rte_eff = head_eff;
    out->ramp_headroom_mw = cap * ((er->id == 5) ? 0.18 : 0.05);
    out->reliability_factor = ph_clamp_f64(0.95 * inflow + 0.04 * ps->reserve_margin, 0.4, 0.99);
    out->compliance_score = 0.96;
}

static void eval_bio_wte(const PhEcoRule *er, const PhDisruptionProfile *dp,
                         const PhPolicySpec *ps, PhEcoSubsystemMetrics *out) {
    double cap = (double)er->base_capacity_mw * 36.0;
    double stock = (dp->id == 6) ? 0.84 : 1.0;
    sim_24h_thermal_loop(cap, 0.40, 0.15, stock, 1.0 + 0.06 * ps->contract_hedge, 0.055,
                         (er->id == 9) ? 0.41 : 0.31, &out->net_output_mw, &out->auxiliary_loss_mw);
    out->thermal_or_rte_eff = (er->id == 9) ? 0.41 : 0.31;
    out->ramp_headroom_mw = cap * 0.06;
    out->reliability_factor = 0.89;
    out->compliance_score = 0.86;
}

static void eval_solar_family(const PhEcoRule *er, const PhDisruptionProfile *dp,
                              const PhMixRegime *mr, const PhPolicySpec *ps,
                              PhEcoSubsystemMetrics *out) {
    double cap = (double)er->base_capacity_mw * 36.0;
    double cool_bonus = (er->id == 13 && dp->id == 3) ? 1.05 : 1.0;
    double curt = ph_clamp_f64(((double)mr->variability_bps / 12000.0) * (1.0 - 0.45 * ps->storage_boost), 0.02, 0.35);
    double sum_net = 0.0;
    for (int hr = 0; hr < 24; ++hr) {
        double sky = (hr >= 6 && hr <= 18) ? sin((double)(hr - 6) / 12.0 * 3.14159265) : 0.0;
        sum_net += cap * sky * 0.65 * dp->vre_mult * cool_bonus * (1.0 - curt);
    }
    out->net_output_mw = sum_net / 24.0;
    out->auxiliary_loss_mw = cap * 0.018;
    out->thermal_or_rte_eff = (er->id == 13) ? 0.225 : 0.21;
    out->ramp_headroom_mw = cap * 0.14;
    out->reliability_factor = 0.88 * (1.0 - curt * 0.3);
    out->compliance_score = 0.95;
}

static void eval_wind_marine(const PhEcoRule *er, const PhDisruptionProfile *dp,
                             const PhMixRegime *mr, const PhPolicySpec *ps,
                             PhEcoSubsystemMetrics *out) {
    double cap = (double)er->base_capacity_mw * 36.0;
    double storm_cut = (dp->id == 4 && (er->id == 14 || er->id == 15 || er->id == 17)) ? 0.62 : 1.0;
    double wake = (er->id == 15) ? 0.91 : 0.96;
    double curt = ph_clamp_f64(((double)mr->variability_bps / 11000.0) * (1.0 - 0.42 * ps->storage_boost), 0.02, 0.38);
    double sum_net = 0.0;
    for (int hr = 0; hr < 24; ++hr) {
        double w_wave = 0.42 + 0.18 * cos((double)hr / 24.0 * 6.283185307 + (double)er->id);
        sum_net += cap * w_wave * dp->vre_mult * storm_cut * wake * (1.0 - curt);
    }
    out->net_output_mw = sum_net / 24.0;
    out->auxiliary_loss_mw = cap * 0.024;
    out->thermal_or_rte_eff = 0.46;
    out->ramp_headroom_mw = cap * 0.12;
    out->reliability_factor = 0.86 * storm_cut;
    out->compliance_score = 0.94;
}

static void eval_storage_family(const PhEcoRule *er, const PhDisruptionProfile *dp,
                                const PhMixRegime *mr, const PhPolicySpec *ps,
                                PhEcoSubsystemMetrics *out) {
    double cap = (double)er->base_capacity_mw * 36.0;
    double rte = 0.86;
    if (er->id == 6) rte = 0.78;
    else if (er->id == 19) rte = 0.42;
    else if (er->id == 23) rte = 0.91;
    else if (er->id == 24) rte = 0.72;
    else if (er->id == 25) rte = 0.64;

    double soc = 0.50;
    double sum_out = 0.0;
    double vre_f = (double)mr->vre_share_pct / 100.0;
    for (int hr = 0; hr < 24; ++hr) {
        double sig = sin(((double)hr - 12.0) / 24.0 * 6.283185307);
        if (sig < 0.0) {
            soc = ph_clamp_f64(soc + 0.12 * (0.5 + 0.5 * vre_f + 0.2 * ps->storage_boost), 0.1, 0.95);
        } else {
            double dis = cap * sig * 0.65 * rte * (1.0 - 0.10 * dp->cyber_noise);
            soc = ph_clamp_f64(soc - 0.10, 0.1, 0.95);
            sum_out += dis;
        }
    }
    out->net_output_mw = sum_out / 24.0;
    out->auxiliary_loss_mw = cap * (1.0 - rte) * 0.25;
    out->thermal_or_rte_eff = rte;
    out->ramp_headroom_mw = cap * ((er->id == 20 || er->id == 23) ? 0.85 : 0.35);
    out->reliability_factor = 0.95 * (1.0 - 0.08 * dp->cyber_noise);
    out->compliance_score = 0.97;
}

void ph_eval_subsystem_a_gen_storage(const PhEcoRule *er, const PhDisruptionProfile *dp,
                                     const PhMixRegime *mr, const PhPolicySpec *ps,
                                     PhEcoSubsystemMetrics *out) {
    memset(out, 0, sizeof(*out));
    if (er->id == 0) eval_coal_fleet(er, dp, mr, ps, out);
    else if (er->id == 1 || er->id == 2) eval_gas_ccgt_peaker(er, dp, ps, out);
    else if (er->id == 3) eval_nuclear_smr(er, dp, ps, out);
    else if (er->id == 4 || er->id == 5 || er->id == 7) eval_hydro_geo(er, dp, ps, out);
    else if (er->id >= 8 && er->id <= 10) eval_bio_wte(er, dp, ps, out);
    else if (er->id >= 11 && er->id <= 13) eval_solar_family(er, dp, mr, ps, out);
    else if (er->id >= 14 && er->id <= 17) eval_wind_marine(er, dp, mr, ps, out);
    else eval_storage_family(er, dp, mr, ps, out);
}
