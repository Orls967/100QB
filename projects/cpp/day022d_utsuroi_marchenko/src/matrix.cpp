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

    // Accumulate upper triangle of X^T X in row-major order for cache locality
    const double* __restrict xp = X.data.data();
    double* __restrict sp = S_out.data.data();
    for (int t = 0; t < T; ++t) {
        const double* __restrict row = xp + static_cast<std::size_t>(t) * N;
        for (int i = 0; i < N; ++i) {
            const double xi = row[i];
            double* __restrict srow = sp + static_cast<std::size_t>(i) * N;
            for (int j = i; j < N; ++j) {
                srow[j] += xi * row[j];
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
