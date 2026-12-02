#include "grid_extensions.h"

#include <math.h>
#include <string.h>

typedef struct {
    int eco_id;
    double power_mw;
    double energy_mwh;
    double rte;
    double soc_mwh;
    double deg_cost_usd_mwh;
    double duration_hr;
} StorageAsset;

static void init_storage_portfolio(const PhRegistry *reg, StorageAsset assets[PH_NUM_ECOSYSTEMS],
                                   int *out_na) {
    int na = 0;
    for (int e = 0; e < PH_NUM_ECOSYSTEMS; ++e) {
        const PhEcoRule *er = &reg->ecosystems[e];
        if (er->profile_type != PROFILE_STORAGE) continue;
        StorageAsset *a = &assets[na++];
        a->eco_id = e;
        a->power_mw = (double)er->base_capacity_mw * 36.0;
        if (e == 19) {
            a->duration_hr = 48.0;
            a->rte = 0.42;
            a->deg_cost_usd_mwh = 4.5;
        } else if (e == 23) {
            a->duration_hr = 0.5;
            a->rte = 0.91;
            a->deg_cost_usd_mwh = 1.2;
        } else if (e == 6) {
            a->duration_hr = 10.0;
            a->rte = 0.78;
            a->deg_cost_usd_mwh = 1.8;
        } else if (e == 24 || e == 25) {
            a->duration_hr = 16.0;
            a->rte = 0.68;
            a->deg_cost_usd_mwh = 2.4;
        } else {
            a->duration_hr = 4.0;
            a->rte = 0.86;
            a->deg_cost_usd_mwh = 6.2;
        }
        a->energy_mwh = a->power_mw * a->duration_hr;
        a->soc_mwh = a->energy_mwh * 0.50;
    }
    *out_na = na;
}

static void sim_24h_storage_arbitrage(StorageAsset *assets, int na, const PhDisruptionProfile *dp,
                                      const PhMixRegime *mr, const PhPolicySpec *ps,
                                      double *out_tot_mwh, double *out_avg_rte) {
    double tot_e = 0.0;
    double sum_rte = 0.0;
    double vre_f = (double)mr->vre_share_pct / 100.0;

    for (int i = 0; i < na; ++i) {
        tot_e += assets[i].energy_mwh;
        sum_rte += assets[i].rte;
        for (int hr = 0; hr < 24; ++hr) {
            double price_sig = -cos(((double)hr - 3.0) / 24.0 * 6.283185307);
            double spread_ok = (fabs(price_sig) * 45.0 > assets[i].deg_cost_usd_mwh);
            if (!spread_ok) continue;
            if (price_sig < -0.15) {
                double chg = assets[i].power_mw * (0.4 + 0.4 * vre_f + 0.2 * ps->storage_boost);
                assets[i].soc_mwh = ph_clamp_f64(assets[i].soc_mwh + chg * sqrt(assets[i].rte),
                                                 0.05 * assets[i].energy_mwh, 0.95 * assets[i].energy_mwh);
            } else if (price_sig > 0.25) {
                double dis = assets[i].power_mw * (0.5 + 0.3 * ps->storage_boost) * dp->demand_mult;
                assets[i].soc_mwh = ph_clamp_f64(assets[i].soc_mwh - dis / sqrt(assets[i].rte),
                                                 0.05 * assets[i].energy_mwh, 0.95 * assets[i].energy_mwh);
            }
        }
    }
    *out_tot_mwh = tot_e * (1.0 + 0.35 * ps->storage_boost);
    *out_avg_rte = (na > 0) ? (sum_rte / (double)na - 0.02 * dp->cyber_noise) : 0.78;
}

void ph_storage_flex_eval(const PhRegistry *reg, const PhModelTables *mt, int d, int m, int p,
                          PhStorageFlexMetrics *out) {
    memset(out, 0, sizeof(*out));
    const PhDisruptionProfile *dp = &mt->disruptions[d];
    const PhMixRegime *mr = &mt->mixes[m];
    const PhPolicySpec *ps = &mt->policies[p];

    StorageAsset assets[PH_NUM_ECOSYSTEMS];
    int na = 0;
    init_storage_portfolio(reg, assets, &na);

    double v2g = 0.0, h2 = 0.0, dr = 0.0, therm = 0.0;
    for (int i = 0; i < PH_NUM_ENTITIES; ++i) {
        const PhEntity *ent = &reg->entities[i];
        if (ent->eco_id == 22) v2g += (double)ent->capacity_mw * 0.45;
        if (ent->eco_id == 18) h2 += (double)ent->capacity_mw * 0.65;
        if (ent->eco_id == 26 || ent->eco_id == 27) dr += (double)ent->capacity_mw * 0.35;
        if (ent->eco_id == 24) therm += (double)ent->storage_cap_mwh;
    }

    sim_24h_storage_arbitrage(assets, na, dp, mr, ps, &out->total_storage_mwh, &out->roundtrip_eff_avg);
    out->v2g_available_mw = v2g * (1.0 + 0.25 * ps->dr_peak_shave);
    out->h2_electrolyzer_load_mw = h2 * (0.60 + 0.40 * ((double)mr->vre_share_pct / 100.0));
    out->dr_shave_potential_mw = dr * (1.0 + 0.45 * ps->dr_peak_shave);
    out->thermal_shift_mwh = therm * (1.0 + 0.35 * ps->storage_boost);
}
