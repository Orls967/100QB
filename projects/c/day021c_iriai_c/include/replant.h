#ifndef IRIAI_REPLANT_H
#define IRIAI_REPLANT_H

#include <stdint.h>

int64_t iriai_replant_sapling_boost(
    int tick,
    uint8_t disruption,
    uint8_t policy,
    int placebo_zero,
    double beta_survival,
    int64_t patrol_slots_used
);

double iriai_cluster_canopy_health(const double stock[10], int cluster_id, uint8_t regen_regime);
double iriai_watershed_buffer_index(uint8_t disruption, uint8_t policy, int placebo_zero, int tick);
int iriai_check_replant_bounds(double survival, int64_t boost);
double iriai_plot_recovery_rate(uint8_t regen_regime, int is_peak_season);

#endif
