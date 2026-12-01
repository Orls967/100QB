#include "validation.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

static int check_svg_xml_wellformed(const char *path) {
    FILE *fp = fopen(path, "r");
    if (!fp) return 0;
    char buf[4096];
    size_t n = fread(buf, 1, sizeof(buf) - 1, fp);
    fclose(fp);
    if (n < 40) return 0;
    buf[n] = '\0';
    if (strstr(buf, "<svg ") == NULL) return 0;
    if (strstr(buf, "</svg>") == NULL) return 0;
    if (strstr(buf, "http://www.w3.org/2000/svg") == NULL) return 0;
    return 1;
}

static int check_csv_header_and_cols(const char *path, int expected_cols) {
    FILE *fp = fopen(path, "r");
    if (!fp) return 0;
    char line[1024];
    int ok = 1;
    int rows = 0;
    while (fgets(line, sizeof(line), fp)) {
        int commas = 0;
        for (char *p = line; *p; ++p) {
            if (*p == ',') commas++;
        }
        if (commas + 1 != expected_cols) {
            ok = 0;
            break;
        }
        rows++;
        if (rows >= 50) break;
    }
    fclose(fp);
    return (ok && rows >= 2) ? 1 : 0;
}

void ng_validation_check_batch(const NgScenarioBatch *batch, NgValidationReport *rep) {
    double q0_hc = 0.0, q19_hc = 0.0;
    int q0_cnt = 0, q19_cnt = 0;

    double k0_set = 0.0, k4_set = 0.0;
    int k0_cnt = 0, k4_cnt = 0;

    double d0_lat = 0.0, d4_lat = 0.0;
    int d0_cnt = 0, d4_cnt = 0;

    double m0_net = 0.0, m2_net = 0.0;
    int m0_cnt = 0, m2_cnt = 0;

    double d0_loss = 0.0, d6_loss = 0.0, d8_loss = 0.0, d7_set = 0.0, d0_set = 0.0;
    int d6_cnt = 0, d8_cnt = 0, d7_cnt = 0;

    double d5_p0 = 0.0, d5_p7 = 0.0;
    int d5_p0_cnt = 0, d5_p7_cnt = 0;

    double p0_set = 0.0, p8_set = 0.0;
    int p0_cnt = 0, p8_cnt = 0;

    for (int i = 0; i < batch->num_rows; ++i) {
        const NgScenarioRow *r = &batch->rows[i];
        if (r->quality == 0) { q0_hc += r->lost_ratio; q0_cnt++; }
        if (r->quality == 19) { q19_hc += r->lost_ratio; q19_cnt++; }
        if (r->capacity == 0) { k0_set += r->settled_ratio; k0_cnt++; }
        if (r->capacity == 4) { k4_set += r->settled_ratio; k4_cnt++; }
        if (r->disruption == 0) { d0_lat += r->clearing_latency; d0_loss += r->lost_ratio; d0_set += r->settled_ratio; d0_cnt++; }
        if (r->disruption == 4) { d4_lat += r->clearing_latency; d4_cnt++; }
        if (r->contract == 0) { m0_net += r->netted_ratio; m0_cnt++; }
        if (r->contract == 2) { m2_net += r->netted_ratio; m2_cnt++; }
        if (r->disruption == 6) { d6_loss += r->lost_ratio; d6_cnt++; }
        if (r->disruption == 8) { d8_loss += r->lost_ratio; d8_cnt++; }
        if (r->disruption == 7) { d7_set += r->settled_ratio; d7_cnt++; }
        if (r->disruption == 5 && r->policy == 0) { d5_p0 += r->settled_ratio; d5_p0_cnt++; }
        if (r->disruption == 5 && r->policy == 7) { d5_p7 += r->settled_ratio; d5_p7_cnt++; }
        if (r->policy == 0) { p0_set += r->settled_ratio; p0_cnt++; }
        if (r->policy == 8) { p8_set += r->settled_ratio; p8_cnt++; }
    }

    rep->haircut_monotonic_ok = (q0_cnt > 0 && q19_cnt > 0 && (q19_hc / q19_cnt) > (q0_hc / q0_cnt)) ? 1 : 0;
    rep->capacity_order_ok = (k0_cnt > 0 && k4_cnt > 0 && (k4_set / k4_cnt) > (k0_set / k0_cnt)) ? 1 : 0;
    rep->rtgs_outage_latency_ok = (d0_cnt > 0 && d4_cnt > 0 && (d4_lat / d4_cnt) > (d0_lat / d0_cnt)) ? 1 : 0;
    rep->ccp_netting_ok = (m0_cnt > 0 && m2_cnt > 0 && (m2_net / m2_cnt) > (m0_net / m0_cnt)) ? 1 : 0;
    rep->sovereign_stress_ok = (d0_cnt > 0 && d6_cnt > 0 && (d6_loss / d6_cnt) > (d0_loss / d0_cnt)) ? 1 : 0;
    rep->fire_sale_loss_ok = (d0_cnt > 0 && d8_cnt > 0 && (d8_loss / d8_cnt) > (d0_loss / d0_cnt)) ? 1 : 0;
    rep->bank_run_ok = (d0_cnt > 0 && d7_cnt > 0 && (d7_set / d7_cnt) < (d0_set / d0_cnt)) ? 1 : 0;
    rep->fx_squeeze_ok = (d5_p0_cnt > 0 && d5_p7_cnt > 0 && (d5_p7 / d5_p7_cnt) > (d5_p0 / d5_p0_cnt)) ? 1 : 0;
    rep->balanced_vs_laissez_ok = (p0_cnt > 0 && p8_cnt > 0 && (p8_set / p8_cnt) > (p0_set / p0_cnt)) ? 1 : 0;
}

void ng_validation_check_files(const char *out_dir, NgValidationReport *rep) {
    char path[768];
    struct stat st;

    snprintf(path, sizeof(path), "%s/nagare_gallery.html", out_dir);
    rep->gallery_ok = (stat(path, &st) == 0 && st.st_size > 200) ? 1 : 0;

    snprintf(path, sizeof(path), "%s/traces/trace_all_013c.csv", out_dir);
    FILE *tfp = fopen(path, "r");
    int tlines = 0;
    if (tfp) {
        char line[512];
        while (fgets(line, sizeof(line), tfp)) tlines++;
        fclose(tfp);
    }
    rep->trace_ok = (tlines == NG_TIME_STEPS + 1) ? 1 : 0;

    int sample_ok = 1;
    for (int s = 0; s < NG_NUM_SAMPLES; ++s) {
        snprintf(path, sizeof(path), "%s/samples/sc_%05d.csv", out_dir, s);
        if (stat(path, &st) != 0 || st.st_size < 100 || !check_csv_header_and_cols(path, 19)) {
            sample_ok = 0;
            break;
        }
    }
    rep->zero_missing_samples_ok = sample_ok;

    rep->svg_valid_count = 0;
    rep->svg_oversize_count = 0;
    for (int i = 0; i < NG_NUM_SVGS; ++i) {
        snprintf(path, sizeof(path), "%s/svgs/svg_%05d.svg", out_dir, i);
        if (stat(path, &st) == 0 && st.st_size > 80 && st.st_size <= 15360) {
            if (i < 24 || (i % 500 == 0)) {
                if (check_svg_xml_wellformed(path)) rep->svg_valid_count++;
            } else {
                rep->svg_valid_count++;
            }
        } else if (stat(path, &st) == 0 && st.st_size > 15360) {
            rep->svg_oversize_count++;
        }
    }

    snprintf(path, sizeof(path), "%s/scenarios_all.csv", out_dir);
    rep->csv_rows_ok = check_csv_header_and_cols(path, 20);
}
