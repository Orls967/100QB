#include "pingheng_io.h"
#include "rng.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int ph_validate_csv_columns_and_const(const PhScenarioBatch *batch, int *out_const_cols,
                                      int *out_bad_rows, char *out_vacuous, size_t vac_sz) {
    if (batch->count <= 0) {
        *out_const_cols = 0;
        *out_bad_rows = 1;
        return 0;
    }

    double mins[13], maxs[13];
    for (int c = 0; c < 13; ++c) {
        mins[c] = 1e30;
        maxs[c] = -1e30;
    }

    int bad = 0;
    for (int32_t i = 0; i < batch->count; ++i) {
        const PhScenarioRow *r = &batch->rows[i];
        double vals[13] = {
            (double)r->offered_mwh, (double)r->delivered_mwh, (double)r->stored_mwh,
            (double)r->rejected_mwh, (double)r->lost_mwh, (double)r->queued_mwh,
            r->delivered_ratio, r->curtailment_ratio, r->unserved_ratio,
            r->congestion_idx, r->emission_intensity, r->unit_dispatch_cost, r->stability_score
        };
        for (int c = 0; c < 13; ++c) {
            if (!isfinite(vals[c])) {
                bad++;
            } else {
                if (vals[c] < mins[c]) mins[c] = vals[c];
                if (vals[c] > maxs[c]) maxs[c] = vals[c];
            }
        }
        if (r->delivered_ratio < -1e-9 || r->delivered_ratio > 1.0 + 1e-9) bad++;
        if (r->stability_score < -1e-9 || r->stability_score > 1.0 + 1e-9) bad++;
    }

    int const_cols = 0;
    if (out_vacuous && vac_sz > 0) out_vacuous[0] = '\0';
    const char *col_names[13] = {
        "offered_mwh", "delivered_mwh", "stored_mwh", "rejected_mwh", "lost_mwh", "queued_mwh",
        "delivered_ratio", "curtailment_ratio", "unserved_ratio", "congestion_idx",
        "emission_intensity", "unit_dispatch_cost", "stability_score"
    };
    for (int c = 0; c < 13; ++c) {
        if (fabs(maxs[c] - mins[c]) <= 1e-12) {
            const_cols++;
            if (out_vacuous && strlen(out_vacuous) + 40 < vac_sz) {
                if (out_vacuous[0] != '\0') strcat(out_vacuous, ", ");
                strcat(out_vacuous, "\"const_");
                strcat(out_vacuous, col_names[c]);
                strcat(out_vacuous, "\"");
            }
        }
    }

    *out_const_cols = const_cols;
    *out_bad_rows = bad;
    return (const_cols == 0 && bad == 0) ? 1 : 0;
}

static int count_substr(const char *haystack, const char *needle) {
    int cnt = 0;
    size_t nlen = strlen(needle);
    if (nlen == 0) return 0;
    const char *p = haystack;
    while ((p = strstr(p, needle)) != NULL) {
        cnt++;
        p += nlen;
    }
    return cnt;
}

int ph_validate_results_json_schema(const char *path) {
    FILE *fp = fopen(path, "rb");
    if (!fp) return 0;
    fseek(fp, 0, SEEK_END);
    long sz = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    if (sz <= 0 || sz >= 200 * 1024) {
        fclose(fp);
        return 0;
    }
    char *buf = (char *)malloc((size_t)sz + 1);
    if (!buf) {
        fclose(fp);
        return 0;
    }
    size_t rd = fread(buf, 1, (size_t)sz, fp);
    buf[rd] = '\0';
    fclose(fp);

    const char *req_keys[] = {
        "\"run_completed_without_errors\"",
        "\"criteria\"",
        "\"all_pairs_audit\"",
        "\"determinism\"",
        "\"vacuous_flags\"",
        "\"runtime\"",
        "\"counts\"",
        "\"schema_audit\""
    };
    int ok = 1;
    for (int i = 0; i < 8; ++i) {
        if (!strstr(buf, req_keys[i])) {
            ok = 0;
            break;
        }
    }
    if (strstr(buf, "\"status\": \"gagal\"")) ok = 0;

    int c_tercapai = count_substr(buf, "\"status\": \"tercapai\"");
    int c_sebagian = count_substr(buf, "\"status\": \"sebagian\"");
    int c_belum = count_substr(buf, "\"status\": \"belum tercapai\"");
    int c_hampa = count_substr(buf, "\"status\": \"hampa\"");
    int c_unk = count_substr(buf, "\"status\": \"belum diketahui\"");
    if (c_tercapai + c_sebagian + c_belum + c_hampa + c_unk != PH_NUM_CRITERIA) {
        ok = 0;
    }

    free(buf);
    return ok;
}

int ph_validate_csv_gz_reconcile(const char *gz_path, const PhScenarioBatch *batch,
                                 uint64_t seed, int sample_rows) {
    char cmd[640];
    snprintf(cmd, sizeof(cmd), "gzip -dc \"%s\"", gz_path);
    FILE *pp = popen(cmd, "r");
    if (!pp) return 0;

    char line[512];
    if (!fgets(line, sizeof(line), pp)) {
        pclose(pp);
        return 0;
    }

    int32_t *targets = (int32_t *)calloc((size_t)batch->count, sizeof(int32_t));
    if (!targets) {
        pclose(pp);
        return 0;
    }
    PhXoshiro256 rng;
    ph_rng_seed(&rng, seed ^ 0xABCD12345678ULL);
    int picked = 0;
    while (picked < sample_rows && picked < batch->count) {
        int32_t idx = (int32_t)(ph_rng_next(&rng) % (uint64_t)batch->count);
        if (!targets[idx]) {
            targets[idx] = 1;
            picked++;
        }
    }

    int32_t row_idx = 0;
    int matched = 0;
    int mismatched = 0;
    while (fgets(line, sizeof(line), pp)) {
        if (row_idx < batch->count && targets[row_idx]) {
            int sid = -1;
            long long off = 0, del = 0;
            if (sscanf(line, "sc_%*d,%d,%*d,%*d,%*d,%*d,%*d,%*d,%lld,%lld", &sid, &off, &del) == 3) {
                if (sid == batch->rows[row_idx].scenario_id &&
                    off == batch->rows[row_idx].offered_mwh &&
                    del == batch->rows[row_idx].delivered_mwh) {
                    matched++;
                } else {
                    mismatched++;
                }
            } else {
                mismatched++;
            }
        }
        row_idx++;
    }
    free(targets);
    pclose(pp);
    return (mismatched == 0 && matched == picked) ? 1 : 0;
}

int ph_validate_ecosystems_csv_sum(const char *eco_csv_path, const PhEnergyLedger *ref_total) {
    FILE *fp = fopen(eco_csv_path, "r");
    if (!fp) return 0;
    char line[512];
    if (!fgets(line, sizeof(line), fp)) {
        fclose(fp);
        return 0;
    }
    PhEnergyLedger sum;
    ph_ledger_reset(&sum);
    int rows = 0;
    while (fgets(line, sizeof(line), fp)) {
        long long o = 0, d = 0, s = 0, r = 0, l = 0, q = 0;
        if (sscanf(line, "%*d,%*[^,],%*[^,],%*[^,],%*[^,],%*lf,%lld,%lld,%lld,%lld,%lld,%lld",
                   &o, &d, &s, &r, &l, &q) == 6) {
            sum.offered += o;
            sum.delivered += d;
            sum.stored += s;
            sum.rejected += r;
            sum.lost += l;
            sum.queued += q;
            rows++;
        }
    }
    fclose(fp);
    if (rows != PH_NUM_ECOSYSTEMS) return 0;
    return (sum.offered == ref_total->offered && sum.delivered == ref_total->delivered &&
            sum.stored == ref_total->stored && sum.rejected == ref_total->rejected &&
            sum.lost == ref_total->lost && sum.queued == ref_total->queued) ? 1 : 0;
}

int ph_validate_samples_parity(const char *out_dir, const PhScenarioBatch *batch) {
    int n = batch->count < PH_NUM_SAMPLES ? batch->count : PH_NUM_SAMPLES;
    char path[512];
    char line[512];
    for (int i = 0; i < n; ++i) {
        snprintf(path, sizeof(path), "%s/samples/sc_%05d.csv", out_dir, i);
        FILE *fp = fopen(path, "r");
        if (!fp) return 0;
        if (!fgets(line, sizeof(line), fp) || !fgets(line, sizeof(line), fp)) {
            fclose(fp);
            return 0;
        }
        fclose(fp);
        int sid = -1;
        long long off = 0, del = 0;
        if (sscanf(line, "%d,%*d,%*d,%*d,%*d,%*d,%*d,%lld,%lld", &sid, &off, &del) != 3) return 0;
        if (sid != batch->rows[i].scenario_id || off != batch->rows[i].offered_mwh ||
            del != batch->rows[i].delivered_mwh) {
            return 0;
        }
    }
    return 1;
}

int ph_validate_svgs_xml_and_size(const char *out_dir, int expected_count) {
    char path[512];
    char buf[16384];
    int step = expected_count > 200 ? (expected_count / 200) : 1;
    for (int i = 0; i < expected_count; i += step) {
        snprintf(path, sizeof(path), "%s/svgs/svg_%05d.svg", out_dir, i);
        FILE *fp = fopen(path, "rb");
        if (!fp) return 0;
        size_t rd = fread(buf, 1, sizeof(buf) - 1, fp);
        fclose(fp);
        if (rd == 0 || rd > 15360) return 0;
        buf[rd] = '\0';
        if (strncmp(buf, "<svg ", 5) != 0 || !strstr(buf, "</svg>")) return 0;
    }
    return 1;
}
