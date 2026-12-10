#pragma once

namespace symposion {

double norm_pdf(double x);
double norm_cdf(double x);
double inv_norm_cdf(double p);

double bs_call(double S0, double K, double r, double q, double sigma, double T);
double bs_put(double S0, double K, double r, double q, double sigma, double T);
double bs_vega(double S0, double K, double r, double q, double sigma, double T);
double implied_vol(double S0, double K, double r, double q, double T, double price, bool is_call);

} // namespace symposion
