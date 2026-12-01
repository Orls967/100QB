#ifndef NG_STATS_H
#define NG_STATS_H

#include "nagare.h"

NgStatResult ng_stats_eval_one_sample(const double *samples, int n, double h0, int direction);
NgStatResult ng_stats_eval_paired_diff(const double *a, const double *b, int n, double min_diff, int direction);
NgStatResult ng_stats_eval_welch_two_sample(const double *a, int na, const double *b, int nb,
                                            double min_diff, int direction);
const char *ng_stat_status_str(NgStatStatus s);
double ng_stats_pearson(const double *x, const double *y, int n);
double ng_stats_spearman(const double *x, const double *y, int n);
double ng_stats_convergence_drift_pct(const double *samples, int n_small, int n_full);
double ng_stats_student_t_pvalue_two_sided(double t_abs, double df);
double ng_stats_statistical_power(double effect_size, int n, double alpha);
void ng_stats_bootstrap_ci95(const double *x, int n, uint64_t seed, int resamples,
                             double *out_low, double *out_high);

#endif /* NG_STATS_H */
