#ifndef GONGSHENG_OUTPUT_H
#define GONGSHENG_OUTPUT_H

#include "pairs.h"
#include "registry.h"
#include "scenarios.h"

#include <stdbool.h>
#include <stdint.h>

bool gs_write_scenarios_and_samples(const char *out_dir, const GsScenarioResult *results, uint32_t n_jobs);
bool gs_write_svgs_4370(const char *out_dir, const GsScenarioResult *results, uint32_t n_jobs,
                        const GsPolicyCrnRow *crn_rows, uint32_t *max_svg_bytes_out, uint64_t *svg_hash_out);
bool gs_write_gallery_html(const char *out_dir);
bool gs_write_reference_and_sentinel_trace(const char *out_dir, const GsRegistry *reg,
                                           const GsPairTable *pt, uint32_t *trace_rows_out);
bool gs_write_ecosystems_csv(const char *out_dir, const GsRegistry *reg, const GsPairTable *pt,
                             double eco_occ_ratios_out[GS_NUM_ECOSYSTEMS]);

#endif
