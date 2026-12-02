#include "grid_extensions.h"

#include <math.h>
#include <string.h>

static void sim_ets_msr_10yr(double init_cap_kt, double ann_em_kt, double cap_tightness,
                             double enf, double *out_bank_kt, double *out_msr_kt,
                             double *out_ets_price) {
    double cap = init_cap_kt * (1.12 - 0.42 * cap_tightness);
    double bank = init_cap_kt * 0.25;
    double msr = 0.0;
    double price = 28.0 + 95.0 * cap_tightness * (0.45 + 0.75 * enf);

    for (int yr = 0; yr < 10; ++yr) {
        cap *= (0.975 - 0.015 * cap_tightness);
        double em_yr = ann_em_kt * (1.0 - 0.02 * (double)yr * enf);
        double net = cap - em_yr;
        bank += net;
        if (bank > init_cap_kt * 0.35) {
            double intake = bank * 0.24;
            bank -= intake;
            msr += intake;
        } else if (bank < init_cap_kt * 0.08 && msr > 5.0) {
            double rel = msr * 0.15;
            msr -= rel;
            bank += rel;
        }
        if (bank < 0.0) {
            price *= 1.06;
            bank = 0.0;
        }
    }
    *out_bank_kt = bank;
    *out_msr_kt = msr;
    *out_ets_price = ph_clamp_f64(price, 15.0, 220.0);
}

static void sim_hourly_24x7_cfe(double green_cap_mw, double load_cap_mw, double vre_share,
                                double stor_boost, double *out_cfe_pct) {
    double matched = 0.0;
    double tot_load = 0.0;
    double stor_buf = 0.0;
    double stor_max = green_cap_mw * (0.15 + 0.25 * stor_boost);

    for (int hr = 0; hr < 24; ++hr) {
        double g_wave = 0.45 + 0.55 * sin(((double)hr - 6.0) / 12.0 * 3.14159265) * vre_share;
        if (g_wave < 0.25) g_wave = 0.25;
        double l_wave = 0.78 + 0.22 * sin(((double)hr - 8.0) / 24.0 * 6.283185307);
        double g_hr = green_cap_mw * g_wave;
        double l_hr = load_cap_mw * l_wave;

        if (g_hr >= l_hr) {
            matched += l_hr;
            stor_buf = ph_clamp_f64(stor_buf + (g_hr - l_hr) * 0.85, 0.0, stor_max);
        } else {
            double gap = l_hr - g_hr;
            double draw = (gap < stor_buf) ? gap : stor_buf;
            stor_buf -= draw;
            matched += g_hr + draw;
        }
        tot_load += l_hr;
    }
    *out_cfe_pct = ph_clamp_f64((matched / (tot_load > 1.0 ? tot_load : 1.0)) * 100.0, 10.0, 99.5);
}

void ph_carbon_goo_market_eval(const PhRegistry *reg, const PhModelTables *mt,
                               int m, int f, int p, PhCarbonGooResult *out) {
    memset(out, 0, sizeof(*out));
    const PhMixRegime *mr = &mt->mixes[m];
    const PhFuelRegime *fr = &mt->fuels[f];
    const PhPolicySpec *ps = &mt->policies[p];

    double cap_tightness = (double)(950 - mr->emission_cap_gco2) / 900.0;
    double tot_em_kt = 0.0;
    double green_mw = 0.0;
    double load_mw = 0.0;

    for (int e = 0; e < PH_NUM_ECOSYSTEMS; ++e) {
        const PhEcoRule *er = &reg->ecosystems[e];
        double cap = (double)er->base_capacity_mw * 24.0;
        if (er->category == ECO_CAT_THERMAL) {
            tot_em_kt += cap * (double)er->emission_gco2_kwh / 1e6;
        }
        if (er->emission_gco2_kwh <= 40) {
            green_mw += (double)er->base_capacity_mw * er->supply_scale;
        }
        load_mw += (double)er->base_capacity_mw * er->demand_scale;
    }

    sim_ets_msr_10yr(tot_em_kt, tot_em_kt, cap_tightness, ps->emission_enforce,
                     &out->banked_allowances_kt, &out->msr_intake_kt, &out->ets_clearing_price_usd);

    sim_hourly_24x7_cfe(green_mw, load_mw, (double)mr->vre_share_pct / 100.0,
                        ps->storage_boost, &out->cfe_24x7_match_pct);

    out->scope2_residual_gco2 = ph_clamp_f64(
        (double)mr->emission_cap_gco2 * (1.0 - out->cfe_24x7_match_pct / 120.0), 5.0, 850.0);

    double power_price = (double)fr->fuel_cost_bps / 100.0 * 1.15 + out->ets_clearing_price_usd * 0.42;
    double gas_fuel = (double)fr->fuel_cost_bps / 100.0 * 0.85;
    double coal_fuel = (double)fr->fuel_cost_bps / 100.0 * 0.52;
    out->clean_spark_spread = power_price - gas_fuel - out->ets_clearing_price_usd * 0.41;
    out->clean_dark_spread = power_price - coal_fuel - out->ets_clearing_price_usd * 0.88;
}
