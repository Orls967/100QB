#ifndef SY_VALIDATION_H
#define SY_VALIDATION_H

#include "analytics.h"
#include "registry.h"

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint32_t svgs_checked;
    uint32_t svgs_valid;
    uint32_t svgs_oversized;
    uint32_t svgs_bad_xml;
    uint32_t svgs_abs_path;
    bool html_gallery_ok;
    bool csv_schema_ok;
    uint32_t csv_rows_checked;
    uint32_t csv_col_mismatch;
    uint32_t csv_bad_values;
    bool upscale_ge_125_ok;
    bool quality_monotone_ok;
    bool capacity_monotone_ok;
} SyValidationReport;

bool sy_validate_svg_file(const char *path,
                          uint32_t *size_out,
                          bool *bad_xml_out,
                          bool *abs_path_out);

bool sy_validate_gallery_html(const char *path);

bool sy_validate_csv_schema(const char *csv_path,
                            uint32_t expected_cols,
                            uint32_t *rows_out,
                            uint32_t *col_mismatch_out,
                            uint32_t *bad_values_out);

bool sy_verify_upscale_vs_13a(uint32_t n_scenarios,
                              uint32_t n_svgs,
                              uint32_t manifest_entries,
                              uint32_t logical_c_lines);

SyValidationReport sy_run_full_validation(const char *out_dir,
                                          uint32_t svg_count,
                                          const SyDeepAnalytics *deep,
                                          uint32_t n_scenarios,
                                          uint32_t manifest_entries,
                                          uint32_t logical_c_lines);

#endif /* SY_VALIDATION_H */
