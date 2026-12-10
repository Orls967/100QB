#pragma once

namespace utsuroi {

// Engine 3: Closed-form Marchenko-Pastur & BBP spike theory.
// Independent from Engine 1, 2, and 4 (no eig_tridiag or stieltjes includes).

constexpr double kTW1MeanLit = -1.2065;  // From literature memory
constexpr double kTW1StdLit = 1.2680;    // From literature memory

double mp_edge_lower(double c);
double mp_edge_upper(double c);
double mp_density(double x, double c);
double mp_cdf(double x, double c, int quad_steps = 400);
void mp_moments_quad(double c, int quad_steps, double& m0_out, double& m1_out, double& m2_out);

double bbp_threshold(double c);
double spike_sample_eig(double ell, double c);
double spike_inverse_ell(double lam, double c);
double spike_overlap_sq(double ell, double c);
double spike_clt_t_var(double ell, double c);

double tw_mu_nt(int N, int T);
double tw_sigma_nt(int N, int T);

double gmv_null_expected_rr(int N, int T);

}  // namespace utsuroi
