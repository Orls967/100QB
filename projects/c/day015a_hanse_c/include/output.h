#ifndef HS_OUTPUT_H
#define HS_OUTPUT_H

#include "audit.h"
#include "stats.h"
#include "validation.h"
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    int workers;
    bool small_mode;
    double elapsed_sec;
    double peak_rss_mb;
    bool reg_ok;
    uint16_t unused_roles;
    uint16_t min_role_use;
    uint16_t min_eco_cnt;
    uint16_t dup_jobdesks;
    uint16_t bad_entities;
    uint16_t distinct_eco;
    bool fixtures_ok;
    bool neg_ctrls_ok;
    bool hole_ok;
    uint64_t hole_missing;
    bool pair_sens_ok;
    uint64_t csv_hash;
    uint64_t run2_hash;
    uint64_t svg_hash;
    bool worker_parity_ok;
    uint64_t worker_parity_hash;
    uint32_t max_svg_bytes;
    uint32_t trace_rows;
    uint64_t manifest_entries;
    HsAuditSummary audit;
    HsCrnRow crn_rows[HS_NUM_POLICIES];
    uint32_t crn_sig_cnt;
    HsHypothesisResult c13a;
    HsHypothesisResult c13b;
    HsHypothesisResult c13c;
    HsHypothesisResult c13d_placebo;
    double eco_used_ratios[HS_NUM_ECOSYSTEMS];
    HsValidationSummary val;
} HsRunState;

void hs_write_scenarios_and_samples(const char *out_dir, const HsScenarioResult *res, uint32_t count);
void hs_write_svgs_4370(const char *out_dir, const HsScenarioResult *res, uint32_t count,
                        const HsCrnRow crn_rows[HS_NUM_POLICIES],
                        uint32_t *max_bytes_out, uint64_t *svg_hash_out);
void hs_write_gallery_html(const char *out_dir);
void hs_write_reference_and_sentinel_trace(const char *out_dir, const HsRegistry *reg,
                                           const HsPairTable *pt, uint32_t *trace_rows_out);
void hs_write_ecosystems_csv(const char *out_dir, const HsRegistry *reg,
                             const double eco_used_ratios[HS_NUM_ECOSYSTEMS]);
void hs_write_audits_json(const char *out_dir, const HsAuditSummary *audit);
void hs_write_results_json(const char *out_dir, const HsRegistry *reg, const HsRunState *st,
                           bool archive_verified);
int hs_finalize_results(const char *out_dir);

#endif
