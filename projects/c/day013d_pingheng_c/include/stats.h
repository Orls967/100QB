#ifndef PH_STATS_H
#define PH_STATS_H

#include "pingheng.h"

typedef struct {
    int n;
    double mean;
    double sd;
    double se;
    double ci95_half;
    double t_stat;
    double effect_size;
    double power_est;
    char status[20]; /* "tercapai", "sebagian", "belum tercapai", "hampa", "belum diketahui" */
} PhStatResult;

void ph_stat_eval_paired(const double *a, const double *b, int n, double threshold,
                         int direction, PhStatResult *out);
void ph_stat_eval_one_sample(const double *x, int n, double mu0, PhStatResult *out);
double ph_stat_spearman_rank(const double *x, const double *y, int n);

#endif /* PH_STATS_H */
