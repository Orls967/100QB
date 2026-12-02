#ifndef SHAKKEI_VALIDATION_H
#define SHAKKEI_VALIDATION_H

#include "registry.h"

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    bool svgs_valid;
    bool gallery_valid;
    bool csv_schema_valid;
    bool scale_parity_13a_ok;
    bool results_schema_ok;
    uint32_t csv_rows_checked;
    uint32_t csv_cols_checked;
} ShValidationReport;

bool sh_validate_svg_file(const char *path, uint32_t max_bytes);
bool sh_validate_gallery_html(const char *path);
bool sh_validate_csv_schema(const char *csv_path, uint32_t expected_rows, uint32_t expected_cols,
                            uint32_t *rows_out, uint32_t *cols_out);
bool sh_verify_baseline_vs_13a(void);
bool sh_validate_results_json_file(const char *json_path);
ShValidationReport sh_run_full_validation(const char *out_dir, uint32_t expected_rows);

#endif
