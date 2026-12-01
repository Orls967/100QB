#ifndef NG_AUDIT_DIAGNOSTICS_H
#define NG_AUDIT_DIAGNOSTICS_H

#include "nagare.h"

typedef struct {
    double jackknife_se;
    double skewness;
    double excess_kurtosis;
    double max_z_score;
    int outlier_count;
} NgDiagSummary;

NgDiagSummary ng_audit_diagnostics_compute(const double *x, int n);

#endif /* NG_AUDIT_DIAGNOSTICS_H */
