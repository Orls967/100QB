#ifndef DJ_OUTPUT_H
#define DJ_OUTPUT_H

#include "audit.h"
#include "scenarios.h"

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint64_t det_csv_fnv1a;
    uint64_t det_svg_fnv1a;
    uint32_t svg_count;
    uint32_t max_svg_bytes;
    uint32_t invalid_xml_svgs;
    uint32_t broken_gallery_links;
    uint32_t trace_rows;
    bool ok;
} DjOutputSummary;

bool dj_write_scenarios_and_samples(const char *out_dir,
                                    const DjScenarioRow *rows,
                                    uint32_t n_rows,
                                    bool write_samples,
                                    uint64_t *det_csv_fnv1a_out);

bool dj_write_svgs_8700(const char *out_dir,
                        const DjRegistry *reg,
                        const DjAnalyticsSummary *ana,
                        const DjCrnSummary *crn,
                        uint32_t *svg_count_out,
                        uint32_t *max_bytes_out,
                        uint32_t *invalid_xml_out,
                        uint64_t *det_svg_fnv1a_out);

bool dj_write_gallery_html(const char *out_dir, uint32_t svg_count);

bool dj_write_reference_and_sentinel_trace(const char *out_dir,
                                           const DjRegistry *reg,
                                           const DjPairTable *pt,
                                           const DjAnalyticsSummary *ana,
                                           const DjCrnSummary *crn,
                                           uint32_t *trace_rows_out);

bool dj_write_ecosystem_reports(const char *out_dir,
                                const DjRegistry *reg,
                                const DjAnalyticsSummary *ana);

#endif /* DJ_OUTPUT_H */
