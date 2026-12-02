#include "grid_extensions.h"

#include <math.h>
#include <string.h>

typedef struct {
    int eco_id;
    double cap_mw;
    double mc_usd;
    double em_rate;
    int is_must_run;
} BidStackItem;

static void build_24h_bid_stack(const PhRegistry *reg, const PhDisruptionProfile *dp,
                                const PhMixRegime *mr, const PhFuelRegime *fr,
                                const PhPolicySpec *ps, BidStackItem stack[PH_NUM_ECOSYSTEMS],
                                int *out_n) {
    int n = 0;
    double fuel_mult = ((double)fr->fuel_cost_bps / 4200.0) * dp->fuel_mult;
    for (int e = 0; e < PH_NUM_ECOSYSTEMS; ++e) {
        const PhEcoRule *er = &reg->ecosystems[e];
        if (er->profile_type == PROFILE_MARKET_OP || er->profile_type == PROFILE_FLEX_LOAD) continue;
        BidStackItem *it = &stack[n++];
        it->eco_id = e;
        it->cap_mw = (double)er->base_capacity_mw * er->supply_scale;
        if (er->category == ECO_CAT_VRE) it->cap_mw *= dp->vre_mult;
        if (er->category == ECO_CAT_HYDRO_GEO) it->cap_mw *= dp->hydro_mult;
        it->mc_usd = (double)er->base_unit_cost / 100.0;
        if (er->category == ECO_CAT_THERMAL) it->mc_usd *= fuel_mult;
        if (ps->emission_enforce > 0.1 && er->emission_gco2_kwh > mr->emission_cap_gco2) {
            it->mc_usd += 22.0 * ps->emission_enforce;
        }
        it->em_rate = (double)er->emission_gco2_kwh;
        it->is_must_run = (e == 3 || e == 4 || er->category == ECO_CAT_VRE) ? 1 : 0;
    }

    /* Sort merit order ascending by mc_usd */
    for (int i = 0; i < n; ++i) {
        for (int j = i + 1; j < n; ++j) {
            if (stack[j].mc_usd < stack[i].mc_usd) {
                BidStackItem tmp = stack[i];
                stack[i] = stack[j];
                stack[j] = tmp;
            }
        }
    }
    *out_n = n;
}

static double clear_single_hour(const BidStackItem *stack, int n, double demand_mw) {
    double acc = 0.0;
    double smp = stack[0].mc_usd;
    for (int i = 0; i < n; ++i) {
        if (stack[i].is_must_run) {
            acc += stack[i].cap_mw;
        }
    }
    for (int i = 0; i < n && acc < demand_mw; ++i) {
        if (stack[i].is_must_run) continue;
        acc += stack[i].cap_mw;
        smp = stack[i].mc_usd;
    }
    return smp;
}

void ph_market_dispatch_eval(const PhRegistry *reg, const PhModelTables *mt, int d, int m, int f, int c,
                             int p, PhMarketMetrics *out) {
    memset(out, 0, sizeof(*out));
    const PhDisruptionProfile *dp = &mt->disruptions[d];
    const PhMixRegime *mr = &mt->mixes[m];
    const PhFuelRegime *fr = &mt->fuels[f];
    const PhContractRule *cr = &mt->contracts[c];
    const PhPolicySpec *ps = &mt->policies[p];

    BidStackItem stack[PH_NUM_ECOSYSTEMS];
    int n = 0;
    build_24h_bid_stack(reg, dp, mr, fr, ps, stack, &n);

    double sum_smp = 0.0;
    double max_cost = (n > 0) ? stack[n - 1].mc_usd : 100.0;
    double min_cost = (n > 0) ? stack[0].mc_usd : 10.0;
    double base_dem = 11500.0 * dp->demand_mult * (1.0 - 0.14 * ps->dr_peak_shave);

    for (int hr = 0; hr < 24; ++hr) {
        double wave = 0.78 + 0.28 * sin(((double)hr - 7.0) / 24.0 * 6.283185307);
        double smp = clear_single_hour(stack, n, base_dem * wave);
        sum_smp += smp;
    }

    int green_cnt = 0;
    for (int e = 0; e < PH_NUM_ECOSYSTEMS; ++e) {
        if (reg->ecosystems[e].emission_gco2_kwh <= 50) green_cnt++;
    }

    out->clearing_price_mwh = (sum_smp / 24.0) * (1.0 - 0.12 * ps->contract_hedge - 0.08 * ps->nodal_relief);
    out->ppa_hedge_coverage = ph_clamp_f64((double)cr->firmness_bps / 10000.0 + 0.35 * ps->contract_hedge,
                                           0.05, 0.98);
    out->capacity_reserve_margin = 0.12 + 0.14 * ps->reserve_margin - 0.08 * (dp->outage_mult - 1.0);
    out->carbon_price_effect = ((double)(900 - mr->emission_cap_gco2) / 900.0) * (0.25 + 0.75 * ps->emission_enforce);
    out->goo_green_share = ((double)green_cnt / (double)PH_NUM_ECOSYSTEMS) * 0.5 +
                           ((double)mr->vre_share_pct / 100.0) * 0.5;
    out->fuel_index_level = (double)fr->fuel_cost_bps / 100.0 * dp->fuel_mult;
    out->merit_order_spread = max_cost - min_cost;
}
