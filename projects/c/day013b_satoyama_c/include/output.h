#ifndef SY_OUTPUT_H
#define SY_OUTPUT_H

#include "audit.h"
#include "contracts.h"
#include "diagnostics.h"
#include "tourism_report.h"

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint64_t det_csv_fnv1a;
    uint64_t det_svg_fnv1a;
    uint32_t svg_count;
    uint32_t max_svg_bytes;
    uint32_t invalid_xml_svgs;
    uint32_t trace_rows;
    bool eco_ledger_sum_ok;
    bool ok;
} SyOutputSummary;

bool sy_write_scenarios_and_samples(const char *out_dir,
                                    const SyScenarioRow *rows,
                                    uint32_t n_rows,
                                    bool write_samples,
                                    uint64_t *det_csv_fnv1a_out);

bool sy_write_svgs_14800(const char *out_dir,
                         const SyRegistry *reg,
                         const SyAnalyticsSummary *ana,
                         const SyCrnSummary *crn,
                         uint32_t *svg_count_out,
                         uint32_t *max_bytes_out,
                         uint32_t *invalid_xml_out,
                         uint64_t *det_svg_fnv1a_out);

bool sy_write_gallery_html(const char *out_dir, uint32_t svg_count);

bool sy_write_reference_and_sentinel_trace(const char *out_dir,
                                           const SyRegistry *reg,
                                           const SyPairTable *pt,
                                           const SyAnalyticsSummary *ana,
                                           const SyCrnSummary *crn,
                                           uint32_t *trace_rows_out);

bool sy_write_combined_ecosystems_csv(const char *out_dir,
                                      const SyRegistry *reg,
                                      const SyAnalyticsSummary *ana,
                                      const SyEcoAgg *eco_agg,
                                      const SyScenarioRow *rows,
                                      uint32_t n_rows,
                                      bool *sum_matches_out);

bool sy_write_combined_audits_json(const char *out_dir,
                                   const SyRegistry *reg,
                                   const SyAnalyticsSummary *ana,
                                   const SyDeepAnalytics *deep,
                                   const SyTourismReport *trep,
                                   const SyContractReport *crep,
                                   const SyDiagnosticsSummary *diag);

#endif /* SY_OUTPUT_H */
