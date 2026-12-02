#include "grid_extensions.h"

#include <math.h>
#include <string.h>

typedef struct {
    double t_supply_c;
    double t_return_c;
    double mass_flow_kgs;
    double pipe_loss_mw;
    double heat_delivered_mw;
} DhPipeNode;

static void step_dh_12_nodes(DhPipeNode nodes[12], double q_in_mw, double t_amb,
                             double demand_scale) {
    double t_src = ph_clamp_f64(68.0 + q_in_mw * 0.0008, 52.0, 95.0);
    for (int i = 0; i < 12; ++i) {
        double t_in = (i == 0) ? t_src : nodes[i - 1].t_supply_c;
        nodes[i].mass_flow_kgs = 180.0 * demand_scale;
        double ua = 0.45;
        double loss = ua * (t_in - t_amb) * 0.12;
        nodes[i].pipe_loss_mw = loss;
        nodes[i].t_supply_c = ph_clamp_f64(t_in - loss / (nodes[i].mass_flow_kgs * 0.00418 + 1.0),
                                           40.0, 95.0);
        nodes[i].heat_delivered_mw = (nodes[i].t_supply_c - 38.0) * nodes[i].mass_flow_kgs * 0.00418;
        if (nodes[i].heat_delivered_mw < 0.0) nodes[i].heat_delivered_mw = 0.0;
        nodes[i].t_return_c = 38.0 + 0.05 * (nodes[i].t_supply_c - 38.0);
    }
}

double ph_heatpump_district_loop_eval(const PhRegistry *reg, const PhModelTables *mt, int d, int p) {
    const PhDisruptionProfile *dp = &mt->disruptions[d];
    const PhPolicySpec *ps = &mt->policies[p];

    double hp_mw = (double)reg->ecosystems[49].base_capacity_mw * 36.0;
    double dh_mw = (double)reg->ecosystems[48].base_capacity_mw * 36.0;
    double dc_mw = (double)reg->ecosystems[51].base_capacity_mw * 36.0;

    DhPipeNode nodes[12];
    memset(nodes, 0, sizeof(nodes));
    double loop_temp_c = 62.0;
    double tot_therm_mwh = 0.0;
    double t_amb = (d == 3) ? 38.0 : 9.0;

    for (int hr = 0; hr < 24; ++hr) {
        double cop = ph_clamp_f64(3.6 - 0.03 * fabs(loop_temp_c - t_amb), 2.1, 4.5);
        double q_hp = hp_mw * (0.45 + 0.20 * ps->storage_boost) * cop;
        double q_dh = dh_mw * 0.65;
        double q_cool = (d == 3) ? (dc_mw * 0.85 * dp->demand_mult) : (dc_mw * 0.35);

        step_dh_12_nodes(nodes, q_hp + q_dh, t_amb, dp->demand_mult);
        double node_deliv = 0.0;
        for (int i = 0; i < 12; ++i) node_deliv += nodes[i].heat_delivered_mw;

        loop_temp_c = ph_clamp_f64(nodes[0].t_supply_c * 0.6 + nodes[11].t_return_c * 0.4, 42.0, 88.0);
        tot_therm_mwh += (q_hp + node_deliv + q_cool) * 0.25;
    }
    return tot_therm_mwh;
}
