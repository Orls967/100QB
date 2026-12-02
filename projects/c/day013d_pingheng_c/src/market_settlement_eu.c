#include "grid_extensions.h"

#include <math.h>
#include <string.h>

typedef struct {
    int eco_id;
    double energy_lmp;
    double congestion_lmp;
    double loss_lmp;
    double total_lmp;
    double ftr_mw;
    double cfd_mw;
    double da_position_mw;
    double rt_imbalance_mw;
    double imbalance_cost_usd;
} NodeSettlement;

static void compute_75_nodal_lmps(const PhRegistry *reg, const PhDisruptionProfile *dp,
                                  const PhFuelRegime *fr, const PhPolicySpec *ps,
                                  NodeSettlement nodes[PH_NUM_ECOSYSTEMS],
                                  double *avg_e, double *avg_c, double *avg_l) {
    double base_e = ((double)fr->fuel_cost_bps / 100.0) * dp->fuel_mult * 0.85;
    double se = 0.0, sc = 0.0, sl = 0.0;

    for (int e = 0; e < PH_NUM_ECOSYSTEMS; ++e) {
        const PhEcoRule *er = &reg->ecosystems[e];
        double local_imb = er->demand_scale - er->supply_scale;
        double cong = (dp->demand_mult / dp->line_cap_mult) * (14.0 + local_imb * 9.5) *
                      (1.0 - 0.38 * ps->nodal_relief);
        if (cong < 0.0) cong = 0.0;
        double loss_f = (double)er->line_loss_bps / 10000.0;
        double loss_comp = base_e * loss_f * (1.0 + 0.25 * (dp->demand_mult - 1.0));

        nodes[e].eco_id = e;
        nodes[e].energy_lmp = base_e;
        nodes[e].congestion_lmp = cong;
        nodes[e].loss_lmp = loss_comp;
        nodes[e].total_lmp = base_e + cong + loss_comp;
        nodes[e].ftr_mw = (double)er->base_capacity_mw * 0.45;
        nodes[e].cfd_mw = (er->category == ECO_CAT_VRE || er->id == 3)
                              ? (double)er->base_capacity_mw * 0.65 : 0.0;
        nodes[e].da_position_mw = (double)er->base_capacity_mw * er->supply_scale;
        nodes[e].rt_imbalance_mw = nodes[e].da_position_mw *
                                   ((er->category == ECO_CAT_VRE) ? (dp->vre_mult - 1.0) : (dp->outage_mult - 1.0) * 0.2);

        double imb_price = (nodes[e].rt_imbalance_mw < 0.0)
                               ? (nodes[e].total_lmp * 1.35) : (nodes[e].total_lmp * 0.72);
        nodes[e].imbalance_cost_usd = fabs(nodes[e].rt_imbalance_mw) * imb_price;

        se += nodes[e].energy_lmp;
        sc += nodes[e].congestion_lmp;
        sl += nodes[e].loss_lmp;
    }

    *avg_e = se / (double)PH_NUM_ECOSYSTEMS;
    *avg_c = sc / (double)PH_NUM_ECOSYSTEMS;
    *avg_l = sl / (double)PH_NUM_ECOSYSTEMS;
}

static double eval_ftr_sft_adequacy(const NodeSettlement nodes[PH_NUM_ECOSYSTEMS],
                                    const PhPolicySpec *ps) {
    double ftr_payout = 0.0;
    double cong_rent = 0.0;
    for (int e = 0; e < PH_NUM_ECOSYSTEMS; ++e) {
        int next = (e + 1) % PH_NUM_ECOSYSTEMS;
        double spread = fabs(nodes[next].congestion_lmp - nodes[e].congestion_lmp);
        ftr_payout += nodes[e].ftr_mw * spread;
        cong_rent += nodes[e].ftr_mw * spread * (0.92 + 0.16 * ps->interconnector_coord);
    }
    if (ftr_payout < 1e-6) return 1.0;
    return ph_clamp_f64(cong_rent / ftr_payout, 0.40, 1.30);
}

static double eval_capacity_clock_auction(const PhRegistry *reg, const PhDisruptionProfile *dp,
                                          const PhPolicySpec *ps) {
    double target_ucap = 0.0;
    double supply_ucap = 0.0;
    for (int e = 0; e < PH_NUM_ECOSYSTEMS; ++e) {
        const PhEcoRule *er = &reg->ecosystems[e];
        double derate = (er->profile_type == PROFILE_VARIABLE) ? 0.25 : 0.88;
        supply_ucap += (double)er->base_capacity_mw * er->supply_scale * derate;
        target_ucap += (double)er->base_capacity_mw * er->demand_scale * 0.78;
    }
    target_ucap *= (1.12 + 0.08 * ps->reserve_margin) * dp->outage_mult;
    double price = 38.0;
    for (int round = 0; round < 12; ++round) {
        double offered = supply_ucap * (0.75 + 0.008 * price);
        if (offered >= target_ucap) break;
        price += 4.5;
    }
    return price;
}

void ph_market_settlement_eval(const PhRegistry *reg, const PhModelTables *mt, int d, int m, int f,
                               int c, int p, PhMarketSettlementResult *out) {
    memset(out, 0, sizeof(*out));
    const PhDisruptionProfile *dp = &mt->disruptions[d];
    const PhMixRegime *mr = &mt->mixes[m];
    const PhFuelRegime *fr = &mt->fuels[f];
    const PhContractRule *cr = &mt->contracts[c];
    const PhPolicySpec *ps = &mt->policies[p];

    NodeSettlement nodes[PH_NUM_ECOSYSTEMS];
    double avg_e = 0.0, avg_c = 0.0, avg_l = 0.0;
    compute_75_nodal_lmps(reg, dp, fr, ps, nodes, &avg_e, &avg_c, &avg_l);

    out->lmp_energy_comp = avg_e;
    out->lmp_congestion_comp = avg_c;
    out->lmp_loss_comp = avg_l;
    out->ftr_adequacy_ratio = eval_ftr_sft_adequacy(nodes, ps);

    double cfd_net = 0.0;
    double strike = 58.0;
    double green_mwh = 0.0;
    double thermal_em = 0.0;
    double tot_imb_cost = 0.0;
    for (int e = 0; e < PH_NUM_ECOSYSTEMS; ++e) {
        const PhEcoRule *er = &reg->ecosystems[e];
        double spot = nodes[e].total_lmp;
        cfd_net += (strike - spot) * nodes[e].cfd_mw *
                   (0.25 + 0.55 * cr->price_dampener + 0.20 * ps->contract_hedge);
        tot_imb_cost += nodes[e].imbalance_cost_usd;
        if (er->emission_gco2_kwh <= 40) {
            green_mwh += (double)er->base_capacity_mw * er->supply_scale * 4.0;
        } else if (er->category == ECO_CAT_THERMAL) {
            thermal_em += (double)er->base_capacity_mw * (double)er->emission_gco2_kwh / 1000.0;
        }
    }

    out->cfd_settlement_net = cfd_net - tot_imb_cost * 0.01;
    out->capacity_clearing_kw_yr = eval_capacity_clock_auction(reg, dp, ps);
    out->carbon_auction_revenue = thermal_em * ((double)(950 - mr->emission_cap_gco2) / 25.0) *
                                  (0.3 + 0.7 * ps->emission_enforce);
    out->goo_matched_mwh = green_mwh * (0.65 + 0.35 * ((double)mr->vre_share_pct / 100.0));
}
