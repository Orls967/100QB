#include "analytics.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    uint32_t n;
    double sum_res;
    double sum_res2;
    double min_res;
    double max_res;
    double sum_srv;
    double sum_ovc;
    double sum_dmg;
    double sum_conf;
    double sum_cost;
    double sum_gini;
} BucketAcc;

static void acc_init(BucketAcc *b) {
    memset(b, 0, sizeof(*b));
    b->min_res = 1e300;
    b->max_res = -1e300;
}

static void acc_push(BucketAcc *b, const SyScenarioRow *r) {
    b->n++;
    b->sum_res += r->satoyama_resilience;
    b->sum_res2 += r->satoyama_resilience * r->satoyama_resilience;
    if (r->satoyama_resilience < b->min_res) b->min_res = r->satoyama_resilience;
    if (r->satoyama_resilience > b->max_res) b->max_res = r->satoyama_resilience;
    b->sum_srv += r->served_ratio;
    b->sum_ovc += r->overcrowding_idx;
    b->sum_dmg += r->eco_damage_idx;
    b->sum_conf += r->resident_conflict_idx;
    b->sum_cost += r->service_cost_k;
    b->sum_gini += r->equity_gini;
}

static SyFactorBucket acc_finalize(const BucketAcc *b) {
    SyFactorBucket fb;
    memset(&fb, 0, sizeof(fb));
    if (b->n == 0U) return fb;

    double dn = (double)b->n;
    fb.count = b->n;
    fb.mean_resilience = b->sum_res / dn;
    double var = (b->sum_res2 / dn) - (fb.mean_resilience * fb.mean_resilience);
    fb.std_resilience = (var > 0.0) ? sqrt(var) : 0.0;
    fb.min_resilience = b->min_res;
    fb.max_resilience = b->max_res;
    fb.mean_served = b->sum_srv / dn;
    fb.mean_overcrowd = b->sum_ovc / dn;
    fb.mean_eco_damage = b->sum_dmg / dn;
    fb.mean_conflict = b->sum_conf / dn;
    fb.mean_cost_k = b->sum_cost / dn;
    fb.mean_gini = b->sum_gini / dn;
    return fb;
}

static int cmp_dbl_asc(const void *a, const void *b) {
    double da = *(const double *)a;
    double db = *(const double *)b;
    return (da > db) - (da < db);
}

void sy_compute_deep_analytics(const SyRegistry *reg,
                               const SyScenarioRow *rows,
                               uint32_t n_rows,
                               const SyEcoAgg *eco_agg,
                               const SyAnalyticsSummary *ana,
                               SyDeepAnalytics *out) {
    memset(out, 0, sizeof(*out));

    BucketAcc dis_acc[SY_NUM_DISRUPTIONS];
    BucketAcc qual_acc[SY_NUM_QUALITIES];
    BucketAcc prc_acc[SY_NUM_PRICES];
    BucketAcc cap_acc[SY_NUM_CAPACITIES];
    BucketAcc con_acc[SY_NUM_CONTRACTS];
    BucketAcc pol_acc[SY_NUM_POLICIES];

    for (uint32_t i = 0; i < SY_NUM_DISRUPTIONS; ++i) acc_init(&dis_acc[i]);
    for (uint32_t i = 0; i < SY_NUM_QUALITIES; ++i) acc_init(&qual_acc[i]);
    for (uint32_t i = 0; i < SY_NUM_PRICES; ++i) acc_init(&prc_acc[i]);
    for (uint32_t i = 0; i < SY_NUM_CAPACITIES; ++i) acc_init(&cap_acc[i]);
    for (uint32_t i = 0; i < SY_NUM_CONTRACTS; ++i) acc_init(&con_acc[i]);
    for (uint32_t i = 0; i < SY_NUM_POLICIES; ++i) acc_init(&pol_acc[i]);

    for (uint32_t i = 0; i < n_rows; ++i) {
        const SyScenarioRow *r = &rows[i];
        if (r->dis_id < SY_NUM_DISRUPTIONS) acc_push(&dis_acc[r->dis_id], r);
        if (r->qual_id < SY_NUM_QUALITIES) acc_push(&qual_acc[r->qual_id], r);
        if (r->prc_id < SY_NUM_PRICES) acc_push(&prc_acc[r->prc_id], r);
        if (r->cap_id < SY_NUM_CAPACITIES) acc_push(&cap_acc[r->cap_id], r);
        if (r->con_id < SY_NUM_CONTRACTS) acc_push(&con_acc[r->con_id], r);
        if (r->pol_id < SY_NUM_POLICIES) acc_push(&pol_acc[r->pol_id], r);
    }

    for (uint32_t i = 0; i < SY_NUM_DISRUPTIONS; ++i) out->disruptions[i] = acc_finalize(&dis_acc[i]);
    for (uint32_t i = 0; i < SY_NUM_QUALITIES; ++i) out->qualities[i] = acc_finalize(&qual_acc[i]);
    for (uint32_t i = 0; i < SY_NUM_PRICES; ++i) out->prices[i] = acc_finalize(&prc_acc[i]);
    for (uint32_t i = 0; i < SY_NUM_CAPACITIES; ++i) out->capacities[i] = acc_finalize(&cap_acc[i]);
    for (uint32_t i = 0; i < SY_NUM_CONTRACTS; ++i) out->contracts[i] = acc_finalize(&con_acc[i]);
    for (uint32_t i = 0; i < SY_NUM_POLICIES; ++i) out->policies[i] = acc_finalize(&pol_acc[i]);

    int64_t s_off[3] = {0}, s_srv[3] = {0}, s_drej[3] = {0};
    int64_t c_off[3] = {0}, c_srv[3] = {0};
    double eco_srvs[SY_NUM_ECOSYSTEMS];
    double max_s = -1.0, min_s = 2.0;

    for (uint32_t e = 0; e < SY_NUM_ECOSYSTEMS; ++e) {
        uint8_t s = (uint8_t)reg->ecosystems[e].season;
        uint8_t c = (uint8_t)reg->ecosystems[e].category;
        if (s < 3U) {
            s_off[s] += eco_agg->eco_ledger[e].offered_ph;
            s_srv[s] += eco_agg->eco_ledger[e].served_ph;
            s_drej[s] += eco_agg->eco_drej_ph[e];
        }
        if (c < 3U) {
            c_off[c] += eco_agg->eco_ledger[e].offered_ph;
            c_srv[c] += eco_agg->eco_ledger[e].served_ph;
        }
        eco_srvs[e] = ana->eco_metrics[e].served_ratio;
        if (eco_srvs[e] > max_s) {
            max_s = eco_srvs[e];
            out->top_eco_id = (uint16_t)e;
        }
        if (eco_srvs[e] < min_s) {
            min_s = eco_srvs[e];
            out->bottom_eco_id = (uint16_t)e;
        }
    }

    for (int k = 0; k < 3; ++k) {
        if (s_off[k] > 0) {
            out->season_served[k] = (double)s_srv[k] / (double)s_off[k];
            out->season_drej[k] = (double)s_drej[k] / (double)s_off[k];
        }
        if (c_off[k] > 0) {
            out->cat_served[k] = (double)c_srv[k] / (double)c_off[k];
        }
    }

    double mean_e = 0.0;
    for (uint32_t e = 0; e < SY_NUM_ECOSYSTEMS; ++e) mean_e += eco_srvs[e];
    mean_e /= (double)SY_NUM_ECOSYSTEMS;
    double var_e = 0.0;
    for (uint32_t e = 0; e < SY_NUM_ECOSYSTEMS; ++e) {
        double d = eco_srvs[e] - mean_e;
        var_e += d * d;
    }
    out->eco_dispersion_std = sqrt(var_e / (double)SY_NUM_ECOSYSTEMS);

    qsort(eco_srvs, SY_NUM_ECOSYSTEMS, sizeof(double), cmp_dbl_asc);
    out->eco_dispersion_iqr = eco_srvs[37] - eco_srvs[12];
}
