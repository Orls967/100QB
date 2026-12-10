#pragma once

#include <vector>

namespace utsuroi {

struct Mat {
    int rows = 0;
    int cols = 0;
    std::vector<double> data;

    void resize_zero(int r, int c);
    double& operator()(int r, int c) { return data[static_cast<std::size_t>(r) * cols + c]; }
    double operator()(int r, int c) const { return data[static_cast<std::size_t>(r) * cols + c]; }
};

void compute_sample_cov(const Mat& X, Mat& S_out);
double frobenius_norm_sq(const Mat& A);
double frobenius_diff_sq(const Mat& A, const Mat& B);

}  // namespace utsuroi
