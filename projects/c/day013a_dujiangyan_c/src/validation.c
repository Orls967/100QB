#include "validation.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

bool dj_validate_svg_file(const char *path,
                          uint32_t *size_out,
                          bool *bad_xml_out,
                          bool *abs_path_out) {
    FILE *fp = fopen(path, "rb");
    if (!fp) return false;
    char buf[16384];
    size_t n = fread(buf, 1, sizeof(buf) - 1, fp);
    fclose(fp);
    buf[n] = '\0';

    if (size_out) *size_out = (uint32_t)n;
    bool bad_xml = (strstr(buf, "<svg ") == NULL ||
                    strstr(buf, "</svg>") == NULL ||
                    strstr(buf, "viewBox=") == NULL);
    bool abs_p = (strstr(buf, "/Users/") != NULL || strstr(buf, "file://") != NULL);
    if (bad_xml_out) *bad_xml_out = bad_xml;
    if (abs_path_out) *abs_path_out = abs_p;
    return !bad_xml && !abs_p && (n <= 15360U);
}

bool dj_validate_gallery_html(const char *path) {
    FILE *fp = fopen(path, "rb");
    if (!fp) return false;
    char buf[32768];
    size_t n = fread(buf, 1, sizeof(buf) - 1, fp);
    fclose(fp);
    buf[n] = '\0';

    if (strstr(buf, "/Users/") != NULL || strstr(buf, "file://") != NULL) {
        return false;
    }
    return (strstr(buf, "svgs/svg_0000.svg") != NULL &&
            strstr(buf, "</html>") != NULL);
}

static bool has_bad_token(const char *line) {
    if (strstr(line, "NaN") != NULL || strstr(line, "nan") != NULL ||
        strstr(line, "Inf") != NULL || strstr(line, "inf") != NULL) {
        return true;
    }
    /* Check empty fields ",," or trailing "," */
    size_t len = strlen(line);
    for (size_t i = 0; i + 1 < len; ++i) {
        if (line[i] == ',' && line[i + 1] == ',') return true;
    }
    if (len > 0 && line[len - 1] == ',') return true;
    return false;
}

bool dj_validate_csv_schema(const char *csv_path,
                            uint32_t expected_cols,
                            uint32_t *rows_out,
                            uint32_t *col_mismatch_out,
                            uint32_t *bad_values_out) {
    FILE *fp = fopen(csv_path, "rb");
    if (!fp) return false;

    char line[2048];
    uint32_t rows = 0;
    uint32_t mismatch = 0;
    uint32_t bad_vals = 0;

    while (fgets(line, sizeof(line), fp) != NULL) {
        size_t len = strlen(line);
        while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r')) {
            line[--len] = '\0';
        }
        if (len == 0) continue;

        uint32_t cols = 1U;
        for (size_t i = 0; i < len; ++i) {
            if (line[i] == ',') cols++;
        }
        if (cols != expected_cols) mismatch++;
        if (rows > 0 && has_bad_token(line)) bad_vals++;
        rows++;
    }
    fclose(fp);

    if (rows_out) *rows_out = (rows > 0U) ? (rows - 1U) : 0U;
    if (col_mismatch_out) *col_mismatch_out = mismatch;
    if (bad_values_out) *bad_values_out = bad_vals;
    return (rows > 1U && mismatch == 0U && bad_vals == 0U);
}

bool dj_verify_upscale_vs_12a(uint32_t n_scenarios,
                              uint32_t n_svgs,
                              uint32_t manifest_entries,
                              uint32_t logical_c_lines) {
    /* 12a actuals from outputs/day012a/results.json */
    const uint32_t ent_12a = 1088U;
    const uint32_t role_12a = 352U;
    const uint32_t eco_12a = 32U;
    const uint32_t sc_12a = 101250U;
    const uint32_t pairs_12a = 1182656U;
    const uint32_t steps_12a = 660U;
    const uint32_t stages_12a = 175U;
    const uint32_t svg_12a = 6960U;
    const uint32_t man_12a = 109969U;
    const uint32_t lines_12a = 3474U;

    bool ok = true;
    if (DJ_NUM_ENTITIES * 4U < ent_12a * 5U) ok = false;
    if (DJ_NUM_ROLES * 4U < role_12a * 5U) ok = false;
    if (DJ_NUM_ECOSYSTEMS * 4U < eco_12a * 5U) ok = false;
    if (n_scenarios * 4ULL < (uint64_t)sc_12a * 5ULL) ok = false;
    if ((uint64_t)DJ_NUM_PAIRS * 4ULL < (uint64_t)pairs_12a * 5ULL) ok = false;
    if (DJ_NUM_STEPS * 4U < steps_12a * 5U) ok = false;
    if (DJ_NUM_STAGES * 4U < stages_12a * 5U) ok = false;
    if (n_svgs * 4U < svg_12a * 5U) ok = false;
    if ((uint64_t)manifest_entries * 4ULL < (uint64_t)man_12a * 5ULL) ok = false;
    if (logical_c_lines * 4U < lines_12a * 5U) ok = false;
    return ok;
}

DjValidationReport dj_run_full_validation(const char *out_dir,
                                          uint32_t svg_count,
                                          const DjDeepAnalytics *deep,
                                          uint32_t n_scenarios,
                                          uint32_t manifest_entries,
                                          uint32_t logical_c_lines) {
    DjValidationReport rep;
    memset(&rep, 0, sizeof(rep));

    char path[512];
    for (uint32_t i = 0; i < svg_count; ++i) {
        snprintf(path, sizeof(path), "%s/svgs/svg_%04u.svg", out_dir, (unsigned)i);
        uint32_t sz = 0;
        bool bad_xml = false, abs_p = false;
        bool ok = dj_validate_svg_file(path, &sz, &bad_xml, &abs_p);
        rep.svgs_checked++;
        if (ok) rep.svgs_valid++;
        if (sz > 15360U) rep.svgs_oversized++;
        if (bad_xml) rep.svgs_bad_xml++;
        if (abs_p) rep.svgs_abs_path++;
    }

    snprintf(path, sizeof(path), "%s/dujiangyan_gallery.html", out_dir);
    rep.html_gallery_ok = dj_validate_gallery_html(path);

    snprintf(path, sizeof(path), "%s/scenarios_all.csv", out_dir);
    rep.csv_schema_ok = dj_validate_csv_schema(path, 25U, &rep.csv_rows_checked,
                                               &rep.csv_col_mismatch, &rep.csv_bad_values);

    rep.upscale_ge_125_ok = dj_verify_upscale_vs_12a(n_scenarios, svg_count,
                                                     manifest_entries, logical_c_lines);

    rep.quality_monotone_ok = (deep->qualities[0].mean_utilization >
                               deep->qualities[DJ_NUM_QUALITIES - 1U].mean_utilization);
    rep.capacity_monotone_ok = (deep->capacities[DJ_NUM_CAPACITIES - 1U].mean_utilization >
                                deep->capacities[0].mean_utilization);
    return rep;
}
