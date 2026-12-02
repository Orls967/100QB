#include "grid_extensions.h"

#include <math.h>
#include <string.h>

void ph_reactive_voltage_opf_eval(const PhRegistry *reg, const PhModelTables *mt, int d, int k, int p,
                                  PhReactiveOpfResult *out) {
    memset(out, 0, sizeof(*out));
    const PhDisruptionProfile *dp = &mt->disruptions[d];
    const PhGridCapRegime *kr = &mt->caps[k];
    const PhPolicySpec *ps = &mt->policies[p];

    double v_pu[PH_NUM_ECOSYSTEMS];
    double q_shunt[PH_NUM_ECOSYSTEMS];
    for (int i = 0; i < PH_NUM_ECOSYSTEMS; ++i) {
        const PhEcoRule *er = &reg->ecosystems[i];
        double q_net = (er->demand_scale - er->supply_scale) * 0.28 * dp->demand_mult;
        v_pu[i] = 1.0 - q_net * (0.08 / kr->cap_mult);
        q_shunt[i] = 0.0;
    }

    double tot_q = 0.0;
    for (int it = 0; it < 10; ++it) {
        for (int i = 0; i < PH_NUM_ECOSYSTEMS; ++i) {
            if (v_pu[i] < 0.96) {
                double dq = (0.97 - v_pu[i]) * (65.0 + 35.0 * ps->nodal_relief);
                q_shunt[i] += dq;
                v_pu[i] += dq * 0.0012 * kr->cap_mult;
            } else if (v_pu[i] > 1.04) {
                double dq = (1.03 - v_pu[i]) * 55.0;
                q_shunt[i] += dq;
                v_pu[i] += dq * 0.0012 * kr->cap_mult;
            }
        }
    }

    double min_v = 1.2, max_v = 0.8;
    for (int i = 0; i < PH_NUM_ECOSYSTEMS; ++i) {
        if (v_pu[i] < min_v) min_v = v_pu[i];
        if (v_pu[i] > max_v) max_v = v_pu[i];
        tot_q += fabs(q_shunt[i]);
    }

    out->min_bus_v_pu = ph_clamp_f64(min_v, 0.82, 1.05);
    out->max_bus_v_pu = ph_clamp_f64(max_v, 0.95, 1.12);
    out->total_q_shunt_mvar = tot_q;
    out->active_loss_reduction_pct = ph_clamp_f64((tot_q / 1500.0) * 6.5 + 2.0 * ps->nodal_relief,
                                                  0.2, 18.0);
}
