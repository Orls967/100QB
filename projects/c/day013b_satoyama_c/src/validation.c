#include "validation.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

bool sy_validate_svg_file(const char *path,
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

bool sy_validate_gallery_html(const char *path) {
    FILE *fp = fopen(path, "rb");
    if (!fp) return false;
    char buf[32768];
    size_t n = fread(buf, 1, sizeof(buf) - 1, fp);
    fclose(fp);
    buf[n] = '\0';

    if (strstr(buf, "/Users/") != NULL || strstr(buf, "file://") != NULL) {
        return false;
    }
    return (strstr(buf, "svgs/svg_00000.svg") != NULL &&
            strstr(buf, "</html>") != NULL);
}

static bool has_bad_token(const char *line) {
    if (strstr(line, "NaN") != NULL || strstr(line, "nan") != NULL ||
        strstr(line, "Inf") != NULL || strstr(line, "inf") != NULL) {
        return true;
    }
    size_t len = strlen(line);
    for (size_t i = 0; i + 1 < len; ++i) {
        if (line[i] == ',' && line[i + 1] == ',') return true;
    }
    if (len > 0 && line[len - 1] == ',') return true;
    return false;
}

bool sy_validate_csv_schema(const char *csv_path,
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

bool sy_verify_upscale_vs_13a(uint32_t n_scenarios,
                              uint32_t n_svgs,
                              uint32_t manifest_entries,
                              uint32_t logical_c_lines) {
    /* 13a actuals from outputs/day013a/results.json */
    const uint32_t ent_13a = 1360U;
    const uint32_t role_13a = 440U;
    const uint32_t eco_13a = 40U;
    const uint32_t sc_13a = 135000U;
    const uint32_t pairs_13a = 1848240U;
    const uint32_t steps_13a = 825U;
    const uint32_t stages_13a = 219U;
    const uint32_t svg_13a = 8700U;
    const uint32_t man_13a = 144022U;
    const uint32_t lines_13a = 4351U;

    bool ok = true;
    if (SY_NUM_ENTITIES * 4U < ent_13a * 5U) ok = false;
    if (SY_NUM_ROLES * 4U < role_13a * 5U) ok = false;
    if (SY_NUM_ECOSYSTEMS * 4U < eco_13a * 5U) ok = false;
    if (n_scenarios * 4ULL < (uint64_t)sc_13a * 5ULL) ok = false;
    if ((uint64_t)SY_NUM_PAIRS * 4ULL < (uint64_t)pairs_13a * 5ULL) ok = false;
    if (SY_NUM_STEPS * 4U < steps_13a * 5U) ok = false;
    if (SY_NUM_STAGES * 4U < stages_13a * 5U) ok = false;
    if (n_svgs * 4U < svg_13a * 5U) ok = false;
    if ((uint64_t)manifest_entries * 4ULL < (uint64_t)man_13a * 5ULL) ok = false;
    if (logical_c_lines * 4U < lines_13a * 5U) ok = false;
    return ok;
}

SyValidationReport sy_run_full_validation(const char *out_dir,
                                          uint32_t svg_count,
                                          const SyDeepAnalytics *deep,
                                          uint32_t n_scenarios,
                                          uint32_t manifest_entries,
                                          uint32_t logical_c_lines) {
    SyValidationReport rep;
    memset(&rep, 0, sizeof(rep));

    char path[512];
    for (uint32_t i = 0; i < svg_count; ++i) {
        snprintf(path, sizeof(path), "%s/svgs/svg_%05u.svg", out_dir, (unsigned)i);
        uint32_t sz = 0;
        bool bad_xml = false, abs_p = false;
        bool ok = sy_validate_svg_file(path, &sz, &bad_xml, &abs_p);
        rep.svgs_checked++;
        if (ok) rep.svgs_valid++;
        if (sz > 15360U) rep.svgs_oversized++;
        if (bad_xml) rep.svgs_bad_xml++;
        if (abs_p) rep.svgs_abs_path++;
    }

    snprintf(path, sizeof(path), "%s/satoyama_gallery.html", out_dir);
    rep.html_gallery_ok = sy_validate_gallery_html(path);

    snprintf(path, sizeof(path), "%s/scenarios_all.csv", out_dir);
    rep.csv_schema_ok = sy_validate_csv_schema(path, 22U, &rep.csv_rows_checked,
                                               &rep.csv_col_mismatch, &rep.csv_bad_values);

    rep.upscale_ge_125_ok = sy_verify_upscale_vs_13a(n_scenarios, svg_count,
                                                     manifest_entries, logical_c_lines);

    rep.quality_monotone_ok = (deep->qualities[0].mean_resilience >
                               deep->qualities[SY_NUM_QUALITIES - 1U].mean_resilience);
    rep.capacity_monotone_ok = (deep->capacities[SY_NUM_CAPACITIES - 1U].mean_served >
                                deep->capacities[0].mean_served);
    return rep;
}
