#ifndef XIETONG_OUTPUT_H
#define XIETONG_OUTPUT_H

#include "pairs.h"
#include "registry.h"
#include "scenarios.h"

#include <stdbool.h>
#include <stdint.h>

bool xt_write_scenarios_and_samples(const char *out_dir, const XtScenarioResult *results, uint32_t n_jobs);
bool xt_write_svgs_4370(const char *out_dir, const XtScenarioResult *results, uint32_t n_jobs,
                        const XtPolicyCrnRow *crn_rows, uint32_t *max_svg_bytes_out, uint64_t *svg_hash_out);
bool xt_write_gallery_html(const char *out_dir);
bool xt_write_reference_and_sentinel_trace(const char *out_dir, const XtRegistry *reg,
                                           const XtPairTable *pt, uint32_t *trace_rows_out);
bool xt_write_ecosystems_csv(const char *out_dir, const XtRegistry *reg, const XtPairTable *pt,
                             double eco_used_ratios_out[XT_NUM_ECOSYSTEMS]);

#endif
