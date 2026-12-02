#include "grid_extensions.h"

#include <math.h>
#include <string.h>

typedef struct {
    int eco_id;
    double add_mw;
    double dist_km;
    double capex_musd;
    double ann_cong_ben_musd;
    double ann_loss_ben_musd;
    double bcr;
    int is_hvdc;
    int horizon_yr;
    int selected;
} TxCandidate;

static double compute_hvdc_vs_hvac_cost(double add_mw, double dist_km, int *out_is_hvdc) {
    double hvac_cost = add_mw * dist_km * 0.00145 + add_mw * 0.04;
    double hvdc_cost = add_mw * dist_km * 0.00095 + add_mw * 0.32;
    if (hvdc_cost < hvac_cost) {
        *out_is_hvdc = 1;
        return hvdc_cost;
    }
    *out_is_hvdc = 0;
    return hvac_cost;
}

static void rank_and_select_corridors(TxCandidate cands[PH_NUM_ECOSYSTEMS], int nc,
                                      double budget_musd) {
    for (int i = 0; i < nc; ++i) {
        for (int j = i + 1; j < nc; ++j) {
            if (cands[j].bcr > cands[i].bcr) {
                TxCandidate tmp = cands[i];
                cands[i] = cands[j];
                cands[j] = tmp;
            }
        }
    }
    double spent = 0.0;
    for (int i = 0; i < nc; ++i) {
        if (cands[i].bcr >= 0.85 && spent + cands[i].capex_musd <= budget_musd) {
            cands[i].selected = 1;
            spent += cands[i].capex_musd;
        } else {
            cands[i].selected = 0;
        }
    }
}

void ph_transmission_expansion_plan(const PhRegistry *reg, const PhModelTables *mt,
                                    int m, int k, int p, PhTransmissionPlan *out) {
    memset(out, 0, sizeof(*out));
    const PhMixRegime *mr = &mt->mixes[m];
    const PhGridCapRegime *kr = &mt->caps[k];
    const PhPolicySpec *ps = &mt->policies[p];

    double vre_ratio = (double)mr->vre_share_pct / 100.0;
    TxCandidate cands[PH_NUM_ECOSYSTEMS];
    int nc = 0;

    for (int e = 0; e < PH_NUM_ECOSYSTEMS; ++e) {
        const PhEcoRule *er = &reg->ecosystems[e];
        if (er->category != ECO_CAT_GRID_INFRA && er->category != ECO_CAT_VRE) continue;
        double need = (double)er->base_capacity_mw * (0.4 + 0.8 * vre_ratio) / kr->cap_mult;
        double threshold = (double)er->base_capacity_mw * 0.72;
        if (need > threshold) {
            TxCandidate *cd = &cands[nc++];
            cd->eco_id = e;
            cd->add_mw = (need - threshold) * (1.0 + 0.25 * ps->interconnector_coord);
            cd->dist_km = 120.0 + (double)((e * 47) % 720);
            cd->capex_musd = compute_hvdc_vs_hvac_cost(cd->add_mw, cd->dist_km, &cd->is_hvdc);
            cd->ann_cong_ben_musd = cd->add_mw * (0.18 + 0.12 * ps->nodal_relief);
            cd->ann_loss_ben_musd = cd->add_mw * ((double)er->line_loss_bps / 10000.0) * 0.45;
            cd->bcr = (cd->ann_cong_ben_musd + cd->ann_loss_ben_musd) / (cd->capex_musd * 0.075 + 1e-6);
            cd->horizon_yr = (cd->dist_km > 450.0) ? 2036 : ((cd->dist_km > 250.0) ? 2032 : 2028);
            cd->selected = 0;
        }
    }

    double budget = 18000.0 * (1.0 + 0.35 * ps->interconnector_coord);
    rank_and_select_corridors(cands, nc, budget);

    double capex = 0.0, cong_save = 0.0, loss_save = 0.0, ntc_add = 0.0;
    int expanded = 0;
    for (int i = 0; i < nc; ++i) {
        if (!cands[i].selected) continue;
        capex += cands[i].capex_musd;
        cong_save += cands[i].ann_cong_ben_musd;
        loss_save += cands[i].ann_loss_ben_musd;
        ntc_add += cands[i].add_mw;
        expanded++;
    }

    double ann_capex = capex * 0.075;
    out->capex_total_musd = capex;
    out->annual_congestion_savings_musd = cong_save;
    out->annual_loss_savings_musd = loss_save;
    out->benefit_cost_ratio = (ann_capex > 1e-6) ? ((cong_save + loss_save) / ann_capex) : 1.0;
    out->hvdc_breakeven_km = 560.0 - 55.0 * ps->interconnector_coord;
    out->recommended_ntc_add_mw = ntc_add;
    out->corridors_expanded = expanded;
}
