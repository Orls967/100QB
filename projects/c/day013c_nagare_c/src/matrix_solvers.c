#include "matrix_solvers.h"

#include <math.h>
#include <string.h>

static void build_obligation_matrix(const NgRegistry *reg, const NgPairTable *pt,
                                    const NgDisruptionProfile *dp, const NgPolicySpec *ps,
                                    double L[NG_NUM_ECOSYSTEMS][NG_NUM_ECOSYSTEMS],
                                    double p_bar[NG_NUM_ECOSYSTEMS],
                                    double e_cash[NG_NUM_ECOSYSTEMS],
                                    double *out_total_ob) {
    double tot = 0.0;
    for (int i = 0; i < NG_NUM_ECOSYSTEMS; ++i) {
        double row_sum = 0.0;
        for (int j = 0; j < NG_NUM_ECOSYSTEMS; ++j) {
            if (i == j) {
                L[i][j] = 0.0;
            } else {
                L[i][j] = pt->eco_aff[i][j] * 2.0 * reg->ecosystems[i].liquidity_scale;
                row_sum += L[i][j];
            }
        }
        p_bar[i] = row_sum;
        e_cash[i] = row_sum * (0.22 * dp->liquidity_shock + 0.14 * ps->repo_backstop + 0.08 * ps->buffer_pool_boost);
        tot += row_sum;
    }
    *out_total_ob = tot;
}

static int iterate_clearing_fixed_point(const double L[NG_NUM_ECOSYSTEMS][NG_NUM_ECOSYSTEMS],
                                        const double p_bar[NG_NUM_ECOSYSTEMS],
                                        const double e_cash[NG_NUM_ECOSYSTEMS],
                                        double default_cost_alpha,
                                        double pay[NG_NUM_ECOSYSTEMS],
                                        double *out_max_diff) {
    double next_pay[NG_NUM_ECOSYSTEMS];
    for (int i = 0; i < NG_NUM_ECOSYSTEMS; ++i) pay[i] = p_bar[i];

    int iter = 0;
    double max_diff = 0.0;
    for (iter = 0; iter < 64; ++iter) {
        max_diff = 0.0;
        for (int i = 0; i < NG_NUM_ECOSYSTEMS; ++i) {
            double inflow = e_cash[i];
            for (int j = 0; j < NG_NUM_ECOSYSTEMS; ++j) {
                if (i == j || p_bar[j] <= 1e-12) continue;
                inflow += (L[j][i] / p_bar[j]) * pay[j];
            }
            if (inflow < p_bar[i]) {
                inflow *= default_cost_alpha;
            }
            next_pay[i] = fmin(p_bar[i], inflow);
            double diff = fabs(next_pay[i] - pay[i]);
            if (diff > max_diff) max_diff = diff;
        }
        for (int i = 0; i < NG_NUM_ECOSYSTEMS; ++i) pay[i] = next_pay[i];
        if (max_diff < 1e-7) break;
    }
    *out_max_diff = max_diff;
    return iter + 1;
}

NgClearingVectorReport ng_solve_eisenberg_noe_60(const NgRegistry *reg, const NgPairTable *pt,
                                                 const NgModelTables *mt, int d, int p) {
    NgClearingVectorReport rep;
    memset(&rep, 0, sizeof(rep));

    const NgDisruptionProfile *dp = &mt->disruptions[d];
    const NgPolicySpec *ps = &mt->policies[p];

    double L[NG_NUM_ECOSYSTEMS][NG_NUM_ECOSYSTEMS];
    double p_bar[NG_NUM_ECOSYSTEMS];
    double e_cash[NG_NUM_ECOSYSTEMS];
    double pay[NG_NUM_ECOSYSTEMS];

    build_obligation_matrix(reg, pt, dp, ps, L, p_bar, e_cash, &rep.total_obligations);

    double max_diff = 0.0;
    rep.iterations = iterate_clearing_fixed_point(L, p_bar, e_cash, 1.0, pay, &max_diff);
    rep.max_residual = max_diff;

    for (int i = 0; i < NG_NUM_ECOSYSTEMS; ++i) {
        rep.total_cleared += pay[i];
        if (pay[i] + 1e-4 < p_bar[i]) rep.defaulting_ecosystems++;
    }
    rep.shortfall = rep.total_obligations - rep.total_cleared;
    return rep;
}
