#include "grid_extensions.h"

#include <math.h>
#include <string.h>

typedef struct {
    int row_idx;
    double u_inf_ms;
    double u_wake_ms;
    double ct;
    double ti_pct;
    double p_row_mw;
} WindRow;

static void eval_jensen_5row_farm(WindRow rows[5], double cap_per_row_mw, double u_free_ms,
                                  double ti_ambient) {
    double k_wake = 0.045;
    double x_d = 7.0;
    for (int r = 0; r < 5; ++r) {
        rows[r].row_idx = r;
        rows[r].u_inf_ms = u_free_ms;
        if (r == 0) {
            rows[r].u_wake_ms = u_free_ms;
            rows[r].ti_pct = ti_ambient;
        } else {
            double def_sq = 0.0;
            for (int up = 0; up < r; ++up) {
                double d_fac = 1.0 + 2.0 * k_wake * x_d * (double)(r - up);
                double def = (1.0 - sqrt(1.0 - rows[up].ct)) / (d_fac * d_fac);
                def_sq += def * def;
            }
            rows[r].u_wake_ms = u_free_ms * (1.0 - sqrt(def_sq));
            rows[r].ti_pct = sqrt(ti_ambient * ti_ambient + 25.0 * def_sq);
        }
        double u = rows[r].u_wake_ms;
        rows[r].ct = (u > 3.5 && u < 25.0) ? 0.78 : 0.0;
        double cf = ph_renewable_weibull_power(u, 3.0, 12.5, 25.0);
        double ti_derate = 1.0 - ph_clamp_f64((rows[r].ti_pct - 10.0) * 0.005, 0.0, 0.08);
        rows[r].p_row_mw = cap_per_row_mw * cf * ti_derate;
    }
}

double ph_wind_jensen_wake_eval(const PhRegistry *reg, const PhModelTables *mt, int d, int m) {
    const PhDisruptionProfile *dp = &mt->disruptions[d];
    const PhMixRegime *mr = &mt->mixes[m];
    double on_cap = (double)reg->ecosystems[14].base_capacity_mw * 36.0 / 5.0;
    double off_cap = (double)reg->ecosystems[15].base_capacity_mw * 36.0 / 5.0;

    double sum_mwh = 0.0;
    for (int hr = 0; hr < 24; ++hr) {
        double u_base = (8.8 + 2.6 * sin((double)hr / 24.0 * 6.283185307)) * dp->vre_mult;
        if (d == 4) u_base *= 1.85;
        WindRow on_rows[5], off_rows[5];
        eval_jensen_5row_farm(on_rows, on_cap, u_base * 0.90, 12.0);
        eval_jensen_5row_farm(off_rows, off_cap, u_base * 1.12, 8.0);
        for (int r = 0; r < 5; ++r) {
            sum_mwh += (on_rows[r].p_row_mw + off_rows[r].p_row_mw);
        }
    }
    return sum_mwh * (1.0 - 0.05 * ((double)mr->variability_bps / 3500.0));
}
