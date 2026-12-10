#include "eig_jacobi.hpp"

#include <cmath>

namespace utsuroi {

void sym_eig_jacobi(const Mat& A, Mat& V, std::vector<double>& evals, int max_sweeps) {
    const int n = A.rows;
    Mat B;
    B.data = A.data;
    B.rows = n;
    B.cols = n;

    V.resize_zero(n, n);
    for (int i = 0; i < n; ++i) V(i, i) = 1.0;

    for (int sweep = 0; sweep < max_sweeps; ++sweep) {
        double off_sum = 0.0;
        for (int p = 0; p < n - 1; ++p) {
            for (int q = p + 1; q < n; ++q) {
                off_sum += std::fabs(B(p, q));
            }
        }
        if (off_sum < 1e-13 * static_cast<double>(n)) break;

        for (int p = 0; p < n - 1; ++p) {
            for (int q = p + 1; q < n; ++q) {
                double apq = B(p, q);
                if (std::fabs(apq) < 1e-15) continue;
                double tau = (B(q, q) - B(p, p)) / (2.0 * apq);
                double t = (tau >= 0.0) ? 1.0 / (tau + std::sqrt(1.0 + tau * tau))
                                        : -1.0 / (-tau + std::sqrt(1.0 + tau * tau));
                double c = 1.0 / std::sqrt(1.0 + t * t);
                double s = t * c;

                double app = B(p, p);
                double aqq = B(q, q);
                B(p, p) = app - t * apq;
                B(q, q) = aqq + t * apq;
                B(p, q) = 0.0;
                B(q, p) = 0.0;

                for (int r = 0; r < n; ++r) {
                    if (r == p || r == q) continue;
                    double brp = B(r, p);
                    double brq = B(r, q);
                    B(r, p) = c * brp - s * brq;
                    B(p, r) = B(r, p);
                    B(r, q) = s * brp + c * brq;
                    B(q, r) = B(r, q);
                }

                for (int r = 0; r < n; ++r) {
                    double vrp = V(r, p);
                    double vrq = V(r, q);
                    V(r, p) = c * vrp - s * vrq;
                    V(r, q) = s * vrp + c * vrq;
                }
            }
        }
    }

    evals.resize(n);
    for (int i = 0; i < n; ++i) evals[i] = B(i, i);

    for (int i = 0; i < n - 1; ++i) {
        int min_idx = i;
        double min_val = evals[i];
        for (int j = i + 1; j < n; ++j) {
            if (evals[j] < min_val) {
                min_val = evals[j];
                min_idx = j;
            }
        }
        if (min_idx != i) {
            evals[min_idx] = evals[i];
            evals[i] = min_val;
            for (int r = 0; r < n; ++r) {
                double tmp = V(r, i);
                V(r, i) = V(r, min_idx);
                V(r, min_idx) = tmp;
            }
        }
    }
}

}  // namespace utsuroi
