#include "eco_rules.h"
#include <math.h>

static const kl_eco_spec_t ECO_TABLE[KL_NUM_ECOSYSTEMS] = {
    /* 4 locked S06 ecosystems */
    {0,  KL_DIST_BETA,      3.20, 1.80, 0.64, 14.0, 3.2, 2.0, 1.15},
    {1,  KL_DIST_LOGNORMAL, 1.65, 0.42, 0.58, 12.0, 5.2, 3.1, 0.96},
    {2,  KL_DIST_WEIBULL,   2.10, 9.50, 0.55,  9.5, 4.4, 2.8, 0.88},
    {3,  KL_DIST_DISCRETE,  4.00, 1.00, 0.69, 16.5, 3.8, 4.3, 1.08},
    /* 26 ASUMSI/modelisasi synthetic allocation ecosystems */
    {4,  KL_DIST_BETA,      2.80, 1.60, 0.63, 15.0, 2.9, 1.9, 1.12},
    {5,  KL_DIST_WEIBULL,   1.90, 8.20, 0.61,  8.2, 3.1, 2.2, 0.94},
    {6,  KL_DIST_LOGNORMAL, 1.52, 0.38, 0.57, 13.5, 4.6, 3.4, 1.02},
    {7,  KL_DIST_DISCRETE,  4.00, 1.15, 0.66, 17.0, 4.0, 4.9, 1.05},
    {8,  KL_DIST_WEIBULL,   2.40,14.50, 0.68, 18.0, 4.8, 3.6, 1.18},
    {9,  KL_DIST_BETA,      3.60, 1.50, 0.71, 11.5, 2.5, 2.4, 1.10},
    {10, KL_DIST_BETA,      3.10, 1.90, 0.62, 12.5, 2.8, 2.7, 1.04},
    {11, KL_DIST_DISCRETE,  4.00, 0.90, 0.60, 13.0, 3.0, 3.8, 1.06},
    {12, KL_DIST_LOGNORMAL, 1.38, 0.35, 0.59, 11.8, 3.9, 2.6, 1.01},
    {13, KL_DIST_LOGNORMAL, 1.72, 0.46, 0.56, 10.8, 5.5, 2.9, 0.92},
    {14, KL_DIST_WEIBULL,   2.25,11.20, 0.64, 14.2, 4.1, 3.0, 1.09},
    {15, KL_DIST_BETA,      2.50, 2.10, 0.54, 12.2, 3.7, 2.5, 0.98},
    {16, KL_DIST_DISCRETE,  4.00, 1.08, 0.65, 15.8, 3.3, 4.6, 1.14},
    {17, KL_DIST_WEIBULL,   1.85, 9.80, 0.53, 10.2, 3.6, 3.2, 0.90},
    {18, KL_DIST_LOGNORMAL, 1.44, 0.40, 0.58, 11.4, 4.2, 2.9, 0.95},
    {19, KL_DIST_DISCRETE,  4.00, 0.85, 0.61, 13.8, 2.7, 3.6, 1.03},
    {20, KL_DIST_WEIBULL,   2.35,12.80, 0.67, 15.4, 3.5, 2.8, 1.11},
    {21, KL_DIST_LOGNORMAL, 1.58, 0.36, 0.60, 12.8, 4.5, 2.4, 1.07},
    {22, KL_DIST_LOGNORMAL, 1.80, 0.48, 0.55, 11.0, 5.9, 3.3, 0.89},
    {23, KL_DIST_BETA,      3.40, 1.40, 0.70, 16.0, 2.4, 1.8, 1.16},
    {24, KL_DIST_DISCRETE,  4.00, 0.95, 0.63, 12.6, 3.1, 4.1, 1.00},
    {25, KL_DIST_WEIBULL,   1.78, 8.90, 0.52,  9.2, 4.3, 3.5, 0.86},
    {26, KL_DIST_LOGNORMAL, 1.92, 0.50, 0.54, 10.6, 6.4, 3.7, 0.85},
    {27, KL_DIST_BETA,      2.95, 1.70, 0.63, 14.6, 2.2, 1.7, 1.13},
    {28, KL_DIST_BETA,      3.50, 1.55, 0.69, 13.4, 2.6, 2.1, 1.08},
    {29, KL_DIST_DISCRETE,  4.00, 1.02, 0.64, 17.5, 2.9, 4.4, 1.12}
};

void kl_eco_get_spec(int eco_id, kl_eco_spec_t *out) {
    int e = (eco_id < 0 || eco_id >= KL_NUM_ECOSYSTEMS) ? 0 : eco_id;
    *out = ECO_TABLE[e];
}

double kl_eco_sample_match(int eco_id, kl_rng_t *rng) {
    kl_eco_spec_t sp;
    kl_eco_get_spec(eco_id, &sp);
    double m = 0.5;
    if (sp.dist_family == KL_DIST_BETA) {
        m = kl_rng_beta(rng, sp.param_a, sp.param_b);
    } else {
        double a = 2.0 + 3.0 * sp.base_match_mean;
        double b = 2.0 + 3.0 * (1.0 - sp.base_match_mean);
        m = kl_rng_beta(rng, a, b);
    }
    if (m < 0.02) m = 0.02;
    if (m > 0.99) m = 0.99;
    return m;
}

double kl_eco_sample_transit_hr(int eco_id, kl_rng_t *rng, double dist_su) {
    kl_eco_spec_t sp;
    kl_eco_get_spec(eco_id, &sp);
    double t_hr = sp.base_transit_hr;
    if (sp.dist_family == KL_DIST_LOGNORMAL) {
        t_hr = kl_rng_lognormal(rng, sp.param_a, sp.param_b);
    } else {
        t_hr = sp.base_transit_hr * (0.75 + 0.50 * kl_rng_uniform01(rng));
    }
    t_hr = t_hr * (0.55 + dist_su / 60.0);
    if (t_hr < 0.3) t_hr = 0.3;
    if (t_hr > 36.0) t_hr = 36.0;
    return t_hr;
}

double kl_eco_sample_ischemia_limit_hr(int eco_id, kl_rng_t *rng, double regime_scale) {
    kl_eco_spec_t sp;
    kl_eco_get_spec(eco_id, &sp);
    double lim = sp.base_ischemia_hr;
    if (sp.dist_family == KL_DIST_WEIBULL) {
        lim = kl_rng_weibull(rng, sp.param_a, sp.param_b);
    } else {
        lim = sp.base_ischemia_hr * (0.85 + 0.30 * kl_rng_uniform01(rng));
    }
    lim *= regime_scale;
    if (lim < 2.5) lim = 2.5;
    if (lim > 48.0) lim = 48.0;
    return lim;
}

double kl_eco_sample_service_hr(int eco_id, kl_rng_t *rng) {
    kl_eco_spec_t sp;
    kl_eco_get_spec(eco_id, &sp);
    if (sp.dist_family == KL_DIST_DISCRETE) {
        double u = kl_rng_uniform01(rng);
        double mult = sp.param_b;
        if (u < 0.30) return 2.0 * mult;
        if (u < 0.68) return 4.0 * mult;
        if (u < 0.90) return 7.0 * mult;
        return 11.0 * mult;
    }
    return sp.base_service_hr * (0.7 + 0.6 * kl_rng_uniform01(rng));
}

void kl_eco_eval_benchmark(int eco_id, uint64_t seed, double *out_fulfill_pct,
                           double *out_expired_per_1000, double *out_wait_hr) {
    kl_rng_t rng;
    kl_rng_seed(&rng, kl_derive_seed(seed, (uint64_t)eco_id, 77ULL, 19ULL));
    kl_eco_spec_t sp;
    kl_eco_get_spec(eco_id, &sp);

    int64_t avail = 0;
    int64_t alloc = 0;
    int64_t exp_cnt = 0;
    double wait_sum = 0.0;

    for (int step = 0; step < 120; step++) {
        double match = kl_eco_sample_match(eco_id, &rng);
        double transit = kl_eco_sample_transit_hr(eco_id, &rng, 25.0 + (step % 5) * 10.0);
        double isc_lim = kl_eco_sample_ischemia_limit_hr(eco_id, &rng, 1.0);
        double svc = kl_eco_sample_service_hr(eco_id, &rng);
        double wait = svc * (0.6 + 0.8 * (1.0 / sp.base_cap_factor));

        int64_t batch = 100;
        avail += batch;
        if (wait + transit > isc_lim) {
            exp_cnt += (int64_t)(batch * 0.45);
            alloc += (int64_t)(batch * 0.35);
        } else if (match >= 0.45) {
            int64_t ok = (int64_t)(batch * (0.55 + 0.35 * match) * sp.base_cap_factor);
            if (ok > batch) ok = batch;
            alloc += ok;
            exp_cnt += (batch - ok) / 3;
        } else {
            alloc += (int64_t)(batch * 0.25);
        }
        wait_sum += wait;
    }

    *out_fulfill_pct = 100.0 * (double)alloc / (double)avail;
    *out_expired_per_1000 = 1000.0 * (double)exp_cnt / (double)avail;
    *out_wait_hr = wait_sum / 120.0;
}

int kl_eco_distinct_count(void) {
    double f[KL_NUM_ECOSYSTEMS];
    for (int e = 0; e < KL_NUM_ECOSYSTEMS; e++) {
        double exp_r, w_hr;
        kl_eco_eval_benchmark(e, 20261204ULL, &f[e], &exp_r, &w_hr);
    }
    int distinct = 0;
    for (int i = 0; i < KL_NUM_ECOSYSTEMS; i++) {
        int unique = 1;
        for (int j = 0; j < i; j++) {
            if (fabs(f[i] - f[j]) < 1e-4) {
                unique = 0;
                break;
            }
        }
        if (unique) distinct++;
    }
    return distinct;
}

int kl_eco_verify_all_rules(void) {
    kl_rng_t rng;
    kl_rng_seed(&rng, 987654321ULL);
    for (int e = 0; e < KL_NUM_ECOSYSTEMS; e++) {
        double m = kl_eco_sample_match(e, &rng);
        double t = kl_eco_sample_transit_hr(e, &rng, 30.0);
        double l = kl_eco_sample_ischemia_limit_hr(e, &rng, 1.0);
        double s = kl_eco_sample_service_hr(e, &rng);
        if (!isfinite(m) || !isfinite(t) || !isfinite(l) || !isfinite(s)) return 0;
        if (m <= 0.0 || m >= 1.0 || t <= 0.0 || l <= 0.0 || s <= 0.0) return 0;
    }
    return kl_eco_distinct_count() >= 20 ? 1 : 0;
}
