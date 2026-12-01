#include "intraday_queue_sim.h"

#include <math.h>
#include <string.h>

static double intraday_arrival_profile(int tick, double base_arr, const NgDisruptionProfile *dp) {
    double phase = (double)tick * (6.28318530717958647692 / (double)NG_TIME_STEPS);
    double spike = (tick >= 320 && tick <= 640) ? (1.0 + (1.0 - dp->liquidity_shock) * 0.65) : 0.92;
    double morning_open = (tick < 180) ? 1.08 : 1.00;
    double eod_rush = (tick > 1100) ? 1.14 : 1.00;
    return base_arr * spike * morning_open * eod_rush * (1.0 + 0.15 * sin(phase * 4.0));
}

static double apply_lsm_offset(double *queue, const NgPolicySpec *ps) {
    double rate = 0.12 + 0.28 * ps->netting_boost;
    if (rate > 0.55) rate = 0.55;
    double lsm_offset = (*queue) * rate;
    *queue -= lsm_offset;
    return lsm_offset;
}

NgIntradayQueueReport ng_intraday_queue_simulate_1290(const NgRegistry *reg, const NgModelTables *mt,
                                                      int d, int k, int p) {
    NgIntradayQueueReport rep;
    memset(&rep, 0, sizeof(rep));

    const NgDisruptionProfile *dp = &mt->disruptions[d];
    const NgCapacityRegime *kr = &mt->capacities[k];
    const NgPolicySpec *ps = &mt->policies[p];

    double base_arr = 0.0;
    for (int e = 0; e < NG_NUM_ECOSYSTEMS; ++e) {
        base_arr += reg->ecosystems[e].rtgs_dependency * reg->ecosystems[e].liquidity_scale;
    }
    base_arr /= (double)NG_NUM_ECOSYSTEMS;

    double cap = base_arr * kr->capacity_mult * (1.0 - dp->rtgs_congestion * 0.45) * (1.0 + 0.25 * ps->latency_relief);
    double queue = 0.0;
    double sum_q = 0.0;

    for (int t = 0; t < NG_TIME_STEPS; ++t) {
        queue += intraday_arrival_profile(t, base_arr, dp);
        rep.lsm_cycles_cleared += apply_lsm_offset(&queue, ps);

        double cleared = (queue < cap) ? queue : cap;
        queue -= cleared;
        if (queue > rep.peak_queue_depth) rep.peak_queue_depth = queue;
        if (queue > base_arr * 2.5) rep.gridlock_ticks++;
        sum_q += queue;
    }

    rep.mean_queue_depth = sum_q / (double)NG_TIME_STEPS;
    rep.eod_unsettled = queue;
    return rep;
}
