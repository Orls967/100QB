#include "eco_profiles.h"

#include <string.h>

static double clamp_ep(double v, double lo, double hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static double category_shock_beta(NgEcoCategory cat) {
    switch (cat) {
        case NG_ECO_TIER_SOVEREIGN: return 0.55;
        case NG_ECO_TIER_MONEY_MKT: return 0.92;
        case NG_ECO_TIER_CAPITAL_MKT: return 1.15;
        case NG_ECO_TIER_DERIVATIVES: return 1.08;
        case NG_ECO_TIER_INFRA_CLEARING: return 0.68;
        case NG_ECO_TIER_BANKING_CREDIT: return 0.96;
        default: return 1.25;
    }
}

static double category_policy_lift(NgEcoCategory cat, const NgPolicySpec *ps) {
    switch (cat) {
        case NG_ECO_TIER_SOVEREIGN:
            return 0.14 * ps->haircut_cap_dampener + 0.10 * ps->repo_backstop;
        case NG_ECO_TIER_MONEY_MKT:
            return 0.18 * ps->repo_backstop + 0.10 * ps->collateral_upgrade;
        case NG_ECO_TIER_DERIVATIVES:
            return 0.16 * ps->netting_boost + 0.12 * ps->buffer_pool_boost;
        case NG_ECO_TIER_INFRA_CLEARING:
            return 0.16 * ps->latency_relief + 0.14 * ps->netting_boost;
        default:
            return 0.14 * ps->repo_backstop + 0.12 * ps->netting_boost + 0.10 * ps->buffer_pool_boost;
    }
}

void ng_eco_profiles_compute(const NgRegistry *reg, const NgModelTables *mt, int d, int p,
                             NgCategoryProfile out[7]) {
    memset(out, 0, sizeof(NgCategoryProfile) * 7);
    for (int c = 0; c < 7; ++c) out[c].category = (NgEcoCategory)c;

    const NgDisruptionProfile *dp = &mt->disruptions[d];
    const NgPolicySpec *ps = &mt->policies[p];

    for (int e = 0; e < NG_NUM_ECOSYSTEMS; ++e) {
        const NgEcoRule *er = &reg->ecosystems[e];
        int c = (int)er->category;
        if (c < 0 || c >= 7) continue;
        out[c].eco_count++;
        out[c].mean_haircut_bps += er->base_haircut_bps;
        out[c].mean_netting_affinity += er->netting_affinity;
        out[c].mean_benchmark_settled += er->benchmark_settled_pct;
    }

    for (int c = 0; c < 7; ++c) {
        if (out[c].eco_count > 0) {
            out[c].mean_haircut_bps /= (double)out[c].eco_count;
            out[c].mean_netting_affinity /= (double)out[c].eco_count;
            out[c].mean_benchmark_settled /= (double)out[c].eco_count;
            double beta = category_shock_beta((NgEcoCategory)c);
            double drag = (1.0 - dp->liquidity_shock) * (out[c].mean_haircut_bps / 2500.0) * beta;
            double lift = category_policy_lift((NgEcoCategory)c, ps);
            out[c].category_resilience = clamp_ep(out[c].mean_benchmark_settled - drag + lift, 0.10, 1.00);
        }
    }
}
