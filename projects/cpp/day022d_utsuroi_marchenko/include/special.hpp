#pragma once

#include "rng.hpp"

namespace utsuroi {

double normal_cdf(double x);
double inv_normal_cdf(double p);

double sample_normal_bm(Xoshiro256PP& rng);
double sample_gamma_mt(Xoshiro256PP& rng, double shape, double scale);
double sample_student_t_unit(Xoshiro256PP& rng, double nu);

}  // namespace utsuroi
