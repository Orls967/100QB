#include "analytics.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    uint32_t n;
    double sum_res;
    double sum_res2;
    double min_res;
    double max_res;
    double sum_util;
    double sum_salt;
    double sum_crop;
    double sum_conf;
    double sum_cost;
    double sum_gini;
} BucketAcc;

static void acc_init(BucketAcc *b) {
    memset(b, 0, sizeof(*b));
    b->min_res = 1e300;
    b->max_res = -1e300;
}

static void acc_push(BucketAcc *b, const DjScenarioRow *r) {
    b->n++;
    b->sum_res += r->basin_resilience_score;
    b->sum_res2 += r->basin_resilience_score * r->basin_resilience_score;
    if (r->basin_resilience_score < b->min_res) b->min_res = r->basin_resilience_score;
    if (r->basin_resilience_score > b->max_res) b->max_res = r->basin_resilience_score;
    b->sum_util += r->utilization_ratio;
    b->sum_salt += r->salt_intrusion_idx;
    b->sum_crop += r->crop_failure_idx;
    b->sum_conf += r->upstream_downstream_conflict_idx;
    b->sum_cost += r->conveyance_cost_k;
    b->sum_gini += r->equity_gini;
}

static DjFactorBucket acc_finalize(const BucketAcc *b) {
    DjFactorBucket fb;
    memset(&fb, 0, sizeof(fb));
    if (b->n == 0U) return fb;

    double dn = (double)b->n;
    fb.count = b->n;
    fb.mean_resilience = b->sum_res / dn;
    double var = (b->sum_res2 / dn) - (fb.mean_resilience * fb.mean_resilience);
    fb.std_resilience = (var > 0.0) ? sqrt(var) : 0.0;
    fb.min_resilience = b->min_res;
    fb.max_resilience = b->max_res;
    fb.mean_utilization = b->sum_util / dn;
    fb.mean_salt_idx = b->sum_salt / dn;
    fb.mean_crop_fail = b->sum_crop / dn;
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

void dj_compute_deep_analytics(const DjRegistry *reg,
                               const DjScenarioRow *rows,
                               uint32_t n_rows,
                               const DjEcoAgg *eco_agg,
                               const DjAnalyticsSummary *ana,
                               DjDeepAnalytics *out) {
    memset(out, 0, sizeof(*out));

    BucketAcc dis_acc[DJ_NUM_DISRUPTIONS];
    BucketAcc qual_acc[DJ_NUM_QUALITIES];
    BucketAcc tar_acc[DJ_NUM_TARIFFS];
    BucketAcc cap_acc[DJ_NUM_CAPACITIES];
    BucketAcc con_acc[DJ_NUM_CONTRACTS];
    BucketAcc pol_acc[DJ_NUM_POLICIES];

    for (uint32_t i = 0; i < DJ_NUM_DISRUPTIONS; ++i) acc_init(&dis_acc[i]);
    for (uint32_t i = 0; i < DJ_NUM_QUALITIES; ++i) acc_init(&qual_acc[i]);
    for (uint32_t i = 0; i < DJ_NUM_TARIFFS; ++i) acc_init(&tar_acc[i]);
    for (uint32_t i = 0; i < DJ_NUM_CAPACITIES; ++i) acc_init(&cap_acc[i]);
    for (uint32_t i = 0; i < DJ_NUM_CONTRACTS; ++i) acc_init(&con_acc[i]);
    for (uint32_t i = 0; i < DJ_NUM_POLICIES; ++i) acc_init(&pol_acc[i]);

    for (uint32_t i = 0; i < n_rows; ++i) {
        const DjScenarioRow *r = &rows[i];
        if (r->dis_id < DJ_NUM_DISRUPTIONS) acc_push(&dis_acc[r->dis_id], r);
        if (r->qual_id < DJ_NUM_QUALITIES) acc_push(&qual_acc[r->qual_id], r);
        if (r->tar_id < DJ_NUM_TARIFFS) acc_push(&tar_acc[r->tar_id], r);
        if (r->cap_id < DJ_NUM_CAPACITIES) acc_push(&cap_acc[r->cap_id], r);
        if (r->con_id < DJ_NUM_CONTRACTS) acc_push(&con_acc[r->con_id], r);
        if (r->pol_id < DJ_NUM_POLICIES) acc_push(&pol_acc[r->pol_id], r);
    }

    for (uint32_t i = 0; i < DJ_NUM_DISRUPTIONS; ++i) out->disruptions[i] = acc_finalize(&dis_acc[i]);
    for (uint32_t i = 0; i < DJ_NUM_QUALITIES; ++i) out->qualities[i] = acc_finalize(&qual_acc[i]);
    for (uint32_t i = 0; i < DJ_NUM_TARIFFS; ++i) out->tariffs[i] = acc_finalize(&tar_acc[i]);
    for (uint32_t i = 0; i < DJ_NUM_CAPACITIES; ++i) out->capacities[i] = acc_finalize(&cap_acc[i]);
    for (uint32_t i = 0; i < DJ_NUM_CONTRACTS; ++i) out->contracts[i] = acc_finalize(&con_acc[i]);
    for (uint32_t i = 0; i < DJ_NUM_POLICIES; ++i) out->policies[i] = acc_finalize(&pol_acc[i]);

    /* Zone-level aggregation across Upstream, Midstream, Downstream */
    int64_t z_off[3] = {0}, z_util[3] = {0}, z_qrej[3] = {0}, z_loss[3] = {0};
    double eco_utils[DJ_NUM_ECOSYSTEMS];
    double max_u = -1.0, min_u = 2.0;

    for (uint32_t e = 0; e < DJ_NUM_ECOSYSTEMS; ++e) {
        uint8_t z = (uint8_t)reg->ecosystems[e].zone;
        if (z < 3U) {
            z_off[z] += eco_agg->eco_ledger[e].offered_kl;
            z_util[z] += eco_agg->eco_ledger[e].utilized_kl;
            z_qrej[z] += eco_agg->eco_qrej_kl[e];
            z_loss[z] += eco_agg->eco_ledger[e].lost_kl;
        }
        eco_utils[e] = ana->eco_metrics[e].utilization_ratio;
        if (eco_utils[e] > max_u) {
            max_u = eco_utils[e];
            out->top_eco_id = (uint16_t)e;
        }
        if (eco_utils[e] < min_u) {
            min_u = eco_utils[e];
            out->bottom_eco_id = (uint16_t)e;
        }
    }

    for (int z = 0; z < 3; ++z) {
        if (z_off[z] > 0) {
            out->zone_utilization[z] = (double)z_util[z] / (double)z_off[z];
            out->zone_quality_reject[z] = (double)z_qrej[z] / (double)z_off[z];
            out->zone_loss_ratio[z] = (double)z_loss[z] / (double)z_off[z];
        }
    }

    double mean_e = 0.0;
    for (uint32_t e = 0; e < DJ_NUM_ECOSYSTEMS; ++e) mean_e += eco_utils[e];
    mean_e /= (double)DJ_NUM_ECOSYSTEMS;
    double var_e = 0.0;
    for (uint32_t e = 0; e < DJ_NUM_ECOSYSTEMS; ++e) {
        double d = eco_utils[e] - mean_e;
        var_e += d * d;
    }
    out->eco_dispersion_std = sqrt(var_e / (double)DJ_NUM_ECOSYSTEMS);

    qsort(eco_utils, DJ_NUM_ECOSYSTEMS, sizeof(double), cmp_dbl_asc);
    out->eco_dispersion_iqr = eco_utils[30] - eco_utils[10];
}

static void write_bucket_rows(FILE *fp, const char *dim, uint32_t n,
                              const DjFactorBucket *b) {
    for (uint32_t i = 0; i < n; ++i) {
        fprintf(fp, "%s,%u,%u,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.3f,%.6f\n",
                dim, (unsigned)i, (unsigned)b[i].count,
                b[i].mean_resilience, b[i].std_resilience,
                b[i].min_resilience, b[i].max_resilience,
                b[i].mean_utilization, b[i].mean_salt_idx,
                b[i].mean_crop_fail, b[i].mean_conflict,
                b[i].mean_cost_k, b[i].mean_gini);
    }
}

bool dj_write_deep_analytics_csvs(const char *out_dir,
                                  const DjRegistry *reg,
                                  const DjAnalyticsSummary *ana,
                                  const DjDeepAnalytics *deep) {
    char path[512];

    snprintf(path, sizeof(path), "%s/audits/factor_sweep.csv", out_dir);
    FILE *fp = fopen(path, "wb");
    if (!fp) return false;
    fprintf(fp, "dimension,level,count,mean_resilience,std_resilience,min_resilience,"
                "max_resilience,mean_utilization,mean_salt_idx,mean_crop_fail,"
                "mean_conflict,mean_cost_k,mean_gini\n");
    write_bucket_rows(fp, "disruption", DJ_NUM_DISRUPTIONS, deep->disruptions);
    write_bucket_rows(fp, "quality", DJ_NUM_QUALITIES, deep->qualities);
    write_bucket_rows(fp, "tariff", DJ_NUM_TARIFFS, deep->tariffs);
    write_bucket_rows(fp, "capacity", DJ_NUM_CAPACITIES, deep->capacities);
    write_bucket_rows(fp, "contract", DJ_NUM_CONTRACTS, deep->contracts);
    write_bucket_rows(fp, "policy", DJ_NUM_POLICIES, deep->policies);
    fclose(fp);

    snprintf(path, sizeof(path), "%s/audits/policy_pareto.csv", out_dir);
    fp = fopen(path, "wb");
    if (!fp) return false;
    fprintf(fp, "policy_id,code,name,mean_resilience,mean_cost_k,pareto_optimal\n");
    for (uint32_t p = 0; p < DJ_NUM_POLICIES; ++p) {
        fprintf(fp, "%u,%s,%s,%.6f,%.3f,%s\n",
                (unsigned)p, reg->policies[p].code, reg->policies[p].name,
                ana->policy_mean_resilience[p], ana->policy_mean_cost_k[p],
                ana->policy_pareto[p] ? "true" : "false");
    }
    fclose(fp);

    snprintf(path, sizeof(path), "%s/audits/zone_matrix.csv", out_dir);
    fp = fopen(path, "wb");
    if (!fp) return false;
    static const char *znames[3] = {"Upstream", "Midstream", "Downstream"};
    fprintf(fp, "zone_id,zone_name,utilization_ratio,quality_reject_ratio,loss_ratio\n");
    for (int z = 0; z < 3; ++z) {
        fprintf(fp, "%d,%s,%.6f,%.6f,%.6f\n",
                z, znames[z], deep->zone_utilization[z],
                deep->zone_quality_reject[z], deep->zone_loss_ratio[z]);
    }
    fclose(fp);

    snprintf(path, sizeof(path), "%s/audits/ecosystem_ranking.csv", out_dir);
    fp = fopen(path, "wb");
    if (!fp) return false;
    fprintf(fp, "eco_id,code,name,zone,utilization_ratio,quality_reject_ratio,specific_metric_bp,target_bp,meets_benchmark\n");
    for (uint32_t e = 0; e < DJ_NUM_ECOSYSTEMS; ++e) {
        const DjEcoMetricResult *em = &ana->eco_metrics[e];
        fprintf(fp, "%u,%s,%s,%u,%.6f,%.6f,%.2f,%d,%s\n",
                (unsigned)e, reg->ecosystems[e].code, reg->ecosystems[e].name,
                (unsigned)reg->ecosystems[e].zone, em->utilization_ratio,
                em->quality_reject_ratio, em->specific_metric_bp,
                em->benchmark_target_bp, em->meets_benchmark ? "true" : "false");
    }
    fclose(fp);

    return true;
}
