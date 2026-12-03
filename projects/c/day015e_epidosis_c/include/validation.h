#ifndef EP_VALIDATION_H
#define EP_VALIDATION_H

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
} EpValidation;

bool ep_validate_reference_trace(const char *out_dir, uint32_t expected_steps,
                                 uint32_t *valid_rows, uint32_t *unbalanced);
EpValidation ep_validate_outputs(const char *out_dir, uint32_t expected_rows,
                                 uint32_t expected_svgs);

#endif
