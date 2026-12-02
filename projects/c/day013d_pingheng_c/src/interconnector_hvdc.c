#include "grid_extensions.h"

#include <math.h>
#include <string.h>

typedef struct {
    double v_dc_pu;
    double p_set_mw;
    double p_actual_mw;
    double droop_gain;
    double conv_loss_mw;
} MtdcTerminal;

static void solve_mtdc_droop_network(MtdcTerminal terms[4], double total_imbal_mw,
                                     double hvdc_cap_mw) {
    double v_common = 1.0;
    for (int it = 0; it < 12; ++it) {
        double sum_p = 0.0;
        double sum_g = 0.0;
        for (int t = 0; t < 4; ++t) {
            terms[t].p_actual_mw = ph_clamp_f64(
                terms[t].p_set_mw + terms[t].droop_gain * (v_common - terms[t].v_dc_pu),
                -hvdc_cap_mw * 0.45, hvdc_cap_mw * 0.45);
            sum_p += terms[t].p_actual_mw;
            sum_g += terms[t].droop_gain;
        }
        double mismatch = total_imbal_mw - sum_p;
        v_common += mismatch / (sum_g > 1.0 ? sum_g : 1.0) * 0.5;
        v_common = ph_clamp_f64(v_common, 0.90, 1.10);
        for (int t = 0; t < 4; ++t) {
            terms[t].v_dc_pu = v_common;
            terms[t].conv_loss_mw = fabs(terms[t].p_actual_mw) * 0.0085 + 1.2;
        }
    }
}

static void eval_fbmc_domain(double hv_cap, const PhDisruptionProfile *dp,
                             const PhPolicySpec *ps, double mtdc_flow,
                             double *out_ram_util, double *out_loop_mit) {
    double ptdf_zonal[4] = {0.28, -0.19, 0.34, -0.22};
    double ram_min = 1e9;
    for (int c = 0; c < 4; ++c) {
        double ram_c = hv_cap * (0.28 + 0.14 * ps->interconnector_coord + 0.10 * ps->nodal_relief) *
                       (1.0 + 0.15 * fabs(ptdf_zonal[c]));
        if (ram_c < ram_min) ram_min = ram_c;
    }
    double raw_loop = hv_cap * 0.12 * dp->demand_mult;
    double mit_loop = raw_loop * (0.45 * ps->nodal_relief + 0.25 * ps->interconnector_coord);

    *out_ram_util = ph_clamp_f64((mtdc_flow / (ram_min > 1.0 ? ram_min : 1.0)) * 100.0, 15.0, 98.0);
    *out_loop_mit = mit_loop;
}

void ph_hvdc_fbmc_eval(const PhRegistry *reg, const PhModelTables *mt, int d, int m, int k, int p,
                       PhHvdcFbmcResult *out) {
    memset(out, 0, sizeof(*out));
    const PhDisruptionProfile *dp = &mt->disruptions[d];
    const PhMixRegime *mr = &mt->mixes[m];
    const PhGridCapRegime *kr = &mt->caps[k];
    const PhPolicySpec *ps = &mt->policies[p];

    double hvdc_cap = (double)reg->ecosystems[31].base_capacity_mw * 36.0 * kr->cap_mult * dp->line_cap_mult;
    double hv_cap = (double)reg->ecosystems[29].base_capacity_mw * 36.0 * kr->cap_mult * dp->line_cap_mult;
    double vre_grad = ((double)mr->vre_share_pct / 100.0) * 0.6 + 0.4;

    MtdcTerminal terms[4];
    for (int t = 0; t < 4; ++t) {
        terms[t].v_dc_pu = 1.0 - 0.02 * (double)t * (dp->demand_mult - 1.0);
        terms[t].p_set_mw = hvdc_cap * 0.14 * vre_grad * ((t % 2 == 0) ? 1.0 : -0.8);
        terms[t].droop_gain = 18.0 * (1.0 + 0.35 * ps->interconnector_coord);
        terms[t].p_actual_mw = terms[t].p_set_mw;
        terms[t].conv_loss_mw = 0.0;
    }

    double imbal = hvdc_cap * 0.35 * vre_grad;
    solve_mtdc_droop_network(terms, imbal, hvdc_cap);

    double tot_flow = 0.0;
    double tot_loss = 0.0;
    for (int t = 0; t < 4; ++t) {
        tot_flow += fabs(terms[t].p_actual_mw);
        tot_loss += terms[t].conv_loss_mw;
    }

    out->mtdc_transfer_mw = tot_flow;
    out->converter_loss_mw = tot_loss;
    eval_fbmc_domain(hv_cap, dp, ps, tot_flow, &out->fbmc_ram_utilization_pct,
                     &out->loop_flow_mitigated_mw);
    out->cross_border_welfare_musd = (tot_flow - tot_loss) * 0.018 *
                                     (1.0 + 0.25 * ps->interconnector_coord);
}
