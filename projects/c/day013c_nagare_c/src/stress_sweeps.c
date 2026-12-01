#include "stress_sweeps.h"
#include "domain_analytics.h"

#include <math.h>
#include <string.h>

static void sweep_quality_curve(const NgRegistry *reg, const NgModelTables *mt, int d,
                                double q_scores[NG_NUM_QUALITIES], double *out_elast, double *out_curv) {
    for (int q = 0; q < NG_NUM_QUALITIES; ++q) {
        NgDomainMetric dm = ng_analyze_collateral_haircut(reg, mt, d, q, 0);
        q_scores[q] = dm.stress_score;
    }
    *out_elast = (q_scores[NG_NUM_QUALITIES - 1] - q_scores[0]) / (double)(NG_NUM_QUALITIES - 1);
    double max_c = 0.0;
    for (int q = 1; q < NG_NUM_QUALITIES - 1; ++q) {
        double curv = fabs(q_scores[q + 1] - 2.0 * q_scores[q] + q_scores[q - 1]);
        if (curv > max_c) max_c = curv;
    }
    *out_curv = max_c;
}

static double sweep_funding_elasticity(const NgRegistry *reg, const NgModelTables *mt, int d) {
    NgDomainMetric f0 = ng_analyze_repo_markets(reg, mt, d, 0, 0);
    NgDomainMetric f4 = ng_analyze_repo_markets(reg, mt, d, NG_NUM_FUNDING - 1, 0);
    return (f4.stress_score - f0.stress_score) / (double)(NG_NUM_FUNDING - 1);
}

static double sweep_capacity_elasticity(const NgRegistry *reg, const NgModelTables *mt, int d) {
    NgDomainMetric k0 = ng_analyze_rtgs_rails(reg, mt, d, 0, 0);
    NgDomainMetric k4 = ng_analyze_rtgs_rails(reg, mt, d, NG_NUM_CAPACITIES - 1, 0);
    return (k0.stress_score - k4.stress_score) / (double)(NG_NUM_CAPACITIES - 1);
}

static double compute_qf_interaction(const NgRegistry *reg, const NgModelTables *mt, int d) {
    NgDomainMetric q0_f0 = ng_analyze_liquidity_buffers(reg, mt, d, 0, 0);
    NgDomainMetric q19_f0 = ng_analyze_liquidity_buffers(reg, mt, d, 19, 0);
    NgDomainMetric q0_f4 = ng_analyze_repo_markets(reg, mt, d, 0, 0);
    NgDomainMetric q19_f4 = ng_analyze_repo_markets(reg, mt, d, 4, 0);
    return (q19_f0.stress_score - q0_f0.stress_score) * 0.5 + (q19_f4.stress_score - q0_f4.stress_score) * 0.5;
}

static double compute_kp_interaction(const NgRegistry *reg, const NgModelTables *mt, int d) {
    NgDomainMetric k0_p0 = ng_analyze_rtgs_rails(reg, mt, d, 0, 0);
    NgDomainMetric k0_p8 = ng_analyze_rtgs_rails(reg, mt, d, 0, 8);
    NgDomainMetric k4_p0 = ng_analyze_rtgs_rails(reg, mt, d, 4, 0);
    NgDomainMetric k4_p8 = ng_analyze_rtgs_rails(reg, mt, d, 4, 8);
    return (k0_p0.stress_score - k0_p8.stress_score) - (k4_p0.stress_score - k4_p8.stress_score);
}

NgSweepReport ng_stress_sweeps_evaluate(const NgRegistry *reg, const NgModelTables *mt, int d) {
    NgSweepReport rep;
    memset(&rep, 0, sizeof(rep));

    double q_scores[NG_NUM_QUALITIES];
    sweep_quality_curve(reg, mt, d, q_scores, &rep.quality_elasticity, &rep.max_stress_curvature);
    rep.funding_elasticity = sweep_funding_elasticity(reg, mt, d);
    rep.capacity_elasticity = sweep_capacity_elasticity(reg, mt, d);
    rep.quality_funding_interaction = compute_qf_interaction(reg, mt, d);
    rep.capacity_policy_interaction = compute_kp_interaction(reg, mt, d);

    NgDomainMetric p0 = ng_analyze_supervisory_stress(reg, mt, d, 0);
    for (int p = 0; p < NG_NUM_POLICIES; ++p) {
        NgDomainMetric pp = ng_analyze_supervisory_stress(reg, mt, d, p);
        rep.policy_marginal_gain[p] = p0.stress_score - pp.stress_score;
    }
    return rep;
}

int ng_stress_sweeps_verify_monotonicity(const NgRegistry *reg, const NgModelTables *mt, int d) {
    NgSweepReport rep = ng_stress_sweeps_evaluate(reg, mt, d);
    if (!isfinite(rep.quality_elasticity) || !isfinite(rep.funding_elasticity)) return 0;
    if (rep.quality_elasticity < 0.0 || rep.funding_elasticity < 0.0 || rep.capacity_elasticity < 0.0) return 0;
    return 1;
}
