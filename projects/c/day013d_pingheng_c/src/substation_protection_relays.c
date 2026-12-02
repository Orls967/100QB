#include "grid_extensions.h"

#include <math.h>
#include <string.h>

typedef struct {
    int zone_id;
    double z_line_ohm;
    double mho_reach_ohm;
    double i_fault_ka;
    double trip_time_ms;
    int coordinated;
} RelayZone;

typedef struct {
    double diff_current_ka;
    double restraint_ka;
    int bus87_tripped;
    double bf50_delay_ms;
} BusDiffProtection;

static int eval_distance_relay_zones(double cap_mult, double demand_mult, double cyber_noise,
                                     double *out_max_ka) {
    RelayZone zones[3];
    double max_ka = 0.0;
    int coord_ok = 0;
    for (int z = 0; z < 3; ++z) {
        zones[z].zone_id = z + 1;
        zones[z].z_line_ohm = 0.8 + (double)z * 1.4;
        zones[z].mho_reach_ohm = zones[z].z_line_ohm * 1.25;
        zones[z].i_fault_ka = (18.5 * cap_mult / zones[z].z_line_ohm) * (0.9 + 0.1 * demand_mult);
        zones[z].trip_time_ms = (z == 0) ? 20.0 : ((z == 1) ? 350.0 : 800.0);
        zones[z].trip_time_ms *= (1.0 + 0.25 * cyber_noise);
        zones[z].coordinated = (zones[z].trip_time_ms < (double)(z + 1) * 320.0) ? 1 : 0;
        if (zones[z].coordinated) coord_ok++;
        if (zones[z].i_fault_ka > max_ka) max_ka = zones[z].i_fault_ka;
    }
    *out_max_ka = max_ka;
    return coord_ok;
}

static void eval_busbar_87b_and_50bf(double max_ka, double cyber_noise, BusDiffProtection *out) {
    out->diff_current_ka = max_ka * 0.18;
    out->restraint_ka = max_ka * 0.82;
    out->bus87_tripped = (out->diff_current_ka > 0.25 * out->restraint_ka) ? 1 : 0;
    out->bf50_delay_ms = 120.0 * (1.0 + 0.20 * cyber_noise);
}

double ph_substation_protection_relays(const PhRegistry *reg, const PhModelTables *mt, int d, int k, int p) {
    const PhDisruptionProfile *dp = &mt->disruptions[d];
    const PhGridCapRegime *kr = &mt->caps[k];
    const PhPolicySpec *ps = &mt->policies[p];
    (void)reg;

    double max_ka = 0.0;
    double eff_cyber = dp->cyber_noise * (1.0 - 0.3 * ps->interconnector_coord);
    int ok = eval_distance_relay_zones(kr->cap_mult, dp->demand_mult, eff_cyber, &max_ka);
    BusDiffProtection bdp;
    eval_busbar_87b_and_50bf(max_ka, eff_cyber, &bdp);
    return (double)ok * 25.0 + max_ka + (bdp.bus87_tripped ? 5.0 : 0.0);
}
