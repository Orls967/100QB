#ifndef TR_VALIDATION_H
#define TR_VALIDATION_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint32_t csv_rows;
    uint32_t csv_columns;
    uint32_t svg_valid_xml;
    uint32_t svg_oversized;
    uint32_t trace_rows_valid;
    uint32_t trace_unbalanced;
    bool valid_schema;
} TrValidation;

bool tr_validate_reference_trace(const char *out_dir, uint32_t expected_steps,
                                 uint32_t *valid_rows, uint32_t *unbalanced);
TrValidation tr_validate_outputs(const char *out_dir, uint32_t expected_rows,
                                 uint32_t expected_svgs);

#endif
