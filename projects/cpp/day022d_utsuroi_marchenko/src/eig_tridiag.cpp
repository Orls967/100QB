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
    double* __restrict d = ws.d.data();
    double* __restrict e = ws.e.data();
    double* __restrict gbuf = ws.g.data();
    double* __restrict vp = V.data.data();

    // Householder tridiagonalization (tred2) with unit-stride lower-triangle accesses
    for (int i = n - 1; i >= 1; --i) {
        int l = i - 1;
        double h = 0.0;
        double scale = 0.0;
        double* __restrict vi = vp + static_cast<std::size_t>(i) * n;
        if (l > 0) {
            for (int k = 0; k <= l; ++k) {
                scale += std::fabs(vi[k]);
            }
            if (scale == 0.0) {
                e[i] = vi[l];
            } else {
                const double inv_scale = 1.0 / scale;
                for (int k = 0; k <= l; ++k) {
                    vi[k] *= inv_scale;
                    h += vi[k] * vi[k];
                }
                double f = vi[l];
                double g = (f >= 0.0) ? -std::sqrt(h) : std::sqrt(h);
                e[i] = scale * g;
                h -= f * g;
                vi[l] = f - g;
                const double inv_h = 1.0 / h;

                // Symmetric lower-triangle matvec e[0..l] = (A_lower * vi[0..l]) / h (unit stride!)
                for (int j = 0; j <= l; ++j) e[j] = 0.0;
                for (int j = 0; j <= l; ++j) {
                    const double* __restrict vj = vp + static_cast<std::size_t>(j) * n;
                    const double vij = vi[j];
                    vp[static_cast<std::size_t>(j) * n + i] = vij * inv_h;
                    double s = 0.0;
                    for (int k = 0; k < j; ++k) {
                        const double vjk = vj[k];
                        s += vjk * vi[k];
                        e[k] += vjk * vij;
                    }
                    e[j] += s + vj[j] * vij;
                }
                f = 0.0;
                for (int j = 0; j <= l; ++j) {
                    e[j] *= inv_h;
                    f += e[j] * vi[j];
                }
                double hh = f / (h + h);
                for (int j = 0; j <= l; ++j) {
                    double fj = vi[j];
                    double gj = e[j] - hh * fj;
                    e[j] = gj;
                    double* __restrict vj = vp + static_cast<std::size_t>(j) * n;
                    for (int k = 0; k <= j; ++k) {
                        vj[k] -= (fj * e[k] + gj * vi[k]);
                    }
                }
            }
        } else {
            e[i] = vi[l];
        }
        d[i] = h;
    }
    d[0] = 0.0;
    e[0] = 0.0;

    // Accumulate Householder Q with unit-stride row operations (gbuf stores V(i,:) * V(0..i-1, :))
    for (int i = 0; i < n; ++i) {
        double* __restrict vi = vp + static_cast<std::size_t>(i) * n;
        if (d[i] != 0.0) {
            for (int j = 0; j < i; ++j) gbuf[j] = 0.0;
            for (int k = 0; k < i; ++k) {
                const double vik = vi[k];
                const double* __restrict vk = vp + static_cast<std::size_t>(k) * n;
                for (int j = 0; j < i; ++j) {
                    gbuf[j] += vik * vk[j];
                }
            }
            for (int k = 0; k < i; ++k) {
                double* __restrict vk = vp + static_cast<std::size_t>(k) * n;
                const double vki = vk[i];
                for (int j = 0; j < i; ++j) {
                    vk[j] -= vki * gbuf[j];
                }
            }
        }
        d[i] = vi[i];
        vi[i] = 1.0;
        for (int j = 0; j < i; ++j) {
            vp[static_cast<std::size_t>(j) * n + i] = 0.0;
            vi[j] = 0.0;
        }
    }

    // Transpose V in-place so eigenvector i is contiguous ROW i during tqli Givens rotations
    for (int i = 0; i < n; ++i) {
        for (int j = i + 1; j < n; ++j) {
            std::swap(vp[static_cast<std::size_t>(i) * n + j], vp[static_cast<std::size_t>(j) * n + i]);
        }
    }

    // Implicit QL (tqli) with contiguous unit-stride Givens row rotations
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
                    double* __restrict row_i = vp + static_cast<std::size_t>(i) * n;
                    double* __restrict row_i1 = vp + static_cast<std::size_t>(i + 1) * n;
                    for (int k = 0; k < n; ++k) {
                        const double fi = row_i[k];
                        const double fi1 = row_i1[k];
                        row_i1[k] = s * fi + c * fi1;
                        row_i[k] = c * fi - s * fi1;
                    }
                }
                if (r == 0.0 && i >= l) continue;
                d[l] -= p;
                e[l] = g;
                e[m] = 0.0;
            }
        } while (m != l);
    }

    // Sort eigenvalues ascending and permute contiguous rows of V^T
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
            double* __restrict ri = vp + static_cast<std::size_t>(i) * n;
            double* __restrict rm = vp + static_cast<std::size_t>(min_idx) * n;
            for (int k = 0; k < n; ++k) {
                std::swap(ri[k], rm[k]);
            }
        }
    }

    // Transpose V back in-place so columns of V are eigenvectors
    for (int i = 0; i < n; ++i) {
        for (int j = i + 1; j < n; ++j) {
            std::swap(vp[static_cast<std::size_t>(i) * n + j], vp[static_cast<std::size_t>(j) * n + i]);
        }
    }

    for (int i = 0; i < n; ++i) evals[i] = d[i];
}

}  // namespace utsuroi
