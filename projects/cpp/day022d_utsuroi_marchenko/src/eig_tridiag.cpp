#include "eig_tridiag.hpp"

#include <algorithm>
#include <cmath>

namespace utsuroi {

static inline double pythag(double a, double b) {
    double absa = std::fabs(a);
    double absb = std::fabs(b);
    if (absa > absb) {
        double r = absb / absa;
        return absa * std::sqrt(1.0 + r * r);
    }
    if (absb == 0.0) return 0.0;
    double r = absa / absb;
    return absb * std::sqrt(1.0 + r * r);
}

void sym_eig_tridiag(const Mat& A, Mat& V, std::vector<double>& evals, EigWorkspace& ws) {
    const int n = A.rows;
    V.data = A.data;
    V.rows = n;
    V.cols = n;
    ws.reserve_for(n);
    double* d = ws.d.data();
    double* e = ws.e.data();

    // Householder tridiagonalization (tred2)
    for (int i = n - 1; i >= 1; --i) {
        int l = i - 1;
        double h = 0.0;
        double scale = 0.0;
        if (l > 0) {
            for (int k = 0; k <= l; ++k) {
                scale += std::fabs(V(i, k));
            }
            if (scale == 0.0) {
                e[i] = V(i, l);
            } else {
                for (int k = 0; k <= l; ++k) {
                    V(i, k) /= scale;
                    h += V(i, k) * V(i, k);
                }
                double f = V(i, l);
                double g = (f >= 0.0) ? -std::sqrt(h) : std::sqrt(h);
                e[i] = scale * g;
                h -= f * g;
                V(i, l) = f - g;
                f = 0.0;
                for (int j = 0; j <= l; ++j) {
                    V(j, i) = V(i, j) / h;
                    g = 0.0;
                    for (int k = 0; k <= j; ++k) g += V(j, k) * V(i, k);
                    for (int k = j + 1; k <= l; ++k) g += V(k, j) * V(i, k);
                    e[j] = g / h;
                    f += e[j] * V(i, j);
                }
                double hh = f / (h + h);
                for (int j = 0; j <= l; ++j) {
                    f = V(i, j);
                    g = e[j] - hh * f;
                    e[j] = g;
                    for (int k = 0; k <= j; ++k) {
                        V(j, k) -= (f * e[k] + g * V(i, k));
                    }
                }
            }
        } else {
            e[i] = V(i, l);
        }
        d[i] = h;
    }
    d[0] = 0.0;
    e[0] = 0.0;

    for (int i = 0; i < n; ++i) {
        if (d[i] != 0.0) {
            for (int j = 0; j < i; ++j) {
                double g = 0.0;
                for (int k = 0; k < i; ++k) g += V(i, k) * V(k, j);
                for (int k = 0; k < i; ++k) V(k, j) -= g * V(k, i);
            }
        }
        d[i] = V(i, i);
        V(i, i) = 1.0;
        for (int j = 0; j < i; ++j) {
            V(j, i) = 0.0;
            V(i, j) = 0.0;
        }
    }

    // Implicit QL (tqli)
    for (int i = 1; i < n; ++i) e[i - 1] = e[i];
    e[n - 1] = 0.0;

    for (int l = 0; l < n; ++l) {
        int iter = 0;
        int m = 0;
        do {
            for (m = l; m < n - 1; ++m) {
                double dd = std::fabs(d[m]) + std::fabs(d[m + 1]);
                if (std::fabs(e[m]) + dd == dd) break;
            }
            if (m != l) {
                if (iter++ == 60) break;
                double g = (d[l + 1] - d[l]) / (2.0 * e[l]);
                double r = pythag(g, 1.0);
                g = d[m] - d[l] + e[l] / (g + ((g >= 0.0) ? std::fabs(r) : -std::fabs(r)));
                double s = 1.0;
                double c = 1.0;
                double p = 0.0;
                int i = m - 1;
                for (; i >= l; --i) {
                    double f = s * e[i];
                    double b = c * e[i];
                    r = pythag(f, g);
                    e[i + 1] = r;
                    if (r == 0.0) {
                        d[i + 1] -= p;
                        e[m] = 0.0;
                        break;
                    }
                    s = f / r;
                    c = g / r;
                    g = d[i + 1] - p;
                    r = (d[i] - g) * s + 2.0 * c * b;
                    p = s * r;
                    d[i + 1] = g + p;
                    g = c * r - b;
                    for (int k = 0; k < n; ++k) {
                        f = V(k, i + 1);
                        V(k, i + 1) = s * V(k, i) + c * f;
                        V(k, i) = c * V(k, i) - s * f;
                    }
                }
                if (r == 0.0 && i >= l) continue;
                d[l] -= p;
                e[l] = g;
                e[m] = 0.0;
            }
        } while (m != l);
    }

    // Sort eigenvalues ascending and permute columns of V
    for (int i = 0; i < n - 1; ++i) {
        int min_idx = i;
        double min_val = d[i];
        for (int j = i + 1; j < n; ++j) {
            if (d[j] < min_val) {
                min_val = d[j];
                min_idx = j;
            }
        }
        if (min_idx != i) {
            d[min_idx] = d[i];
            d[i] = min_val;
            for (int r = 0; r < n; ++r) {
                double tmp = V(r, i);
                V(r, i) = V(r, min_idx);
                V(r, min_idx) = tmp;
            }
        }
    }

    for (int i = 0; i < n; ++i) evals[i] = d[i];
}

}  // namespace utsuroi
