#ifndef SHAKKEI_OUTPUT_H
#define SHAKKEI_OUTPUT_H

#include "analytics.h"
#include "pairs.h"
#include "registry.h"
#include "scenarios.h"

#include <stdbool.h>
#include <stdint.h>

bool sh_write_scenarios_and_samples(const char *out_dir, const ShScenarioResult *results, uint32_t n_jobs);
bool sh_write_svgs_8700(const char *out_dir, const ShScenarioResult *results, uint32_t n_jobs,
                        const ShPolicyCrnRow *crn_rows, const ShDeepAnalytics *da,
                        uint32_t *max_svg_bytes_out, uint64_t *svg_hash_out);
bool sh_write_gallery_html(const char *out_dir);
bool sh_write_reference_and_sentinel_trace(const char *out_dir, const ShRegistry *reg,
                                           const ShPairTable *pt, uint32_t *trace_rows_out);
bool sh_write_ecosystems_csv(const char *out_dir, const ShRegistry *reg, const ShPairTable *pt,
                             double eco_lic_ratios_out[SH_NUM_ECOSYSTEMS]);

#endif
