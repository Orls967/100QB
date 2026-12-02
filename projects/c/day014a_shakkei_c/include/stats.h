#ifndef SHAKKEI_STATS_H
#define SHAKKEI_STATS_H

#include "registry.h"

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    double mean;
    double sd;
    double se;
    double ci95;
    double t_stat;
    double cohen_d;
    double power_approx;
    bool is_hampa;
} ShPairedStats;

typedef struct {
    double spearman_meta_vs_lic;
    double max_drift_24_48_pct;
    double crn_power_p8;
    bool stats_invariants_ok;
} ShStatsReport;

ShPairedStats sh_stats_paired(const double *diffs, int n);
double sh_stats_spearman_rho(const double *x, const double *y, int n);
double sh_stats_replication_drift_pct(const double *vals, int n_full);
ShStatsReport sh_build_stats_report(const double eco_lic_ratios[SH_NUM_ECOSYSTEMS],
                                    const double crn_p8_vals[], int n_crn);
bool sh_verify_stats_invariants(const ShStatsReport *sr);
bool sh_write_stats_summary_json(const char *out_dir, const ShStatsReport *sr);

#endif
