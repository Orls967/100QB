#include "clearing_waterfall.h"

#include <math.h>
#include <string.h>

static double consume_layer(double *remaining_loss, double layer_cap) {
    if (*remaining_loss <= 0.0 || layer_cap <= 0.0) return 0.0;
    double used = (*remaining_loss < layer_cap) ? *remaining_loss : layer_cap;
    *remaining_loss -= used;
    return used;
}

NgWaterfallResult ng_clearing_waterfall_run(const NgRegistry *reg, const NgModelTables *mt,
                                            int d, int m, int p, int num_defaulters) {
    NgWaterfallResult res;
    memset(&res, 0, sizeof(res));

    const NgDisruptionProfile *dp = &mt->disruptions[d];
    const NgContractRule *mr = &mt->contracts[m];
    const NgPolicySpec *ps = &mt->policies[p];

    if (num_defaulters < 1) num_defaulters = 1;
    if (num_defaulters > 12) num_defaulters = 12;

    double total_exposure = 0.0;
    for (int e = 0; e < NG_NUM_ECOSYSTEMS; ++e) {
        total_exposure += 100.0 * reg->ecosystems[e].liquidity_scale;
    }

    double loss_rate = 0.008 * dp->default_mult * mr->loss_dampener * (1.0 - 0.25 * ps->haircut_cap_dampener);
    double gross_loss = total_exposure * loss_rate * (0.45 + 0.18 * (double)num_defaulters);

    double defaulter_im_cap = total_exposure * (mr->margin_buffer_req * 0.25) * ((double)num_defaulters / 12.0);
    double defaulter_df_cap = total_exposure * 0.012 * ((double)num_defaulters / 12.0);
    double sitg_cap = total_exposure * (0.006 + 0.004 * ps->buffer_pool_boost);
    double mutual_df_cap = total_exposure * (0.028 + 0.018 * ps->buffer_pool_boost);
    double assess_cap = total_exposure * 0.024;
    double vmgh_cap = total_exposure * 0.030;

    double rem = gross_loss;
    res.defaulter_im_used = consume_layer(&rem, defaulter_im_cap);
    res.defaulter_df_used = consume_layer(&rem, defaulter_df_cap);
    res.ccp_sitg_used = consume_layer(&rem, sitg_cap);
    res.mutualized_df_used = consume_layer(&rem, mutual_df_cap);
    res.assessment_called = consume_layer(&rem, assess_cap);
    res.vmgh_haircut_loss = consume_layer(&rem, vmgh_cap);
    res.uncovered_residual = rem;
    res.waterfall_exhausted = (rem > 1e-6) ? 1 : 0;
    return res;
}

double ng_clearing_cover2_adequacy(const NgRegistry *reg, const NgModelTables *mt, int d, int m, int p) {
    NgWaterfallResult r2 = ng_clearing_waterfall_run(reg, mt, d, m, p, 2);
    double total_resources = r2.defaulter_im_used + r2.defaulter_df_used + r2.ccp_sitg_used + r2.mutualized_df_used;
    double total_loss = total_resources + r2.assessment_called + r2.vmgh_haircut_loss + r2.uncovered_residual;
    if (total_loss <= 1e-12) return 2.0;
    return total_resources / total_loss;
}

int ng_clearing_waterfall_sweep(const NgRegistry *reg, const NgModelTables *mt, int m, int p) {
    int non_exhausted = 0;
    for (int d = 0; d < NG_NUM_DISRUPTIONS; ++d) {
        for (int def = 1; def <= 4; ++def) {
            NgWaterfallResult r = ng_clearing_waterfall_run(reg, mt, d, m, p, def);
            if (!r.waterfall_exhausted) non_exhausted++;
        }
    }
    return non_exhausted;
}
