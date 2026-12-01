#include "network_centrality.h"

#include <math.h>
#include <string.h>

static void compute_eigenvector_centrality(const NgPairTable *pt, double cent[NG_NUM_ECOSYSTEMS]) {
    double next_cent[NG_NUM_ECOSYSTEMS];
    for (int i = 0; i < NG_NUM_ECOSYSTEMS; ++i) cent[i] = 1.0 / (double)NG_NUM_ECOSYSTEMS;

    for (int iter = 0; iter < 20; ++iter) {
        double norm = 0.0;
        for (int i = 0; i < NG_NUM_ECOSYSTEMS; ++i) {
            double acc = 0.0;
            for (int j = 0; j < NG_NUM_ECOSYSTEMS; ++j) {
                if (i == j) continue;
                acc += pt->eco_aff[j][i] * cent[j];
            }
            next_cent[i] = acc;
            norm += acc * acc;
        }
        norm = sqrt(norm);
        if (norm > 1e-12) {
            for (int i = 0; i < NG_NUM_ECOSYSTEMS; ++i) cent[i] = next_cent[i] / norm;
        }
    }
}

static void compute_pagerank_centrality(const NgPairTable *pt, double damping, double pr[NG_NUM_ECOSYSTEMS]) {
    double out_sum[NG_NUM_ECOSYSTEMS];
    for (int j = 0; j < NG_NUM_ECOSYSTEMS; ++j) {
        double s = 0.0;
        for (int i = 0; i < NG_NUM_ECOSYSTEMS; ++i) {
            if (i != j) s += pt->eco_aff[j][i];
        }
        out_sum[j] = (s > 1e-12) ? s : 1.0;
        pr[j] = 1.0 / (double)NG_NUM_ECOSYSTEMS;
    }

    double next_pr[NG_NUM_ECOSYSTEMS];
    double teleport = (1.0 - damping) / (double)NG_NUM_ECOSYSTEMS;
    for (int iter = 0; iter < 20; ++iter) {
        for (int i = 0; i < NG_NUM_ECOSYSTEMS; ++i) {
            double acc = 0.0;
            for (int j = 0; j < NG_NUM_ECOSYSTEMS; ++j) {
                if (i == j) continue;
                acc += (pt->eco_aff[j][i] / out_sum[j]) * pr[j];
            }
            next_pr[i] = teleport + damping * acc;
        }
        for (int i = 0; i < NG_NUM_ECOSYSTEMS; ++i) pr[i] = next_pr[i];
    }
}

static double run_debtrank_propagation(const NgRegistry *reg, const NgPairTable *pt,
                                       double shock_level, int rounds) {
    double h[NG_NUM_ECOSYSTEMS];
    double H[NG_NUM_ECOSYSTEMS];
    for (int i = 0; i < NG_NUM_ECOSYSTEMS; ++i) {
        h[i] = (i == 0 || i == 25 || i == 27) ? shock_level : 0.0;
        H[i] = h[i];
    }
    for (int r = 0; r < rounds; ++r) {
        double h_new[NG_NUM_ECOSYSTEMS];
        for (int i = 0; i < NG_NUM_ECOSYSTEMS; ++i) {
            double add = 0.0;
            for (int j = 0; j < NG_NUM_ECOSYSTEMS; ++j) {
                if (i == j) continue;
                double w = pt->eco_aff[j][i] * 0.012;
                add += w * h[j];
            }
            double next_h = fmin(1.0, H[i] + add);
            h_new[i] = next_h - H[i];
            H[i] = next_h;
        }
        for (int i = 0; i < NG_NUM_ECOSYSTEMS; ++i) h[i] = h_new[i];
    }

    double sum_H = 0.0, sum_v = 0.0;
    for (int i = 0; i < NG_NUM_ECOSYSTEMS; ++i) {
        double v = reg->ecosystems[i].liquidity_scale;
        sum_H += H[i] * v;
        sum_v += v;
    }
    return (sum_v > 1e-12) ? (sum_H / sum_v) : 0.0;
}

static double compute_katz_concentration(const NgPairTable *pt, double alpha) {
    double katz[NG_NUM_ECOSYSTEMS];
    double next_k[NG_NUM_ECOSYSTEMS];
    for (int i = 0; i < NG_NUM_ECOSYSTEMS; ++i) katz[i] = 1.0;

    for (int iter = 0; iter < 12; ++iter) {
        for (int i = 0; i < NG_NUM_ECOSYSTEMS; ++i) {
            double acc = 0.0;
            for (int j = 0; j < NG_NUM_ECOSYSTEMS; ++j) {
                if (i == j) continue;
                acc += pt->eco_aff[j][i] * katz[j];
            }
            next_k[i] = 1.0 + alpha * acc;
        }
        for (int i = 0; i < NG_NUM_ECOSYSTEMS; ++i) katz[i] = next_k[i];
    }
    double sum = 0.0;
    for (int i = 0; i < NG_NUM_ECOSYSTEMS; ++i) sum += katz[i];
    double hhi = 0.0;
    for (int i = 0; i < NG_NUM_ECOSYSTEMS; ++i) {
        double s = (sum > 1e-12) ? (katz[i] / sum) : 0.0;
        hhi += s * s;
    }
    return hhi;
}

NgNetworkCentralityReport ng_network_centrality_eval(const NgRegistry *reg, const NgPairTable *pt,
                                                     double shock_level) {
    NgNetworkCentralityReport rep;
    memset(&rep, 0, sizeof(rep));

    double cent[NG_NUM_ECOSYSTEMS];
    double pr[NG_NUM_ECOSYSTEMS];
    compute_eigenvector_centrality(pt, cent);
    compute_pagerank_centrality(pt, 0.85, pr);

    double sum_c = 0.0;
    for (int i = 0; i < NG_NUM_ECOSYSTEMS; ++i) {
        double blended = 0.7 * cent[i] + 0.3 * pr[i];
        sum_c += blended;
        if (cent[i] > rep.max_eigenvector_centrality) {
            rep.max_eigenvector_centrality = cent[i];
            rep.top_hub_eco = i;
        }
    }

    double katz_hhi = compute_katz_concentration(pt, 0.01);
    double ev_hhi = 0.0;
    for (int i = 0; i < NG_NUM_ECOSYSTEMS; ++i) {
        double s = (sum_c > 1e-12) ? ((0.7 * cent[i] + 0.3 * pr[i]) / sum_c) : 0.0;
        ev_hhi += s * s;
    }
    rep.hhi_exposure = 0.5 * (ev_hhi + katz_hhi);
    rep.debtrank_systemic_impact = run_debtrank_propagation(reg, pt, shock_level, 6);
    return rep;
}
