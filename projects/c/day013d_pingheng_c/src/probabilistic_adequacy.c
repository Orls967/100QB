#include "grid_extensions.h"

#include <math.h>
#include <string.h>

#define COPT_BINS 128

static void convolve_unit_copt(double prob[COPT_BINS], double step_mw, double cap_mw, double for_rate) {
    double next[COPT_BINS];
    memset(next, 0, sizeof(next));
    int shift = (int)(cap_mw / step_mw + 0.5);
    if (shift < 1) shift = 1;

    for (int b = 0; b < COPT_BINS; ++b) {
        if (prob[b] <= 0.0) continue;
        next[b] += prob[b] * (1.0 - for_rate);
        int b_out = b + shift;
        if (b_out >= COPT_BINS) b_out = COPT_BINS - 1;
        next[b_out] += prob[b] * for_rate;
    }
    memcpy(prob, next, sizeof(next));
}

void ph_probabilistic_adequacy_eval(const PhRegistry *reg, const PhModelTables *mt, int d, int m, int p,
                                    PhProbAdequacyResult *out) {
    memset(out, 0, sizeof(*out));
    const PhDisruptionProfile *dp = &mt->disruptions[d];
    const PhMixRegime *mr = &mt->mixes[m];
    const PhPolicySpec *ps = &mt->policies[p];

    double prob[COPT_BINS];
    memset(prob, 0, sizeof(prob));
    prob[0] = 1.0;

    double tot_inst_mw = 0.0;
    double step_mw = 150.0;
    for (int e = 0; e < PH_NUM_ECOSYSTEMS; ++e) {
        const PhEcoRule *er = &reg->ecosystems[e];
        if (er->profile_type != PROFILE_BASELOAD && er->profile_type != PROFILE_STORAGE) continue;
        double cap = (double)er->base_capacity_mw * er->supply_scale;
        if (er->category == ECO_CAT_HYDRO_GEO) cap *= dp->hydro_mult;
        double for_r = ph_clamp_f64(0.045 * dp->outage_mult * (1.0 - 0.18 * ps->reserve_margin), 0.01, 0.35);
        tot_inst_mw += cap;
        convolve_unit_copt(prob, step_mw, cap, for_r);
    }

    double vre_cap = 0.0;
    for (int e = 0; e < PH_NUM_ECOSYSTEMS; ++e) {
        if (reg->ecosystems[e].category == ECO_CAT_VRE) {
            vre_cap += (double)reg->ecosystems[e].base_capacity_mw * dp->vre_mult;
        }
    }
    double elcc_vre = vre_cap * (0.22 + 0.14 * ps->storage_boost) *
                      (1.0 - 0.20 * ((double)mr->variability_bps / 3500.0));
    double peak_load = 12500.0 * dp->demand_mult * (1.0 - 0.14 * ps->dr_peak_shave);
    double margin_mw = tot_inst_mw + elcc_vre - peak_load;

    double lolp = 0.0;
    double eens = 0.0;
    for (int b = 0; b < COPT_BINS; ++b) {
        double outage_mw = (double)b * step_mw;
        if (outage_mw > margin_mw) {
            lolp += prob[b];
            eens += prob[b] * (outage_mw - margin_mw);
        }
    }

    out->copt_lolp = ph_clamp_f64(lolp, 0.0, 1.0);
    out->copt_eens_mwh = eens * 24.0;
    out->effective_load_carrying_mw = elcc_vre;
    out->reserve_margin_pct = (peak_load > 1.0) ? (margin_mw / peak_load * 100.0) : 0.0;
}
