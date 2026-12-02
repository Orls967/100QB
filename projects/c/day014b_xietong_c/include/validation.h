#ifndef XIETONG_VALIDATION_H
#define XIETONG_VALIDATION_H

#include "registry.h"

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    bool svgs_valid;
    bool gallery_valid;
    bool csv_schema_valid;
    bool scale_parity_11e_ok;
    uint32_t csv_rows_checked;
    uint32_t csv_cols_checked;
} XtValidationReport;

bool xt_validate_svg_file(const char *path, uint32_t max_bytes);
bool xt_validate_gallery_html(const char *path);
bool xt_validate_csv_schema(const char *csv_path, uint32_t expected_rows, uint32_t expected_cols,
                            uint32_t *rows_out, uint32_t *cols_out);
bool xt_verify_baseline_vs_11e(void);
bool xt_validate_results_json_file(const char *json_path);
XtValidationReport xt_run_full_validation(const char *out_dir, uint32_t expected_rows);

#endif
