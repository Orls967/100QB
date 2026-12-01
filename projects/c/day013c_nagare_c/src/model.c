#include "model.h"

#include <math.h>
#include <stdio.h>

void ng_model_tables_init(NgModelTables *mt) {
    static const NgDisruptionProfile kDis[NG_NUM_DISRUPTIONS] = {
        {0, "D0_BaselineNormal",    1.00,   0.0, 1.00, 0.02, 0.08},
        {1, "D1_RepoFreeze",        0.74, 240.0, 1.45, 0.18, 0.34},
        {2, "D2_CollateralDowngrade",0.86, 520.0, 1.65, 0.14, 0.38},
        {3, "D3_CcpMarginSpike",    0.82, 410.0, 1.55, 0.22, 0.42},
        {4, "D4_RtgsOutage",        0.78, 160.0, 1.30, 0.62, 0.36},
        {5, "D5_FxSwapSqueeze",     0.79, 290.0, 1.42, 0.25, 0.39},
        {6, "D6_SovereignStress",   0.80, 480.0, 1.72, 0.20, 0.46},
        {7, "D7_BankRunSynthetic",  0.68, 360.0, 1.88, 0.34, 0.54},
        {8, "D8_FireSaleCascade",   0.71, 640.0, 2.10, 0.28, 0.64},
        {9, "D9_SystemicCompound",  0.62, 760.0, 2.45, 0.52, 0.78}
    };
    for (int i = 0; i < NG_NUM_DISRUPTIONS; ++i) mt->disruptions[i] = kDis[i];

    for (int q = 0; q < NG_NUM_QUALITIES; ++q) {
        NgQualityRegime *qr = &mt->qualities[q];
        qr->id = q;
        snprintf(qr->name, sizeof(qr->name), "Q%02d", q);
        qr->grade_floor = 95.0 - (double)q * 4.5;
        qr->base_haircut_bps = 50.0 + (double)q * 235.0;
        qr->volatility_bps = 80.0 + (double)q * 155.0;
        qr->tier1_share = 0.95 - (double)q * 0.04;
    }

    static const NgFundingRegime kFund[NG_NUM_FUNDING] = {
        {0, "F0_Accommodative",  50.0, 0.96},
        {1, "F1_Neutral",       200.0, 1.00},
        {2, "F2_Tight",         425.0, 1.06},
        {3, "F3_Stressed",      700.0, 1.14},
        {4, "F4_CrisisSpread", 1150.0, 1.24}
    };
    for (int i = 0; i < NG_NUM_FUNDING; ++i) mt->fundings[i] = kFund[i];

    static const NgCapacityRegime kCap[NG_NUM_CAPACITIES] = {
        {0, "K0_Constrained", 0.68, 0.58},
        {1, "K1_Moderate",    0.85, 0.78},
        {2, "K2_Standard",    1.00, 1.00},
        {3, "K3_Expanded",    1.20, 1.18},
        {4, "K4_Elastic",     1.42, 1.36}
    };
    for (int i = 0; i < NG_NUM_CAPACITIES; ++i) mt->capacities[i] = kCap[i];

    static const NgContractRule kCon[NG_NUM_CONTRACTS] = {
        {0, "M0_Uncollateralized",   0.00, 1.32, 0.12, 0.02},
        {1, "M1_BilateralCsa",       0.12, 1.00, 0.30, 0.06},
        {2, "M2_CentralCleared",     0.34, 0.78, 0.38, 0.11},
        {3, "M3_RingFenced",         0.16, 0.84, 0.56, 0.09},
        {4, "M4_CountercyclicalCap", 0.26, 0.70, 0.34, 0.12}
    };
    for (int i = 0; i < NG_NUM_CONTRACTS; ++i) mt->contracts[i] = kCon[i];

    static const NgPolicySpec kPol[NG_NUM_POLICIES] = {
        {0, "P0_LaissezFaire",       0.00, 0.00, 0.00, 0.00, 0.00, 0.00, 0.00, 0.00},
        {1, "P1_CentralBankRepo",    0.34, 0.04, 0.10, 0.02, 0.06, 0.12, 0.04, 0.14},
        {2, "P2_MultilateralNetting",0.04, 0.38, 0.08, 0.04, 0.05, 0.06, 0.02, 0.16},
        {3, "P3_HaircutFloor",       0.06, 0.06, 0.42, 0.06, 0.08, 0.10, 0.02, 0.08},
        {4, "P4_ExposureCap",        0.02, 0.08, 0.12, 0.48, 0.04, 0.02, 0.02, 0.04},
        {5, "P5_MarginBuffer",       0.08, 0.06, 0.14, 0.08, 0.36, 0.06, 0.02, 0.10},
        {6, "P6_CollateralUpgrade",  0.12, 0.10, 0.24, 0.04, 0.06, 0.38, 0.04, 0.10},
        {7, "P7_EmergencySwapLine",  0.16, 0.08, 0.12, 0.02, 0.06, 0.08, 0.44, 0.18},
        {8, "P8_BalancedPackage",    0.26, 0.24, 0.28, 0.12, 0.20, 0.22, 0.24, 0.28}
    };
    for (int i = 0; i < NG_NUM_POLICIES; ++i) mt->policies[i] = kPol[i];
}

void ng_model_decode_scenario(int32_t scenario_id, int *d, int *q, int *f, int *k, int *m, int *p) {
    int32_t x = scenario_id;
    *p = x % NG_NUM_POLICIES; x /= NG_NUM_POLICIES;
    *m = x % NG_NUM_CONTRACTS; x /= NG_NUM_CONTRACTS;
    *k = x % NG_NUM_CAPACITIES; x /= NG_NUM_CAPACITIES;
    *f = x % NG_NUM_FUNDING; x /= NG_NUM_FUNDING;
    *q = x % NG_NUM_QUALITIES; x /= NG_NUM_QUALITIES;
    *d = x % NG_NUM_DISRUPTIONS;
}

double ng_model_simulate_1290_steps(const NgModelTables *mt, int d, int q, int f, int k, int m, int p,
                                    double *out_peak_stress, double *out_avg_latency) {
    const NgDisruptionProfile *dp = &mt->disruptions[d];
    const NgQualityRegime *qr = &mt->qualities[q];
    const NgFundingRegime *fr = &mt->fundings[f];
    const NgCapacityRegime *kr = &mt->capacities[k];
    const NgContractRule *mr = &mt->contracts[m];
    const NgPolicySpec *ps = &mt->policies[p];

    double stress = 0.05 + (1.0 - dp->liquidity_shock) * 0.65 + (qr->base_haircut_bps / 10000.0) * 0.45;
    double damp = 1.0 - 0.35 * ps->repo_backstop - 0.25 * ps->haircut_cap_dampener - 0.20 * ps->buffer_pool_boost;
    if (damp < 0.25) damp = 0.25;
    double cap_factor = kr->capacity_mult * (1.0 + 0.18 * ps->latency_relief);
    double sum_stress = 0.0;
    double peak_stress = 0.0;
    double sum_lat = 0.0;

    for (int t = 0; t < NG_TIME_STEPS; ++t) {
        double phase = (double)t * (6.28318530717958647692 / (double)NG_TIME_STEPS);
        double intraday = 0.04 * sin(phase * 3.0) + 0.02 * cos(phase * 7.0);
        double shock_pulse = (t >= 320 && t <= 640) ? (1.0 - dp->liquidity_shock) * 0.42 : 0.08 * (1.0 - dp->liquidity_shock);
        double decay = 0.94 * stress + 0.06 * (shock_pulse * damp + (fr->spread_bps / 2500.0) * 0.25 + intraday);
        stress = decay * (1.0 - 0.10 * mr->loss_dampener * 0.1);
        if (stress < 0.01) stress = 0.01;
        if (stress > 1.0) stress = 1.0;
        if (stress > peak_stress) peak_stress = stress;
        sum_stress += stress;
        double lat = (1.0 + dp->rtgs_congestion * 3.2 + stress * 1.4) / cap_factor;
        sum_lat += lat;
    }

    if (out_peak_stress) *out_peak_stress = peak_stress;
    if (out_avg_latency) *out_avg_latency = sum_lat / (double)NG_TIME_STEPS;
    return sum_stress / (double)NG_TIME_STEPS;
}

void ng_model_simulate_phases(const NgModelTables *mt, int d, int q, int f, int k, int m, int p,
                              NgIntradayPhases *out) {
    const NgDisruptionProfile *dp = &mt->disruptions[d];
    const NgQualityRegime *qr = &mt->qualities[q];
    const NgFundingRegime *fr = &mt->fundings[f];
    const NgCapacityRegime *kr = &mt->capacities[k];
    const NgContractRule *mr = &mt->contracts[m];
    const NgPolicySpec *ps = &mt->policies[p];

    double stress = 0.05 + (1.0 - dp->liquidity_shock) * 0.65 + (qr->base_haircut_bps / 10000.0) * 0.45;
    double damp = 1.0 - 0.35 * ps->repo_backstop - 0.25 * ps->haircut_cap_dampener - 0.20 * ps->buffer_pool_boost;
    if (damp < 0.25) damp = 0.25;
    double cap_factor = kr->capacity_mult * (1.0 + 0.18 * ps->latency_relief);

    double s_pre = 0.0, s_pk = 0.0, s_rec = 0.0;
    double l_pre = 0.0, l_pk = 0.0, l_rec = 0.0;
    double max_s = 0.0;
    int max_t = 0;
    int half_life = 0;

    for (int t = 0; t < NG_TIME_STEPS; ++t) {
        double phase = (double)t * (6.28318530717958647692 / (double)NG_TIME_STEPS);
        double intraday = 0.04 * sin(phase * 3.0) + 0.02 * cos(phase * 7.0);
        double shock_pulse = (t >= 320 && t <= 640) ? (1.0 - dp->liquidity_shock) * 0.42 : 0.08 * (1.0 - dp->liquidity_shock);
        double decay = 0.94 * stress + 0.06 * (shock_pulse * damp + (fr->spread_bps / 2500.0) * 0.25 + intraday);
        stress = decay * (1.0 - 0.10 * mr->loss_dampener * 0.1);
        if (stress < 0.01) stress = 0.01;
        if (stress > 1.0) stress = 1.0;

        double lat = (1.0 + dp->rtgs_congestion * 3.2 + stress * 1.4) / cap_factor;
        if (t < 320) {
            s_pre += stress;
            l_pre += lat;
        } else if (t <= 640) {
            s_pk += stress;
            l_pk += lat;
        } else {
            s_rec += stress;
            l_rec += lat;
        }
        if (stress > max_s) {
            max_s = stress;
            max_t = t;
        }
        if (t > 640 && half_life == 0 && stress <= max_s * 0.55) {
            half_life = t - max_t;
        }
    }

    out->pre_shock_stress = s_pre / 320.0;
    out->peak_shock_stress = s_pk / 321.0;
    out->recovery_stress = s_rec / (double)(NG_TIME_STEPS - 641);
    out->pre_shock_latency = l_pre / 320.0;
    out->peak_shock_latency = l_pk / 321.0;
    out->recovery_latency = l_rec / (double)(NG_TIME_STEPS - 641);
    out->half_life_steps = (half_life > 0) ? half_life : (NG_TIME_STEPS - 640);
}

int ng_model_verify_tables(const NgModelTables *mt) {
    for (int d = 0; d < NG_NUM_DISRUPTIONS; ++d) {
        if (mt->disruptions[d].liquidity_shock <= 0.0 || mt->disruptions[d].liquidity_shock > 1.0) return 0;
        if (mt->disruptions[d].default_mult < 1.0) return 0;
    }
    for (int q = 0; q < NG_NUM_QUALITIES; ++q) {
        if (mt->qualities[q].base_haircut_bps <= 0.0) return 0;
        if (q > 0 && mt->qualities[q].base_haircut_bps <= mt->qualities[q - 1].base_haircut_bps) return 0;
    }
    for (int f = 0; f < NG_NUM_FUNDING; ++f) {
        if (f > 0 && mt->fundings[f].spread_bps <= mt->fundings[f - 1].spread_bps) return 0;
    }
    for (int k = 0; k < NG_NUM_CAPACITIES; ++k) {
        if (k > 0 && mt->capacities[k].capacity_mult <= mt->capacities[k - 1].capacity_mult) return 0;
    }
    for (int m = 0; m < NG_NUM_CONTRACTS; ++m) {
        if (mt->contracts[m].margin_buffer_req <= 0.0) return 0;
    }
    for (int p = 0; p < NG_NUM_POLICIES; ++p) {
        if (mt->policies[p].id != p) return 0;
    }
    return 1;
}
