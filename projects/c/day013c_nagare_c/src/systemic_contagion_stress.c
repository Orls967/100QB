#include "systemic_contagion_stress.h"

#include <math.h>
#include <string.h>

static double clamp_sc(double v, double lo, double hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static double compute_direct_default_channel(const NgEcoRule *er, const NgDisruptionProfile *dp,
                                             const NgPolicySpec *ps) {
    double raw = (er->default_loss_bps / 10000.0) * dp->default_mult;
    double damp = 1.0 - 0.30 * ps->buffer_pool_boost - 0.12 * ps->exposure_strictness;
    return clamp_sc(raw * clamp_sc(damp, 0.35, 1.0), 0.0, 0.45);
}

static double compute_repo_spillover_channel(const NgEcoRule *er, const NgDisruptionProfile *dp,
                                             const NgPolicySpec *ps) {
    double tenor_w = (er->tenor_days <= 30) ? 0.14 : ((er->tenor_days <= 180) ? 0.09 : 0.06);
    double raw = (1.0 - dp->liquidity_shock) * tenor_w;
    double damp = 1.0 - 0.35 * ps->repo_backstop - 0.18 * ps->collateral_upgrade;
    return clamp_sc(raw * clamp_sc(damp, 0.25, 1.0), 0.0, 0.35);
}

static double compute_fire_sale_channel(const NgEcoRule *er, const NgQualityRegime *qr,
                                        const NgPolicySpec *ps) {
    double tier_mult = 0.65 + 0.18 * (double)er->collateral_tier;
    double raw = (qr->base_haircut_bps / 20000.0) * tier_mult;
    double damp = 1.0 - 0.40 * ps->haircut_cap_dampener;
    return clamp_sc(raw * clamp_sc(damp, 0.30, 1.0), 0.0, 0.35);
}

static double compute_rtgs_withholding_channel(const NgEcoRule *er, const NgDisruptionProfile *dp,
                                               const NgPolicySpec *ps) {
    double raw = dp->rtgs_congestion * er->rtgs_dependency * 0.12;
    double damp = 1.0 - 0.25 * ps->latency_relief - 0.15 * ps->netting_boost;
    return clamp_sc(raw * clamp_sc(damp, 0.35, 1.0), 0.0, 0.25);
}

static void propagate_network_rounds(const NgPairTable *pt, const NgDisruptionProfile *dp,
                                     const NgPolicySpec *ps, double eco_stress[NG_NUM_ECOSYSTEMS],
                                     int rounds) {
    double damp = 1.0 - 0.25 * ps->netting_boost - 0.15 * ps->buffer_pool_boost;
    damp = clamp_sc(damp, 0.35, 1.0);

    for (int round = 0; round < rounds; ++round) {
        double next_s[NG_NUM_ECOSYSTEMS];
        for (int i = 0; i < NG_NUM_ECOSYSTEMS; ++i) {
            double spill = 0.0;
            for (int j = 0; j < NG_NUM_ECOSYSTEMS; ++j) {
                if (i == j) continue;
                spill += eco_stress[j] * pt->eco_aff[j][i] * 0.008 * dp->contagion_amp;
            }
            next_s[i] = fmin(1.0, eco_stress[i] + spill * damp);
        }
        for (int i = 0; i < NG_NUM_ECOSYSTEMS; ++i) eco_stress[i] = next_s[i];
    }
}

NgSystemicContagionReport ng_systemic_contagion_run(const NgRegistry *reg, const NgPairTable *pt,
                                                    const NgModelTables *mt, int d, int q, int p) {
    NgSystemicContagionReport rep;
    memset(&rep, 0, sizeof(rep));

    const NgDisruptionProfile *dp = &mt->disruptions[d];
    const NgQualityRegime *qr = &mt->qualities[q];
    const NgPolicySpec *ps = &mt->policies[p];

    double eco_stress[NG_NUM_ECOSYSTEMS];
    double total_val = 0.0;
    for (int e = 0; e < NG_NUM_ECOSYSTEMS; ++e) {
        const NgEcoRule *er = &reg->ecosystems[e];
        double v = 100.0 * er->liquidity_scale;
        total_val += v;
        double d_loss = compute_direct_default_channel(er, dp, ps);
        double r_spill = compute_repo_spillover_channel(er, dp, ps);
        double f_sale = compute_fire_sale_channel(er, qr, ps);
        double rtgs_w = compute_rtgs_withholding_channel(er, dp, ps);

        rep.direct_default_loss += v * d_loss;
        rep.repo_freeze_spillover += v * r_spill;
        rep.fire_sale_markdown += v * f_sale;
        rep.rtgs_withholding_drag += v * rtgs_w;
        eco_stress[e] = d_loss + r_spill + f_sale + rtgs_w;
    }

    propagate_network_rounds(pt, dp, ps, eco_stress, 4);

    for (int e = 0; e < NG_NUM_ECOSYSTEMS; ++e) {
        if (eco_stress[e] > 0.25) rep.distressed_ecosystems++;
    }

    double sum_loss = rep.direct_default_loss + rep.repo_freeze_spillover +
                      rep.fire_sale_markdown + rep.rtgs_withholding_drag;
    rep.total_systemic_loss_pct = (total_val > 1e-9) ? (sum_loss / total_val) * 100.0 : 0.0;
    return rep;
}
