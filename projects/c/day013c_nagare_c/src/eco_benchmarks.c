#include "eco_benchmarks.h"

#include <math.h>
#include <string.h>

static void category_bounds(NgEcoCategory cat, double *lo, double *hi, double *max_hc, double *min_net) {
    switch (cat) {
        case NG_ECO_TIER_SOVEREIGN:
            *lo = 0.72; *hi = 0.92; *max_hc = 450.0; *min_net = 0.45; break;
        case NG_ECO_TIER_MONEY_MKT:
            *lo = 0.68; *hi = 0.90; *max_hc = 700.0; *min_net = 0.45; break;
        case NG_ECO_TIER_CAPITAL_MKT:
            *lo = 0.58; *hi = 0.88; *max_hc = 1800.0; *min_net = 0.30; break;
        case NG_ECO_TIER_DERIVATIVES:
            *lo = 0.62; *hi = 0.88; *max_hc = 1400.0; *min_net = 0.40; break;
        case NG_ECO_TIER_INFRA_CLEARING:
            *lo = 0.75; *hi = 0.94; *max_hc = 350.0; *min_net = 0.55; break;
        case NG_ECO_TIER_BANKING_CREDIT:
            *lo = 0.60; *hi = 0.88; *max_hc = 1400.0; *min_net = 0.35; break;
        default:
            *lo = 0.50; *hi = 0.86; *max_hc = 2200.0; *min_net = 0.25; break;
    }
}

static double eval_sovereign_resilience(const NgEcoRule *er, const NgDisruptionProfile *dp, const NgPolicySpec *ps) {
    double drag = (1.0 - dp->liquidity_shock) * (er->base_haircut_bps / 2600.0);
    double lift = 0.16 * ps->repo_backstop + 0.08 * ps->haircut_cap_dampener;
    return er->benchmark_settled_pct - drag + lift;
}

static double eval_money_market_resilience(const NgEcoRule *er, const NgDisruptionProfile *dp, const NgPolicySpec *ps) {
    double drag = (1.0 - dp->liquidity_shock) * (er->base_haircut_bps / 2400.0);
    double lift = 0.18 * ps->repo_backstop + 0.10 * ps->netting_boost;
    return er->benchmark_settled_pct - drag + lift;
}

static double eval_capital_market_resilience(const NgEcoRule *er, const NgDisruptionProfile *dp, const NgPolicySpec *ps) {
    double drag = (1.0 - dp->liquidity_shock) * (er->base_haircut_bps / 3000.0);
    double lift = 0.12 * ps->collateral_upgrade + 0.12 * ps->haircut_cap_dampener;
    return er->benchmark_settled_pct - drag + lift;
}

static double eval_derivatives_resilience(const NgEcoRule *er, const NgDisruptionProfile *dp, const NgPolicySpec *ps) {
    double drag = (1.0 - dp->liquidity_shock) * (er->base_haircut_bps / 2800.0);
    double lift = 0.16 * ps->netting_boost + 0.10 * ps->buffer_pool_boost;
    return er->benchmark_settled_pct - drag + lift;
}

static double eval_clearing_infra_resilience(const NgEcoRule *er, const NgDisruptionProfile *dp, const NgPolicySpec *ps) {
    double drag = dp->rtgs_congestion * er->rtgs_dependency * 0.20;
    double lift = 0.18 * ps->latency_relief + 0.12 * ps->netting_boost;
    return er->benchmark_settled_pct - drag + lift;
}

static double eval_banking_credit_resilience(const NgEcoRule *er, const NgDisruptionProfile *dp, const NgPolicySpec *ps) {
    double drag = (1.0 - dp->liquidity_shock) * (er->base_haircut_bps / 2700.0);
    double lift = 0.14 * ps->repo_backstop + 0.12 * ps->buffer_pool_boost;
    return er->benchmark_settled_pct - drag + lift;
}

static double eval_nonbank_alt_resilience(const NgEcoRule *er, const NgDisruptionProfile *dp, const NgPolicySpec *ps) {
    double drag = (1.0 - dp->liquidity_shock) * (er->base_haircut_bps / 3200.0);
    double lift = 0.12 * ps->collateral_upgrade + 0.10 * ps->buffer_pool_boost;
    return er->benchmark_settled_pct - drag + lift;
}

static double compute_eco_resilience(const NgEcoRule *er, const NgDisruptionProfile *dp, const NgPolicySpec *ps) {
    switch (er->category) {
        case NG_ECO_TIER_SOVEREIGN: return eval_sovereign_resilience(er, dp, ps);
        case NG_ECO_TIER_MONEY_MKT: return eval_money_market_resilience(er, dp, ps);
        case NG_ECO_TIER_CAPITAL_MKT: return eval_capital_market_resilience(er, dp, ps);
        case NG_ECO_TIER_DERIVATIVES: return eval_derivatives_resilience(er, dp, ps);
        case NG_ECO_TIER_INFRA_CLEARING: return eval_clearing_infra_resilience(er, dp, ps);
        case NG_ECO_TIER_BANKING_CREDIT: return eval_banking_credit_resilience(er, dp, ps);
        default: return eval_nonbank_alt_resilience(er, dp, ps);
    }
}

int ng_eco_benchmarks_verify_all(const NgRegistry *reg, const NgModelTables *mt,
                                 NgEcoBenchmarkCheck out[NG_NUM_ECOSYSTEMS]) {
    int passed = 0;
    const NgDisruptionProfile *dp = &mt->disruptions[1];
    const NgPolicySpec *ps = &mt->policies[8];

    for (int e = 0; e < NG_NUM_ECOSYSTEMS; ++e) {
        const NgEcoRule *er = &reg->ecosystems[e];
        NgEcoBenchmarkCheck *chk = &out[e];
        memset(chk, 0, sizeof(*chk));
        chk->eco_id = e;

        double lo = 0.0, hi = 1.0, max_hc = 2500.0, min_net = 0.20;
        category_bounds(er->category, &lo, &hi, &max_hc, &min_net);
        chk->expected_settled_low = lo;
        chk->expected_settled_high = hi;
        chk->max_haircut_bps = max_hc;
        chk->min_netting_affinity = min_net;
        chk->stress_resilience_score = compute_eco_resilience(er, dp, ps);

        int ok = (er->benchmark_settled_pct >= lo &&
                  er->benchmark_settled_pct <= hi &&
                  er->base_haircut_bps <= max_hc &&
                  er->netting_affinity >= min_net &&
                  isfinite(chk->stress_resilience_score)) ? 1 : 0;
        chk->benchmark_passed = ok;
        if (ok) passed++;
    }
    return passed;
}
