#include "nonbank_intermediation.h"

#include <math.h>
#include <string.h>

static double clamp_nb(double v, double lo, double hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static double swing_pricing_factor(double avg_hc_bps, double redemption_pressure, const NgPolicySpec *ps) {
    double raw = avg_hc_bps * 0.28 * redemption_pressure;
    double damp = 1.0 - 0.25 * ps->haircut_cap_dampener;
    return raw * clamp_nb(damp, 0.45, 1.0);
}

static double gate_activation_logistic(double redemption_pressure, double threshold) {
    return 1.0 / (1.0 + exp(-(redemption_pressure - threshold) * 8.0));
}

static double etf_authorized_participant_spread(double avg_hc_bps, const NgDisruptionProfile *dp,
                                              const NgPolicySpec *ps) {
    double base = 12.0 + avg_hc_bps * 0.14 + dp->rtgs_congestion * 65.0;
    double relief = 1.0 - 0.30 * ps->repo_backstop - 0.18 * ps->latency_relief;
    return base * clamp_nb(relief, 0.35, 1.0);
}

NgNbfiReport ng_nonbank_intermediation_eval(const NgRegistry *reg, const NgModelTables *mt,
                                            int d, int q, int p) {
    NgNbfiReport rep;
    memset(&rep, 0, sizeof(rep));

    const NgDisruptionProfile *dp = &mt->disruptions[d];
    const NgQualityRegime *qr = &mt->qualities[q];
    const NgPolicySpec *ps = &mt->policies[p];

    static const int kNbfiEcos[6] = {11, 35, 36, 37, 54, 55};
    double sum_hc = 0.0;
    for (int i = 0; i < 6; ++i) {
        sum_hc += ng_eco_effective_haircut_bps(&reg->ecosystems[kNbfiEcos[i]], q, d);
    }
    double avg_hc = sum_hc / 6.0;

    double rp = clamp_nb((1.0 - dp->liquidity_shock) * 1.15 + (1.0 - qr->tier1_share) * 0.35, 0.02, 0.95);
    rp *= clamp_nb(1.0 - 0.35 * ps->buffer_pool_boost - 0.25 * ps->repo_backstop, 0.30, 1.0);

    rep.redemption_pressure = rp;
    rep.swing_pricing_bps = swing_pricing_factor(avg_hc, rp, ps);
    rep.gate_probability = gate_activation_logistic(rp, 0.42);
    rep.etf_arbitrage_spread_bps = etf_authorized_participant_spread(avg_hc, dp, ps);
    return rep;
}
