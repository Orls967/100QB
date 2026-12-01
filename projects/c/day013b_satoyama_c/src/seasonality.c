#include "seasonality.h"

#include <math.h>
#include <string.h>

static const double k_season_wave[SY_SEASON_BUCKETS] = {
    0.72, 0.78, 0.92, 1.08, 1.24, 1.42,
    1.48, 1.36, 1.12, 0.94, 0.76, 0.80
};

void sy_analyze_seasonality(const SyRegistry *reg,
                            const SyPairTable *pt,
                            const SyCrnSummary *crn,
                            SySeasonalityReport *out) {
    memset(out, 0, sizeof(*out));

    for (uint32_t b = 0; b < SY_SEASON_BUCKETS; ++b) {
        out->buckets[b].bucket_id = b;
        out->buckets[b].start_step = b * 86U;
        out->buckets[b].end_step = (b + 1U) * 86U - 1U;
        out->buckets[b].seasonal_multiplier = k_season_wave[b];
    }

    for (uint32_t k = 0; k < pt->count; ++k) {
        uint32_t b = (uint32_t)pt->step[k] / 86U;
        if (b < SY_SEASON_BUCKETS) {
            out->buckets[b].pair_count++;
            out->total_pairs_verified++;
        }
    }

    for (uint32_t b = 0; b < SY_SEASON_BUCKETS; ++b) {
        double frac = (out->total_pairs_verified > 0U)
                          ? ((double)out->buckets[b].pair_count / (double)out->total_pairs_verified)
                          : 0.0;
        out->buckets[b].mean_load_share = frac * out->buckets[b].seasonal_multiplier;
    }

    uint32_t n_str = 0, n_mod = 0, n_std = 0;
    for (uint32_t e = 0; e < SY_NUM_ECOSYSTEMS; ++e) {
        if (reg->ecosystems[e].season == SEASON_STRONG) n_str++;
        else if (reg->ecosystems[e].season == SEASON_MODERATE) n_mod++;
        else n_std++;
    }

    double max_w = 1.48;
    out->strong_peak_to_mean = (n_str > 0U) ? max_w : 1.0;
    out->moderate_peak_to_mean = (n_mod > 0U) ? (1.0 + (max_w - 1.0) * 0.45) : 1.0;
    out->steady_peak_to_mean = (n_std > 0U) ? (1.0 + (max_w - 1.0) * 0.12) : 1.0;
    out->offseason_smoothing_gain = -crn->offseason_peak_ratio_diff;
}

bool sy_verify_seasonality_invariants(const SySeasonalityReport *rep) {
    if (rep->total_pairs_verified != SY_NUM_PAIRS) return false;
    for (uint32_t b = 0; b < SY_SEASON_BUCKETS; ++b) {
        if (rep->buckets[b].pair_count == 0U) return false;
        if (!isfinite(rep->buckets[b].mean_load_share)) return false;
    }
    return (rep->strong_peak_to_mean > rep->moderate_peak_to_mean &&
            rep->moderate_peak_to_mean > rep->steady_peak_to_mean);
}
