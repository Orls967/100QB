#include "sovereign_nexus.h"

#include <math.h>
#include <string.h>

static double clamp_sn(double v, double lo, double hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static double sovereign_duration_sensitivity(int tenor_days) {
    double yrs = (double)tenor_days / 365.0;
    return clamp_sn(0.45 + 0.12 * sqrt(yrs), 0.40, 1.85);
}

static double bank_sovereign_holding_ratio(const NgEcoRule *er) {
    if (er->category == NG_ECO_TIER_BANKING_CREDIT) return 0.22;
    if (er->category == NG_ECO_TIER_SOVEREIGN) return 0.48;
    if (er->category == NG_ECO_TIER_INFRA_CLEARING) return 0.18;
    return 0.10;
}

static double compute_sterilization_offset(const NgPolicySpec *ps, const NgDisruptionProfile *dp) {
    double backstop = 0.45 * ps->haircut_cap_dampener + 0.25 * ps->repo_backstop;
    double drag = (dp->id == 6) ? 0.12 : 0.0;
    return clamp_sn(backstop - drag, 0.0, 0.72);
}

NgSovereignNexusReport ng_sovereign_nexus_eval(const NgRegistry *reg, const NgModelTables *mt,
                                               int d, int f, int p) {
    NgSovereignNexusReport rep;
    memset(&rep, 0, sizeof(rep));

    const NgDisruptionProfile *dp = &mt->disruptions[d];
    const NgFundingRegime *fr = &mt->fundings[f];
    const NgPolicySpec *ps = &mt->policies[p];

    double sov_hc = 0.0;
    double dur_sum = 0.0;
    for (int e = 3; e <= 5; ++e) {
        sov_hc += reg->ecosystems[e].base_haircut_bps;
        dur_sum += sovereign_duration_sensitivity(reg->ecosystems[e].tenor_days);
    }
    sov_hc /= 3.0;
    double avg_dur = dur_sum / 3.0;

    double shock = (d == 6) ? 3.2 : (1.0 + (1.0 - dp->liquidity_shock) * 1.8);
    double offset = compute_sterilization_offset(ps, dp);
    rep.sovereign_haircut_bps = sov_hc * shock * avg_dur * (1.0 - offset);

    double avg_hold = 0.0;
    for (int e = 0; e < NG_NUM_ECOSYSTEMS; ++e) {
        avg_hold += bank_sovereign_holding_ratio(&reg->ecosystems[e]);
    }
    avg_hold /= (double)NG_NUM_ECOSYSTEMS;

    rep.bank_capital_erosion_pct = (rep.sovereign_haircut_bps / 10000.0) * (95.0 * avg_hold)
                                 * (1.0 - 0.32 * ps->buffer_pool_boost);
    rep.rollover_yield_bps = fr->spread_bps + rep.sovereign_haircut_bps * 0.65;
    rep.doom_loop_multiplier = 1.0 + (rep.bank_capital_erosion_pct / 100.0) * 2.4 * dp->contagion_amp;
    return rep;
}
