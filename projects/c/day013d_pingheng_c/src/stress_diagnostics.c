#include "grid_extensions.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

static int cmp_f64(const void *a, const void *b) {
    double da = *(const double *)a;
    double db = *(const double *)b;
    return (da > db) - (da < db);
}

static void compute_var_cvar(double *arr, int32_t n, double alpha,
                             double *out_var, double *out_cvar) {
    qsort(arr, (size_t)n, sizeof(double), cmp_f64);
    int32_t idx = (int32_t)((double)n * alpha);
    if (idx < 0) idx = 0;
    if (idx >= n) idx = n - 1;
    double sum = 0.0;
    for (int32_t i = idx; i < n; ++i) sum += arr[i];
    *out_var = arr[idx];
    *out_cvar = sum / (double)(n - idx);
}

static void eval_disruption_mix_surface(const PhScenarioBatch *batch,
                                        double surface[PH_NUM_DISRUPTIONS][PH_NUM_MIX]) {
    double sum[PH_NUM_DISRUPTIONS][PH_NUM_MIX] = {{0}};
    int64_t cnt[PH_NUM_DISRUPTIONS][PH_NUM_MIX] = {{0}};
    for (int32_t i = 0; i < batch->count; ++i) {
        const PhScenarioRow *r = &batch->rows[i];
        sum[r->d][r->m] += r->unserved_ratio + r->congestion_idx * 0.2;
        cnt[r->d][r->m]++;
    }
    for (int d = 0; d < PH_NUM_DISRUPTIONS; ++d) {
        for (int m = 0; m < PH_NUM_MIX; ++m) {
            surface[d][m] = (cnt[d][m] > 0) ? (sum[d][m] / (double)cnt[d][m]) : 0.0;
        }
    }
}

void ph_stress_diagnostics_eval(const PhModelTables *mt, const PhScenarioBatch *batch,
                                PhStressDiagResult *out) {
    memset(out, 0, sizeof(*out));
    (void)mt;
    if (!batch || batch->count <= 0) return;

    int32_t n = batch->count;
    double *uns = (double *)malloc((size_t)n * sizeof(double));
    double *cng = (double *)malloc((size_t)n * sizeof(double));
    double *curt = (double *)malloc((size_t)n * sizeof(double));
    if (!uns || !cng || !curt) {
        free(uns);
        free(cng);
        free(curt);
        return;
    }

    double surface[PH_NUM_DISRUPTIONS][PH_NUM_MIX];
    eval_disruption_mix_surface(batch, surface);

    double mix_lo_sum = 0.0, mix_hi_sum = 0.0;
    int64_t mix_lo_c = 0, mix_hi_c = 0;
    for (int32_t i = 0; i < n; ++i) {
        uns[i] = batch->rows[i].unserved_ratio;
        cng[i] = batch->rows[i].congestion_idx;
        curt[i] = batch->rows[i].curtailment_ratio;
        if (batch->rows[i].m < 5) {
            mix_lo_sum += batch->rows[i].curtailment_ratio;
            mix_lo_c++;
        } else if (batch->rows[i].m >= 20) {
            mix_hi_sum += batch->rows[i].curtailment_ratio;
            mix_hi_c++;
        }
    }

    compute_var_cvar(uns, n, 0.95, &out->var95_unserved, &out->cvar95_unserved);
    compute_var_cvar(cng, n, 0.99, &out->var99_congestion, &out->cvar99_congestion);
    double v95_c = 0.0, cv95_c = 0.0;
    compute_var_cvar(curt, n, 0.95, &v95_c, &cv95_c);

    int worst_d = 0;
    double worst_s = -1.0;
    for (int d = 0; d < PH_NUM_DISRUPTIONS; ++d) {
        double row_avg = 0.0;
        for (int m = 0; m < PH_NUM_MIX; ++m) row_avg += surface[d][m];
        row_avg /= (double)PH_NUM_MIX;
        if (row_avg > worst_s) {
            worst_s = row_avg;
            worst_d = d;
        }
    }

    out->worst_disruption_id = worst_d;
    out->worst_disruption_score = worst_s + cv95_c * 0.01;
    double lo_m = (mix_lo_c > 0) ? (mix_lo_sum / (double)mix_lo_c) : 0.0;
    double hi_m = (mix_hi_c > 0) ? (mix_hi_sum / (double)mix_hi_c) : 0.0;
    out->mix_tail_sensitivity = hi_m - lo_m;

    free(uns);
    free(cng);
    free(curt);
}
