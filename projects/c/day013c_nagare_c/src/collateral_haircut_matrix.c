#include "collateral_haircut_matrix.h"

#include <string.h>

NgHaircutMatrixReport ng_haircut_matrix_calibrate(const NgRegistry *reg, const NgModelTables *mt,
                                                  int d, int p) {
    NgHaircutMatrixReport rep;
    memset(&rep, 0, sizeof(rep));

    const NgPolicySpec *ps = &mt->policies[p];
    rep.basel_floor_bps[0] = 50.0;
    rep.basel_floor_bps[1] = 200.0;
    rep.basel_floor_bps[2] = 600.0;
    rep.basel_floor_bps[3] = 1500.0;

    for (int q = 0; q < NG_NUM_QUALITIES; ++q) {
        double sum_t[4] = {0.0, 0.0, 0.0, 0.0};
        int cnt_t[4] = {0, 0, 0, 0};
        for (int e = 0; e < NG_NUM_ECOSYSTEMS; ++e) {
            const NgEcoRule *er = &reg->ecosystems[e];
            int t = er->collateral_tier - 1;
            if (t < 0) t = 0;
            if (t > 3) t = 3;
            double hc = ng_eco_effective_haircut_bps(er, q, d) * (1.0 - 0.35 * ps->haircut_cap_dampener);
            sum_t[t] += hc;
            cnt_t[t]++;
        }
        for (int t = 0; t < 4; ++t) {
            double avg = (cnt_t[t] > 0) ? (sum_t[t] / (double)cnt_t[t]) : rep.basel_floor_bps[t];
            rep.grid_bps[q][t] = avg;
            if (avg < rep.basel_floor_bps[t] * 0.5) rep.floor_violations++;
        }
    }
    return rep;
}
