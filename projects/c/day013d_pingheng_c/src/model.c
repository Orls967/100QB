#include "model.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

void ph_model_tables_init(PhModelTables *mt) {
    memset(mt, 0, sizeof(*mt));

    const PhDisruptionProfile d_init[PH_NUM_DISRUPTIONS] = {
        {0, "D0_NormalOps", 1.00, 1.00, 1.00, 1.00, 1.00, 0.00, 1.00},
        {1, "D1_PeakLoadSurge", 1.38, 0.96, 0.98, 0.92, 1.08, 0.01, 1.05},
        {2, "D2_HydroDrought", 1.04, 0.98, 0.42, 0.95, 1.12, 0.01, 1.10},
        {3, "D3_HeatWave", 1.28, 0.92, 0.72, 0.84, 1.15, 0.02, 1.18},
        {4, "D4_StormOutage", 1.06, 0.58, 1.02, 0.68, 1.05, 0.03, 1.35},
        {5, "D5_LineFailure", 1.02, 0.94, 0.96, 0.54, 1.04, 0.02, 1.25},
        {6, "D6_FuelScarcity", 1.02, 1.00, 0.95, 0.96, 1.75, 0.01, 1.12},
        {7, "D7_PriceSpike", 0.98, 1.00, 0.98, 0.94, 2.25, 0.02, 1.08},
        {8, "D8_CyberAttack", 1.08, 0.85, 0.88, 0.72, 1.18, 0.35, 1.40},
        {9, "D9_MassMaintenance", 1.12, 0.78, 0.75, 0.66, 1.35, 0.08, 1.65},
    };
    memcpy(mt->disruptions, d_init, sizeof(d_init));

    for (int m = 0; m < PH_NUM_MIX; ++m) {
        mt->mixes[m].id = m;
        snprintf(mt->mixes[m].name, sizeof(mt->mixes[m].name), "M%02d_Mix", m);
        mt->mixes[m].vre_share_pct = 10 + m * 3;                  /* 10% .. 82% */
        mt->mixes[m].inertia_floor_bps = 8500 - m * 260;          /* 8500 .. 2260 bps */
        mt->mixes[m].emission_cap_gco2 = 900 - m * 34;            /* 900 .. 84 gCO2/kWh */
        mt->mixes[m].variability_bps = 180 + m * 135;             /* 180 .. 3420 bps */
    }

    const PhFuelRegime f_init[PH_NUM_FUEL] = {
        {0, "F0_VeryLow", 1200, 0.04},
        {1, "F1_Low", 2400, 0.08},
        {2, "F2_Moderate", 4200, 0.14},
        {3, "F3_High", 7000, 0.24},
        {4, "F4_Crisis", 11200, 0.42},
    };
    memcpy(mt->fuels, f_init, sizeof(f_init));

    const PhGridCapRegime k_init[PH_NUM_CAP] = {
        {0, "K0_Constrained", 0.65, 0},
        {1, "K1_Tight", 0.82, 40},
        {2, "K2_Standard", 1.00, 90},
        {3, "K3_Expanded", 1.22, 150},
        {4, "K4_Resilient", 1.45, 220},
    };
    memcpy(mt->caps, k_init, sizeof(k_init));

    const PhContractRule c_init[PH_NUM_CONTRACT] = {
        {0, "C0_SpotOnly", 0.00, 2000, 120, 0},
        {1, "C1_BilateralPPA", 0.35, 6500, 240, 150},
        {2, "C2_CfDTwoWay", 0.50, 7200, 200, 180},
        {3, "C3_FirmCapacity", 0.45, 8800, 320, 260},
        {4, "C4_AncillaryBundled", 0.40, 8000, 180, 320},
    };
    memcpy(mt->contracts, c_init, sizeof(c_init));

    const PhPolicySpec p_init[PH_NUM_POLICIES] = {
        {0, "P0_NoIntervention", 0.00, 0.00, 0.00, 0.00, 0.00, 0.00, 0.00},
        {1, "P1_NodalPricing", 0.85, 0.05, 0.05, 0.10, 0.00, 0.00, 0.10},
        {2, "P2_LongTermContracts", 0.05, 0.90, 0.05, 0.00, 0.05, 0.10, 0.05},
        {3, "P3_StorageIncentive", 0.10, 0.05, 0.90, 0.05, 0.05, 0.10, 0.05},
        {4, "P4_DemandResponse", 0.15, 0.05, 0.10, 0.90, 0.00, 0.05, 0.05},
        {5, "P5_EmissionCap", 0.05, 0.10, 0.10, 0.05, 0.92, 0.00, 0.05},
        {6, "P6_CapacityReserve", 0.05, 0.15, 0.10, 0.05, 0.00, 0.90, 0.10},
        {7, "P7_CrossRegionCoord", 0.25, 0.10, 0.05, 0.05, 0.00, 0.15, 0.92},
        {8, "P8_BalancedPackage", 0.55, 0.55, 0.60, 0.55, 0.50, 0.55, 0.60},
    };
    memcpy(mt->policies, p_init, sizeof(p_init));
}

void ph_model_decode_scenario(int32_t scenario_id, int *d, int *m, int *f, int *k, int *c, int *p) {
    int32_t x = scenario_id;
    *p = x % PH_NUM_POLICIES;
    x /= PH_NUM_POLICIES;
    *c = x % PH_NUM_CONTRACT;
    x /= PH_NUM_CONTRACT;
    *k = x % PH_NUM_CAP;
    x /= PH_NUM_CAP;
    *f = x % PH_NUM_FUEL;
    x /= PH_NUM_FUEL;
    *m = x % PH_NUM_MIX;
    x /= PH_NUM_MIX;
    *d = x % PH_NUM_DISRUPTIONS;
}

int32_t ph_model_encode_scenario(int d, int m, int f, int k, int c, int p) {
    return (((((d * PH_NUM_MIX + m) * PH_NUM_FUEL + f) * PH_NUM_CAP + k) * PH_NUM_CONTRACT + c) *
            PH_NUM_POLICIES +
            p);
}

double ph_model_simulate_1620_steps(const PhModelTables *mt, int d, int m, int f, int k, int c, int p,
                                    double *out_peak_congestion, double *out_freq_dev_hz,
                                    double *out_peak_load_ratio, double *out_price_var) {
    const PhDisruptionProfile *dp = &mt->disruptions[d];
    const PhMixRegime *mr = &mt->mixes[m];
    const PhFuelRegime *fr = &mt->fuels[f];
    const PhGridCapRegime *kr = &mt->caps[k];
    const PhContractRule *cr = &mt->contracts[c];
    const PhPolicySpec *ps = &mt->policies[p];

    const double base_cap = kr->cap_mult * dp->line_cap_mult * (1.0 + 0.18 * ps->interconnector_coord);
    const double vre_share = (double)mr->vre_share_pct / 100.0;
    const double dr_factor = 1.0 - 0.18 * ps->dr_peak_shave;
    const double nodal_damp = 1.0 - 0.28 * ps->nodal_relief;
    const double hedge_damp = (1.0 - cr->price_dampener) * (1.0 - 0.45 * ps->contract_hedge);
    const double inertia_eff = ((double)mr->inertia_floor_bps / 10000.0) + 0.18 * ps->reserve_margin +
                               0.12 * ps->storage_boost;

    double sum_cong = 0.0;
    double peak_cong = 0.0;
    double max_freq_dev = 0.0;
    double max_load_ratio = 0.0;
    double price_mean = 0.0;
    double price_m2 = 0.0;

    /* 1620 time steps representing synthetic 15-min / sub-hourly intervals */
    for (int t = 0; t < PH_NUM_STEPS; ++t) {
        double phase = (double)(t % 96) / 96.0 * 6.283185307179586;
        double diurnal = 1.0 + 0.26 * sin(phase - 1.1) + 0.09 * cos(2.0 * phase);
        double vre_wave = 0.72 + 0.28 * sin(phase + 0.4) * ((double)mr->variability_bps / 3500.0);
        double load_t = dp->demand_mult * diurnal * (1.0 - 0.22 * ps->dr_peak_shave * (diurnal > 1.05 ? 1.0 : 0.0));
        double avail_t = (1.0 - vre_share) * dp->hydro_mult * (1.0 + 0.12 * ps->reserve_margin) +
                         vre_share * dp->vre_mult * vre_wave + 0.10 * ps->storage_boost;
        double imbalance = load_t - avail_t;
        if (imbalance < 0.0) imbalance = -imbalance * 0.35;

        double cong_t = (load_t / (base_cap > 0.20 ? base_cap : 0.20)) * nodal_damp * dr_factor * 0.45 +
                        imbalance * 0.25 + dp->cyber_noise * 0.20;
        if (cong_t > peak_cong) peak_cong = cong_t;
        sum_cong += cong_t;

        double load_rat = load_t / (avail_t + 0.35);
        if (load_rat > max_load_ratio) max_load_ratio = load_rat;

        double freq_dev = (imbalance * 0.42 + dp->outage_mult * 0.06) / (inertia_eff > 0.25 ? inertia_eff : 0.25);
        if (freq_dev > max_freq_dev) max_freq_dev = freq_dev;

        double price_t = (double)fr->fuel_cost_bps / 1000.0 * dp->fuel_mult *
                         (1.0 + 0.6 * cong_t) * hedge_damp * (1.0 + 0.15 * ps->emission_enforce);
        double delta = price_t - price_mean;
        price_mean += delta / (double)(t + 1);
        price_m2 += delta * (price_t - price_mean);
    }

    if (out_peak_congestion) *out_peak_congestion = peak_cong;
    if (out_freq_dev_hz) *out_freq_dev_hz = max_freq_dev;
    if (out_peak_load_ratio) *out_peak_load_ratio = max_load_ratio;
    if (out_price_var) *out_price_var = price_m2 / (double)PH_NUM_STEPS;
    return sum_cong / (double)PH_NUM_STEPS;
}
