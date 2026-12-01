#include "telemetry_report.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int cmp_double_asc(const void *a, const void *b) {
    double da = *(const double *)a;
    double db = *(const double *)b;
    if (da < db) return -1;
    if (da > db) return 1;
    return 0;
}

static NgQuantileStats compute_qstats(double *buf, int n) {
    NgQuantileStats qs;
    memset(&qs, 0, sizeof(qs));
    if (n <= 0) return qs;

    double sum = 0.0;
    for (int i = 0; i < n; ++i) sum += buf[i];
    qs.mean = sum / (double)n;

    double sq = 0.0;
    for (int i = 0; i < n; ++i) {
        double d = buf[i] - qs.mean;
        sq += d * d;
    }
    qs.sd = (n > 1) ? sqrt(sq / (double)(n - 1)) : 0.0;

    qsort(buf, (size_t)n, sizeof(double), cmp_double_asc);
    qs.min_val = buf[0];
    qs.max_val = buf[n - 1];
    qs.p05 = buf[(int)(0.05 * (double)(n - 1))];
    qs.p50 = buf[(int)(0.50 * (double)(n - 1))];
    qs.p95 = buf[(int)(0.95 * (double)(n - 1))];
    return qs;
}

typedef struct {
    int count;
    double settled_sum;
    double netted_sum;
    double rejected_sum;
    double lost_sum;
    double contagion_sum;
    double latency_sum;
} NgSliceAccum;

static void accum_row(NgSliceAccum *acc, const NgScenarioRow *r) {
    acc->count++;
    acc->settled_sum += r->settled_ratio;
    acc->netted_sum += r->netted_ratio;
    acc->rejected_sum += r->rejected_ratio;
    acc->lost_sum += r->lost_ratio;
    acc->contagion_sum += r->contagion_index;
    acc->latency_sum += r->clearing_latency;
}

static void write_slice_array_json(FILE *fp, const char *key, const NgSliceAccum *arr, int len,
                                   const char *prefix, int trailing_comma) {
    fprintf(fp, "  \"%s\": [\n", key);
    for (int i = 0; i < len; ++i) {
        double c = (arr[i].count > 0) ? (double)arr[i].count : 1.0;
        fprintf(fp,
                "    {\"id\": \"%s%d\", \"count\": %d, \"settled\": %.5f, \"netted\": %.5f, "
                "\"rejected\": %.5f, \"lost\": %.5f, \"contagion\": %.5f, \"latency\": %.5f}%s\n",
                prefix, i, arr[i].count,
                arr[i].settled_sum / c, arr[i].netted_sum / c, arr[i].rejected_sum / c,
                arr[i].lost_sum / c, arr[i].contagion_sum / c, arr[i].latency_sum / c,
                (i < len - 1) ? "," : "");
    }
    fprintf(fp, "  ]%s\n", trailing_comma ? "," : "");
}

NgTelemetrySummary ng_telemetry_compute(const NgScenarioBatch *batch) {
    NgTelemetrySummary ts;
    memset(&ts, 0, sizeof(ts));
    int n = batch->num_rows;
    if (n <= 0) return ts;

    double *buf = (double *)malloc((size_t)n * sizeof(double));
    if (!buf) return ts;

    for (int i = 0; i < n; ++i) buf[i] = batch->rows[i].settled_ratio;
    ts.settled = compute_qstats(buf, n);

    for (int i = 0; i < n; ++i) buf[i] = batch->rows[i].netted_ratio;
    ts.netted = compute_qstats(buf, n);

    for (int i = 0; i < n; ++i) buf[i] = batch->rows[i].rejected_ratio;
    ts.rejected = compute_qstats(buf, n);

    for (int i = 0; i < n; ++i) buf[i] = batch->rows[i].lost_ratio;
    ts.lost = compute_qstats(buf, n);

    for (int i = 0; i < n; ++i) buf[i] = batch->rows[i].contagion_index;
    ts.contagion = compute_qstats(buf, n);

    for (int i = 0; i < n; ++i) buf[i] = batch->rows[i].clearing_latency;
    ts.latency = compute_qstats(buf, n);

    free(buf);
    return ts;
}

static void write_qs_json(FILE *fp, const char *name, const NgQuantileStats *q, int trailing_comma) {
    fprintf(fp,
            "  \"%s\": {\"mean\": %.5f, \"sd\": %.5f, \"min\": %.5f, \"p05\": %.5f, "
            "\"p50\": %.5f, \"p95\": %.5f, \"max\": %.5f}%s\n",
            name, q->mean, q->sd, q->min_val, q->p05, q->p50, q->p95, q->max_val,
            trailing_comma ? "," : "");
}

int ng_telemetry_write_json(const char *out_dir, const NgTelemetrySummary *ts) {
    char path[768];
    snprintf(path, sizeof(path), "%s/telemetry_summary.json", out_dir);
    FILE *fp = fopen(path, "w");
    if (!fp) return 0;
    fputs("{\n", fp);
    write_qs_json(fp, "settled_ratio", &ts->settled, 1);
    write_qs_json(fp, "netted_ratio", &ts->netted, 1);
    write_qs_json(fp, "rejected_ratio", &ts->rejected, 1);
    write_qs_json(fp, "lost_ratio", &ts->lost, 1);
    write_qs_json(fp, "contagion_index", &ts->contagion, 1);
    write_qs_json(fp, "clearing_latency", &ts->latency, 0);
    fputs("}\n", fp);
    fclose(fp);
    return 1;
}

int ng_telemetry_write_breakdowns(const char *out_dir, const NgScenarioBatch *batch) {
    NgSliceAccum by_d[NG_NUM_DISRUPTIONS];
    NgSliceAccum by_q[NG_NUM_QUALITIES];
    NgSliceAccum by_f[NG_NUM_FUNDING];
    NgSliceAccum by_k[NG_NUM_CAPACITIES];
    NgSliceAccum by_m[NG_NUM_CONTRACTS];
    NgSliceAccum by_p[NG_NUM_POLICIES];

    memset(by_d, 0, sizeof(by_d));
    memset(by_q, 0, sizeof(by_q));
    memset(by_f, 0, sizeof(by_f));
    memset(by_k, 0, sizeof(by_k));
    memset(by_m, 0, sizeof(by_m));
    memset(by_p, 0, sizeof(by_p));

    for (int i = 0; i < batch->num_rows; ++i) {
        const NgScenarioRow *r = &batch->rows[i];
        if (r->disruption < NG_NUM_DISRUPTIONS) accum_row(&by_d[r->disruption], r);
        if (r->quality < NG_NUM_QUALITIES) accum_row(&by_q[r->quality], r);
        if (r->funding < NG_NUM_FUNDING) accum_row(&by_f[r->funding], r);
        if (r->capacity < NG_NUM_CAPACITIES) accum_row(&by_k[r->capacity], r);
        if (r->contract < NG_NUM_CONTRACTS) accum_row(&by_m[r->contract], r);
        if (r->policy < NG_NUM_POLICIES) accum_row(&by_p[r->policy], r);
    }

    char path[768];
    snprintf(path, sizeof(path), "%s/telemetry_breakdowns.json", out_dir);
    FILE *fp = fopen(path, "w");
    if (!fp) return 0;
    fputs("{\n", fp);
    write_slice_array_json(fp, "by_disruption", by_d, NG_NUM_DISRUPTIONS, "D", 1);
    write_slice_array_json(fp, "by_quality", by_q, NG_NUM_QUALITIES, "Q", 1);
    write_slice_array_json(fp, "by_funding", by_f, NG_NUM_FUNDING, "F", 1);
    write_slice_array_json(fp, "by_capacity", by_k, NG_NUM_CAPACITIES, "K", 1);
    write_slice_array_json(fp, "by_contract", by_m, NG_NUM_CONTRACTS, "M", 1);
    write_slice_array_json(fp, "by_policy", by_p, NG_NUM_POLICIES, "P", 0);
    fputs("}\n", fp);
    fclose(fp);
    return 1;
}
