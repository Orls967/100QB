#include "grid_extensions.h"

#include <math.h>
#include <string.h>

typedef struct {
    int stage_id;
    int eco_target;
    double crank_mw;
    double load_mw;
    double inrush_mult;
    double time_hr;
    double freq_dip_hz;
    double voltage_pu;
    int energized;
} RestoreStep;

static void build_cranking_sequence(const PhRegistry *reg, const PhDisruptionProfile *dp,
                                    const PhPolicySpec *ps, RestoreStep steps[12]) {
    double bs_cap = (double)reg->ecosystems[38].base_capacity_mw * 12.0;
    double hydro_cap = (double)reg->ecosystems[5].base_capacity_mw * 12.0 * dp->hydro_mult;
    double psh_cap = (double)reg->ecosystems[6].base_capacity_mw * 12.0;
    double bess_cap = (double)reg->ecosystems[20].base_capacity_mw * 12.0 * (1.0 + 0.3 * ps->storage_boost);

    const int targets[12] = {32, 29, 3, 0, 1, 30, 33, 55, 56, 62, 64, 65};
    for (int s = 0; s < 12; ++s) {
        steps[s].stage_id = s;
        steps[s].eco_target = targets[s];
        steps[s].crank_mw = (bs_cap * 0.35 + hydro_cap * 0.25 + psh_cap * 0.25 + bess_cap * 0.15) *
                            (0.18 + 0.08 * (double)s);
        steps[s].load_mw = (double)reg->ecosystems[targets[s]].base_capacity_mw * 0.85 * dp->demand_mult;
        steps[s].inrush_mult = (s < 4) ? (1.28 + 0.06 * (double)s) : (1.12 + 0.03 * (double)s);
        steps[s].time_hr = 0.22 * (double)(s + 1) * dp->outage_mult * (1.0 - 0.22 * ps->reserve_margin);
        steps[s].freq_dip_hz = 0.0;
        steps[s].voltage_pu = 1.0;
        steps[s].energized = 0;
    }
}

static void simulate_cold_load_pickup(RestoreStep steps[12], const PhDisruptionProfile *dp,
                                      const PhPolicySpec *ps, int *out_ok,
                                      double *out_max_inrush, double *out_tot_hr) {
    int ok = 0;
    double max_inrush = 0.0;
    double tot_hr = 0.0;
    double online_inertia = 4.2 + 1.5 * ps->storage_boost;

    for (int s = 0; s < 12; ++s) {
        double eff_load = steps[s].load_mw * steps[s].inrush_mult;
        if (eff_load > max_inrush) max_inrush = eff_load;

        double freq_dip = (eff_load / (steps[s].crank_mw + 100.0)) * (1.8 / online_inertia);
        double v_drop = (eff_load / (steps[s].crank_mw * 3.5 + 200.0)) * (1.0 + 0.2 * dp->cyber_noise);
        steps[s].freq_dip_hz = freq_dip;
        steps[s].voltage_pu = ph_clamp_f64(1.0 - v_drop, 0.72, 1.05);

        if (steps[s].crank_mw >= eff_load * 0.55 && steps[s].voltage_pu >= 0.82 && freq_dip <= 1.2) {
            steps[s].energized = 1;
            ok++;
            online_inertia += 0.35;
        }
        tot_hr += steps[s].time_hr * 0.16;
    }

    *out_ok = ok;
    *out_max_inrush = max_inrush;
    *out_tot_hr = tot_hr;
}

static double eval_island_resync_angle(const PhDisruptionProfile *dp, const PhPolicySpec *ps) {
    double base_ang = 4.2 + 8.8 * dp->cyber_noise - 2.4 * ps->interconnector_coord;
    double slip_hz = 0.08 * dp->outage_mult * (1.0 - 0.30 * ps->storage_boost);
    double total_ang = base_ang + slip_hz * 12.0;
    return ph_clamp_f64(total_ang, 1.0, 28.0);
}

void ph_blackstart_restoration_eval(const PhRegistry *reg, const PhModelTables *mt, int d, int p,
                                    PhBlackStartResult *out) {
    memset(out, 0, sizeof(*out));
    const PhDisruptionProfile *dp = &mt->disruptions[d];
    const PhPolicySpec *ps = &mt->policies[p];

    RestoreStep steps[12];
    build_cranking_sequence(reg, dp, ps, steps);

    int ok_paths = 0;
    double max_inrush = 0.0;
    double tot_hr = 0.0;
    simulate_cold_load_pickup(steps, dp, ps, &ok_paths, &max_inrush, &tot_hr);

    out->cranking_paths_ok = ok_paths;
    out->sync_angle_deg = eval_island_resync_angle(dp, ps);
    out->cold_load_inrush_mw = max_inrush;
    out->total_restore_hours = ph_clamp_f64(tot_hr + dp->cyber_noise * 3.5, 0.8, 36.0);
}
