#include "grid_extensions.h"

#include <math.h>
#include <string.h>

typedef struct {
    int eco_id;
    double installed_mw;
    double ucap_mw;
    double derate_factor;
    double strategic_res_mw;
} AdequacyClass;

static void compute_ucap_classes(const PhRegistry *reg, const PhDisruptionProfile *dp,
                                 const PhPolicySpec *ps, AdequacyClass cls[PH_NUM_ECOSYSTEMS],
                                 double *out_firm, double *out_peak) {
    double firm = 0.0;
    double peak = 0.0;
    for (int e = 0; e < PH_NUM_ECOSYSTEMS; ++e) {
        const PhEcoRule *er = &reg->ecosystems[e];
        double inst = (double)er->base_capacity_mw * er->supply_scale;
        double derate = 0.88;
        if (er->profile_type == PROFILE_VARIABLE) derate = 0.24;
        else if (er->category == ECO_CAT_HYDRO_GEO) derate = 0.85 * dp->hydro_mult;
        else if (er->category == ECO_CAT_STORAGE) derate = 0.72 + 0.15 * ps->storage_boost;

        cls[e].eco_id = e;
        cls[e].installed_mw = inst;
        cls[e].derate_factor = derate;
        cls[e].ucap_mw = inst * derate;
        cls[e].strategic_res_mw = cls[e].ucap_mw * (0.18 * ps->reserve_margin);

        firm += cls[e].ucap_mw + cls[e].strategic_res_mw;
        peak += (double)er->base_capacity_mw * er->demand_scale * 0.65;
    }
    *out_firm = firm;
    *out_peak = peak * dp->demand_mult * (1.0 - 0.14 * ps->dr_peak_shave);
}

double ph_capacity_adequacy_target(const PhRegistry *reg, const PhModelTables *mt, int d, int p) {
    const PhDisruptionProfile *dp = &mt->disruptions[d];
    const PhPolicySpec *ps = &mt->policies[p];

    AdequacyClass cls[PH_NUM_ECOSYSTEMS];
    double firm_sum = 0.0, peak_sum = 0.0;
    compute_ucap_classes(reg, dp, ps, cls, &firm_sum, &peak_sum);
    return (firm_sum - peak_sum) / (peak_sum > 1.0 ? peak_sum : 1.0) * 100.0;
}
