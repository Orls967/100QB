#include "matrix.hpp"

#include <algorithm>

namespace utsuroi {

void Mat::resize_zero(int r, int c) {
    rows = r;
    cols = c;
    data.assign(static_cast<std::size_t>(r) * c, 0.0);
}

void compute_sample_cov(const Mat& X, Mat& S_out) {
    const int T = X.rows;
    const int N = X.cols;
    std::fill(S_out.data.begin(), S_out.data.end(), 0.0);

    // T-blocked 4x4 register-tiled upper-triangle SYRK (zero heap allocs, deterministic -O0==-O2)
    const double* __restrict xp = X.data.data();
    double* __restrict sp = S_out.data.data();
    constexpr int kTB = 64;

    for (int t0 = 0; t0 < T; t0 += kTB) {
        const int t1 = std::min(t0 + kTB, T);
        int i = 0;
        for (; i + 3 < N; i += 4) {
            double* __restrict s0 = sp + static_cast<std::size_t>(i) * N;
            double* __restrict s1 = sp + static_cast<std::size_t>(i + 1) * N;
            double* __restrict s2 = sp + static_cast<std::size_t>(i + 2) * N;
            double* __restrict s3 = sp + static_cast<std::size_t>(i + 3) * N;

            double d00 = 0.0, d01 = 0.0, d02 = 0.0, d03 = 0.0;
            double d11 = 0.0, d12 = 0.0, d13 = 0.0;
            double d22 = 0.0, d23 = 0.0, d33 = 0.0;
            for (int t = t0; t < t1; ++t) {
                const double* __restrict row = xp + static_cast<std::size_t>(t) * N + i;
                const double a0 = row[0], a1 = row[1], a2 = row[2], a3 = row[3];
                d00 += a0 * a0; d01 += a0 * a1; d02 += a0 * a2; d03 += a0 * a3;
                d11 += a1 * a1; d12 += a1 * a2; d13 += a1 * a3;
                d22 += a2 * a2; d23 += a2 * a3;
                d33 += a3 * a3;
            }
            s0[i] += d00; s0[i + 1] += d01; s0[i + 2] += d02; s0[i + 3] += d03;
            s1[i + 1] += d11; s1[i + 2] += d12; s1[i + 3] += d13;
            s2[i + 2] += d22; s2[i + 3] += d23;
            s3[i + 3] += d33;

            int j = i + 4;
            for (; j + 3 < N; j += 4) {
                double c00 = 0.0, c01 = 0.0, c02 = 0.0, c03 = 0.0;
                double c10 = 0.0, c11 = 0.0, c12 = 0.0, c13 = 0.0;
                double c20 = 0.0, c21 = 0.0, c22 = 0.0, c23 = 0.0;
                double c30 = 0.0, c31 = 0.0, c32 = 0.0, c33 = 0.0;
                for (int t = t0; t < t1; ++t) {
                    const double* __restrict row = xp + static_cast<std::size_t>(t) * N;
                    const double a0 = row[i], a1 = row[i + 1], a2 = row[i + 2], a3 = row[i + 3];
                    const double b0 = row[j], b1 = row[j + 1], b2 = row[j + 2], b3 = row[j + 3];
                    c00 += a0 * b0; c01 += a0 * b1; c02 += a0 * b2; c03 += a0 * b3;
                    c10 += a1 * b0; c11 += a1 * b1; c12 += a1 * b2; c13 += a1 * b3;
                    c20 += a2 * b0; c21 += a2 * b1; c22 += a2 * b2; c23 += a2 * b3;
                    c30 += a3 * b0; c31 += a3 * b1; c32 += a3 * b2; c33 += a3 * b3;
                }
                s0[j] += c00; s0[j + 1] += c01; s0[j + 2] += c02; s0[j + 3] += c03;
                s1[j] += c10; s1[j + 1] += c11; s1[j + 2] += c12; s1[j + 3] += c13;
                s2[j] += c20; s2[j + 1] += c21; s2[j + 2] += c22; s2[j + 3] += c23;
                s3[j] += c30; s3[j + 1] += c31; s3[j + 2] += c32; s3[j + 3] += c33;
            }
            for (; j < N; ++j) {
                double c0 = 0.0, c1 = 0.0, c2 = 0.0, c3 = 0.0;
                for (int t = t0; t < t1; ++t) {
                    const double* __restrict row = xp + static_cast<std::size_t>(t) * N;
                    const double bj = row[j];
                    c0 += row[i] * bj;
                    c1 += row[i + 1] * bj;
                    c2 += row[i + 2] * bj;
                    c3 += row[i + 3] * bj;
                }
                s0[j] += c0; s1[j] += c1; s2[j] += c2; s3[j] += c3;
            }
        }
        for (; i < N; ++i) {
            double* __restrict srow = sp + static_cast<std::size_t>(i) * N;
            for (int t = t0; t < t1; ++t) {
                const double* __restrict row = xp + static_cast<std::size_t>(t) * N;
                const double xi = row[i];
                for (int j = i; j < N; ++j) {
                    srow[j] += xi * row[j];
                }
            }
        }
    }

    const double inv_T = 1.0 / static_cast<double>(T);
    for (int i = 0; i < N; ++i) {
        for (int j = i; j < N; ++j) {
            double v = sp[static_cast<std::size_t>(i) * N + j] * inv_T;
            sp[static_cast<std::size_t>(i) * N + j] = v;
            sp[static_cast<std::size_t>(j) * N + i] = v;
        }
    }
}

double frobenius_norm_sq(const Mat& A) {
    double s = 0.0;
    for (double v : A.data) s += v * v;
    return s;
}

double frobenius_diff_sq(const Mat& A, const Mat& B) {
    double s = 0.0;
    const std::size_t n = A.data.size();
    for (std::size_t i = 0; i < n; ++i) {
        double d = A.data[i] - B.data[i];
        s += d * d;
    }
    return s;
}

}  // namespace utsuroi
