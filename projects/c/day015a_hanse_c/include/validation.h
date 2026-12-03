#ifndef HS_VALIDATION_H
#define HS_VALIDATION_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    bool valid_schema;
    uint32_t csv_rows;
    uint32_t csv_columns;
    uint32_t svg_valid_xml;
    uint32_t svg_oversized;
} HsValidationSummary;

HsValidationSummary hs_run_full_validation(const char *out_dir, uint32_t expected_rows);

#endif
