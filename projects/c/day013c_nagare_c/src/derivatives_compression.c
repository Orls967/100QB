#include "derivatives_compression.h"

#include <math.h>
#include <string.h>

static double clamp_dc(double v, double lo, double hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static double segment_compression_tolerance(const NgEcoRule *er) {
    if (er->id == 16 || er->id == 17) return 0.92;
    if (er->id == 15 || er->id == 19) return 0.85;
    return 0.72;
}

static double multilateral_cycle_count(double comp_eff, int num_segments) {
    return comp_eff * (double)num_segments * 12.0;
}

NgCompressionReport ng_derivatives_compression_eval(const NgRegistry *reg, const NgModelTables *mt,
                                                    int m, int p) {
    NgCompressionReport rep;
    memset(&rep, 0, sizeof(rep));

    const NgContractRule *mr = &mt->contracts[m];
    const NgPolicySpec *ps = &mt->policies[p];

    double gross = 0.0;
    double tol_weighted_eff = 0.0;
    double base_eff = clamp_dc(0.22 + mr->netting_boost * 0.55 + ps->netting_boost * 0.42, 0.15, 0.78);

    int seg_cnt = 0;
    for (int e = 15; e <= 24; ++e) {
        const NgEcoRule *er = &reg->ecosystems[e];
        double seg_g = 100.0 * er->liquidity_scale * (1.0 + er->netting_affinity);
        double tol = segment_compression_tolerance(er);
        gross += seg_g;
        tol_weighted_eff += seg_g * base_eff * tol;
        seg_cnt++;
    }

    double comp_eff = (gross > 1e-9) ? clamp_dc(tol_weighted_eff / gross, 0.10, 0.80) : base_eff;
    rep.gross_notional = gross;
    rep.compressed_notional = gross * (1.0 - comp_eff);
    rep.compression_ratio = comp_eff;
    rep.delta_residual_bps = (1.0 - comp_eff) * 18.0;
    rep.cycles_eliminated = (int)multilateral_cycle_count(comp_eff, seg_cnt);
    return rep;
}
