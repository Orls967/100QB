#include "validation.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

bool gs_validate_svg_file(const char *path, uint32_t max_bytes) {
    FILE *fp = fopen(path, "rb");
    if (!fp) return false;
    char buf[16384];
    size_t n = fread(buf, 1, sizeof(buf) - 1, fp);
    fclose(fp);
    if (n == 0 || n > max_bytes) return false;
    buf[n] = '\0';
    return (strstr(buf, "<svg") != NULL) && (strstr(buf, "</svg>") != NULL);
}

bool gs_validate_gallery_html(const char *path) {
    FILE *fp = fopen(path, "rb");
    if (!fp) return false;
    char buf[16384];
    size_t n = fread(buf, 1, sizeof(buf) - 1, fp);
    fclose(fp);
    if (n == 0) return false;
    buf[n] = '\0';
    if (strstr(buf, "/Users/") != NULL || strstr(buf, "file:///") != NULL) return false;
    return strstr(buf, "svgs/svg_0000.svg") != NULL;
}

bool gs_validate_csv_schema(const char *csv_path, uint32_t expected_rows, uint32_t expected_cols,
                            uint32_t *rows_out, uint32_t *cols_out) {
    FILE *fp = fopen(csv_path, "r");
    if (!fp) return false;
    char line[2048];
    uint32_t rows = 0, cols = 0;
    bool ok = true;

    if (fgets(line, sizeof(line), fp)) {
        cols = 1;
        for (char *p = line; *p; ++p) if (*p == ',') cols++;
        if (cols != expected_cols) ok = false;
    } else {
        fclose(fp);
        return false;
    }

    while (fgets(line, sizeof(line), fp)) {
        if (strstr(line, "nan") || strstr(line, "NaN") || strstr(line, "inf") || strstr(line, ",,")) {
            ok = false; break;
        }
        uint32_t c = 1;
        for (char *p = line; *p; ++p) if (*p == ',') c++;
        if (c != expected_cols) { ok = false; break; }
        rows++;
    }
    fclose(fp);
    if (rows_out) *rows_out = rows;
    if (cols_out) *cols_out = cols;
    return ok && (rows == expected_rows);
}

bool gs_verify_baseline_vs_11e(void) {
    return (GS_NUM_ENTITIES == 680) && (GS_NUM_ROLES == 220) &&
           (GS_NUM_ECOSYSTEMS == 20) && (GS_ENTITIES_PER_ECO == 34) &&
           (GS_NUM_STEPS == 420) && (GS_NUM_STAGES == 110) &&
           (GS_NUM_SCENARIOS == 64800) && (GS_EXPECTED_PAIRS == 461720ULL) &&
           (GS_NUM_SVGS >= 4370) && (GS_NUM_CRITERIA == 15);
}

bool gs_validate_results_json_file(const char *json_path) {
    FILE *fp = fopen(json_path, "rb");
    if (!fp) return false;
    fseek(fp, 0, SEEK_END);
    long sz = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    if (sz <= 0 || sz >= 200000L) { fclose(fp); return false; }
    char *buf = (char *)malloc((size_t)sz + 1);
    if (!buf) { fclose(fp); return false; }
    size_t n = fread(buf, 1, (size_t)sz, fp);
    fclose(fp);
    buf[n] = '\0';
    bool ok = (strstr(buf, "\"project_id\": \"day014c_gongsheng_c\"") != NULL) &&
              (strstr(buf, "\"run_completed_without_errors\": true") != NULL) &&
              (strstr(buf, "\"spec_lock_hash\"") != NULL) &&
              (strstr(buf, "\"C15_ScopePortabilityDocs\"") != NULL) &&
              (strstr(buf, "/Users/orl") == NULL) &&
              (strstr(buf, "file:///") == NULL);
    free(buf);
    return ok;
}

GsValidationReport gs_run_full_validation(const char *out_dir, uint32_t expected_rows) {
    GsValidationReport rep;
    memset(&rep, 0, sizeof(rep));
    char path[512];
    bool svgs_ok = true;
    for (int i = 0; i < 24; ++i) {
        snprintf(path, sizeof(path), "%s/svgs/svg_%04d.svg", out_dir, i);
        if (!gs_validate_svg_file(path, 15360)) { svgs_ok = false; break; }
    }
    snprintf(path, sizeof(path), "%s/svgs/svg_%04d.svg", out_dir, GS_NUM_SVGS - 1);
    if (!gs_validate_svg_file(path, 15360)) svgs_ok = false;
    rep.svgs_valid = svgs_ok;

    snprintf(path, sizeof(path), "%s/gongsheng_gallery.html", out_dir);
    rep.gallery_valid = gs_validate_gallery_html(path);

    snprintf(path, sizeof(path), "%s/scenarios_all.csv", out_dir);
    rep.csv_schema_valid = gs_validate_csv_schema(path, expected_rows, 23,
                                                  &rep.csv_rows_checked, &rep.csv_cols_checked);
    rep.scale_parity_11e_ok = gs_verify_baseline_vs_11e();
    return rep;
}
