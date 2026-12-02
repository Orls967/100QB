#include "grid_extensions.h"

#include <math.h>
#include <string.h>

typedef struct {
    double p_thermal_mw;
    double p_elec_mw;
    double t_fuel_c;
    double t_coolant_c;
    double iodine_135;
    double xenon_135;
    double bypass_mw;
    double reactivity_pcm;
} SmrCoreState;

static void step_smr_xenon_thermal_1hr(SmrCoreState *st, double cap_mw, double target_mw,
                                       double max_ramp_mw) {
    double req = target_mw;
    if (req > st->p_elec_mw + max_ramp_mw) req = st->p_elec_mw + max_ramp_mw;
    else if (req < st->p_elec_mw - max_ramp_mw) req = st->p_elec_mw - max_ramp_mw;

    /* Steam bypass absorbs fast downward ramp without immediate core power drop */
    double min_core_e = cap_mw * 0.50;
    if (req < min_core_e) {
        st->bypass_mw = min_core_e - req;
        st->p_elec_mw = req;
    } else {
        st->bypass_mw = 0.0;
        st->p_elec_mw = req;
    }

    double core_e = st->p_elec_mw + st->bypass_mw;
    st->p_thermal_mw = core_e / 0.35;
    double flux = core_e / (cap_mw > 1.0 ? cap_mw : 1.0);

    /* Iodine-135 & Xenon-135 coupled ODE (1-hr explicit substeps) */
    const double dt = 0.25;
    for (int sub = 0; sub < 4; ++sub) {
        double d_i = (0.064 * flux - 0.1035 * st->iodine_135) * dt;
        double d_xe = (0.1035 * st->iodine_135 + 0.002 * flux - (0.0753 + 0.12 * flux) * st->xenon_135) * dt;
        st->iodine_135 = ph_clamp_f64(st->iodine_135 + d_i, 0.05, 3.0);
        st->xenon_135 = ph_clamp_f64(st->xenon_135 + d_xe, 0.05, 4.0);
    }

    st->t_coolant_c = 285.0 + 38.0 * flux;
    st->t_fuel_c = st->t_coolant_c + 420.0 * flux;
    st->reactivity_pcm = -2800.0 * (st->xenon_135 - 0.5) - 2.4 * (st->t_fuel_c - 650.0);
}

double ph_nuclear_smr_loadfollow_eval(const PhRegistry *reg, const PhModelTables *mt, int d, int p) {
    const PhDisruptionProfile *dp = &mt->disruptions[d];
    const PhPolicySpec *ps = &mt->policies[p];

    double cap_mw = (double)reg->ecosystems[3].base_capacity_mw * 36.0;
    SmrCoreState st;
    memset(&st, 0, sizeof(st));
    st.p_elec_mw = cap_mw * 0.90;
    st.p_thermal_mw = st.p_elec_mw / 0.35;
    st.t_coolant_c = 315.0;
    st.t_fuel_c = 680.0;
    st.iodine_135 = 0.55;
    st.xenon_135 = 0.55;

    double sum_mwh = 0.0;
    for (int hr = 0; hr < 24; ++hr) {
        double wave = 0.72 + 0.24 * sin(((double)hr - 7.0) / 24.0 * 6.283185307);
        double target = cap_mw * ph_clamp_f64(wave * dp->demand_mult, 0.45, 0.96);
        double max_ramp = cap_mw * (0.05 + 0.02 * ps->reserve_margin);
        step_smr_xenon_thermal_1hr(&st, cap_mw, target, max_ramp);

        double cooling_derate = (d == 3) ? 0.94 : 1.0;
        double xe_pen = (st.reactivity_pcm < -1500.0) ? 0.96 : 1.0;
        sum_mwh += st.p_elec_mw * cooling_derate * xe_pen;
    }
    return sum_mwh;
}
