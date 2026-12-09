#include "replant.h"
#include "forest.h"
#include <math.h>

int64_t iriai_replant_sapling_boost(
    int tick,
    uint8_t disruption,
    uint8_t policy,
    int placebo_zero,
    double beta_survival,
    int64_t patrol_slots_used
) {
    double mult = 1.0;
    if (iriai_disruption_active(disruption, tick) && disruption == 7) {
        mult = 0.60; // D7_NurseryShortfall
    }
    if (!placebo_zero && (policy == 2 || policy == 3 || policy == 8)) {
        mult *= 1.15;
    }
    int64_t boost = (int64_t)llround((double)patrol_slots_used * 2.5 * beta_survival * mult);
    return boost < 0 ? 0 : boost;
}

double iriai_cluster_canopy_health(const double stock[10], int cluster_id, uint8_t regen_regime) {
    if (cluster_id < 0 || cluster_id >= 10) return 0.0;
    double base = stock[cluster_id] / 600.0;
    if (regen_regime == 4 && cluster_id < 2) base *= 0.80;
    if (base < 0.0) base = 0.0;
    if (base > 1.5) base = 1.5;
    return base;
}

double iriai_watershed_buffer_index(uint8_t disruption, uint8_t policy, int placebo_zero, int tick) {
    double idx = 1.0;
    if (iriai_disruption_active(disruption, tick)) {
        if (disruption == 3) idx *= 0.72;
        else if (disruption == 4) idx *= 0.80;
        else if (disruption == 6) idx *= 0.78;
    }
    if (!placebo_zero) {
        if (policy == 2) idx *= 1.12;
        else if (policy == 3) idx *= 1.18;
        else if (policy == 8) idx *= 1.14;
    }
    return idx;
}

int iriai_check_replant_bounds(double survival, int64_t boost) {
    if (survival < 0.0 || survival > 1.0) return 0;
    if (boost < 0) return 0;
    return 1;
}

double iriai_plot_recovery_rate(uint8_t regen_regime, int is_peak_season) {
    double r = is_peak_season ? 0.72 : 1.05;
    if (regen_regime == 0) r *= 1.20;
    else if (regen_regime == 3) r *= 0.85;
    else if (regen_regime == 4) r *= 0.80;
    return r;
}
