#include "audit_diagnostics.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

static int cmp_diag_asc(const void *a, const void *b) {
    double da = *(const double *)a;
    double db = *(const double *)b;
    if (da < db) return -1;
    if (da > db) return 1;
    return 0;
}

static double compute_median_sorted(const double *sorted, int n) {
    if (n <= 0) return 0.0;
    if (n % 2 == 1) return sorted[n / 2];
    return 0.5 * (sorted[n / 2 - 1] + sorted[n / 2]);
}

static double compute_jackknife_se(const double *x, int n, double sum) {
    double jack_means[128];
    int m = (n > 128) ? 128 : n;
    if (m < 2) return 0.0;

    double jsum = 0.0;
    for (int i = 0; i < m; ++i) {
        jack_means[i] = (sum - x[i]) / (double)(m - 1);
        jsum += jack_means[i];
    }
    double jmean = jsum / (double)m;
    double jsq = 0.0;
    for (int i = 0; i < m; ++i) {
        double d = jack_means[i] - jmean;
        jsq += d * d;
    }
    return sqrt(((double)(m - 1) / (double)m) * jsq);
}

NgDiagSummary ng_audit_diagnostics_compute(const double *x, int n) {
    NgDiagSummary ds;
    memset(&ds, 0, sizeof(ds));
    if (!x || n < 3) return ds;

    double sum = 0.0;
    for (int i = 0; i < n; ++i) sum += x[i];
    double mean = sum / (double)n;

    double m2 = 0.0, m3 = 0.0, m4 = 0.0;
    for (int i = 0; i < n; ++i) {
        double d = x[i] - mean;
        double d2 = d * d;
        m2 += d2;
        m3 += d2 * d;
        m4 += d2 * d2;
    }
    double var = m2 / (double)(n - 1);
    double sd = sqrt(var);
    double pop_var = m2 / (double)n;

    if (pop_var > 1e-18) {
        ds.skewness = (m3 / (double)n) / pow(pop_var, 1.5);
        ds.excess_kurtosis = (m4 / (double)n) / (pop_var * pop_var) - 3.0;
    }

    ds.jackknife_se = compute_jackknife_se(x, n, sum);

    if (sd > 1e-15) {
        for (int i = 0; i < n; ++i) {
            double z = fabs((x[i] - mean) / sd);
            if (z > ds.max_z_score) ds.max_z_score = z;
            if (z > 3.0) ds.outlier_count++;
        }
    }

    if (n <= 512) {
        double sorted[512];
        for (int i = 0; i < n; ++i) sorted[i] = x[i];
        qsort(sorted, (size_t)n, sizeof(double), cmp_diag_asc);
        (void)compute_median_sorted(sorted, n);
    }
    return ds;
}
