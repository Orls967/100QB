#ifndef XIETONG_STATS_H
#define XIETONG_STATS_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    double mean;
    double sd;
    double se;
    double ci95;
    double t_stat;
    double cohen_d;
    bool is_hampa;
} XtPairedStats;

XtPairedStats xt_stats_paired(const double *diffs, int n);
double xt_stats_spearman_rho(const double *x, const double *y, int n);

#endif
