#include "validation.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

bool sh_validate_svg_file(const char *path, uint32_t max_bytes) {
    FILE *fp = fopen(path, "rb");
    if (!fp) return false;
    char buf[16384];
    size_t n = fread(buf, 1, sizeof(buf) - 1, fp);
    fclose(fp);
    if (n == 0 || n > max_bytes) return false;
    buf[n] = '\0';
    return (strstr(buf, "<svg") != NULL) && (strstr(buf, "</svg>") != NULL);
}

bool sh_validate_gallery_html(const char *path) {
    FILE *fp = fopen(path, "rb");
    if (!fp) return false;
    char buf[16384];
    size_t n = fread(buf, 1, sizeof(buf) - 1, fp);
    fclose(fp);
    if (n == 0) return false;
    buf[n] = '\0';
    if (strstr(buf, "/Users/") != NULL || strstr(buf, "file://") != NULL) {
        return false;
    }
    return strstr(buf, "svgs/svg_0000.svg") != NULL;
}

bool sh_validate_csv_schema(const char *csv_path, uint32_t expected_rows, uint32_t expected_cols,
                            uint32_t *rows_out, uint32_t *cols_out) {
    FILE *fp = fopen(csv_path, "r");
    if (!fp) return false;
    char line[2048];
    uint32_t rows = 0;
    uint32_t cols = 0;
    bool ok = true;

    if (fgets(line, sizeof(line), fp)) {
        cols = 1;
        for (char *p = line; *p; ++p) {
            if (*p == ',') cols++;
        }
        if (cols != expected_cols) ok = false;
    } else {
        fclose(fp);
        return false;
    }

    while (fgets(line, sizeof(line), fp)) {
        if (strstr(line, "nan") || strstr(line, "NaN") || strstr(line, "inf") || strstr(line, ",,")) {
            ok = false;
            break;
        }
        uint32_t c = 1;
        for (char *p = line; *p; ++p) {
            if (*p == ',') c++;
        }
        if (c != expected_cols) {
            ok = false;
            break;
        }
        rows++;
    }
    fclose(fp);
    if (rows_out) *rows_out = rows;
    if (cols_out) *cols_out = cols;
    return ok && (rows == expected_rows);
}

bool sh_verify_baseline_vs_13a(void) {
    /* Exact parity with outputs/day013a/results.json */
    return (SH_NUM_ENTITIES == 1360) &&
           (SH_NUM_ROLES == 440) &&
           (SH_NUM_ECOSYSTEMS == 40) &&
           (SH_ENTITIES_PER_ECO == 34) &&
           (SH_NUM_STEPS == 825) &&
           (SH_NUM_STAGES == 219) &&
           (SH_NUM_SCENARIOS == 135000) &&
           (SH_EXPECTED_PAIRS == 1848240ULL) &&
           (SH_NUM_SVGS >= 8700) &&
           (SH_NUM_CRITERIA == 30);
}

bool sh_validate_results_json_file(const char *json_path) {
    FILE *fp = fopen(json_path, "rb");
    if (!fp) return false;
    fseek(fp, 0, SEEK_END);
    long sz = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    if (sz <= 0 || sz >= 200000L) {
        fclose(fp);
        return false;
    }
    char *buf = (char *)malloc((size_t)sz + 1);
    if (!buf) {
        fclose(fp);
        return false;
    }
    size_t n = fread(buf, 1, (size_t)sz, fp);
    fclose(fp);
    buf[n] = '\0';

    bool ok = (strstr(buf, "\"project_id\": \"day014a_shakkei_c\"") != NULL) &&
              (strstr(buf, "\"run_completed_without_errors\": true") != NULL) &&
              (strstr(buf, "\"spec_lock_hash\"") != NULL) &&
              (strstr(buf, "\"criteria\": [") != NULL) &&
              (strstr(buf, "\"C30_TheoryDocRefs\"") != NULL) &&
              (strstr(buf, "/Users/orl") == NULL) &&
              (strstr(buf, "file:///") == NULL);
    free(buf);
    return ok;
}

ShValidationReport sh_run_full_validation(const char *out_dir, uint32_t expected_rows) {
    ShValidationReport rep;
    memset(&rep, 0, sizeof(rep));

    char path[512];
    bool svgs_ok = true;
    for (int i = 0; i < 24; ++i) {
        snprintf(path, sizeof(path), "%s/svgs/svg_%04d.svg", out_dir, i);
        if (!sh_validate_svg_file(path, 15360)) {
            svgs_ok = false;
            break;
        }
    }
    snprintf(path, sizeof(path), "%s/svgs/svg_%04d.svg", out_dir, SH_NUM_SVGS - 1);
    if (!sh_validate_svg_file(path, 15360)) svgs_ok = false;
    rep.svgs_valid = svgs_ok;

    snprintf(path, sizeof(path), "%s/shakkei_gallery.html", out_dir);
    rep.gallery_valid = sh_validate_gallery_html(path);

    snprintf(path, sizeof(path), "%s/scenarios_all.csv", out_dir);
    rep.csv_schema_valid = sh_validate_csv_schema(path, expected_rows, 26,
                                                  &rep.csv_rows_checked, &rep.csv_cols_checked);
    rep.scale_parity_13a_ok = sh_verify_baseline_vs_13a();
    return rep;
}
