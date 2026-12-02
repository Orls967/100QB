#ifndef GONGSHENG_STATS_H
#define GONGSHENG_STATS_H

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
} GsPairedStats;

GsPairedStats gs_stats_paired(const double *diffs, int n);
double gs_stats_spearman_rho(const double *x, const double *y, int n);

#endif
