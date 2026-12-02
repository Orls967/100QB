#ifndef GONGSHENG_STAGES_H
#define GONGSHENG_STAGES_H

#include "audit.h"
#include "registry.h"
#include "scenarios.h"
#include "validation.h"

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    int workers;
    bool small_mode;
    double elapsed_sec;
    double peak_rss_mb;
    uint64_t csv_hash;
    uint64_t svg_hash;
    uint32_t max_svg_bytes;
    uint32_t trace_rows;
    uint32_t manifest_entries;
    uint16_t distinct_eco;
    bool archive_verified;
    GsAuditSummary audit;
    GsValidationReport val;
    GsPolicyCrnRow crn_rows[GS_NUM_POLICIES];
    int crn_sig_cnt;
    GsHypothesisResult c13a, c13b, c13c, c13d_placebo;
    double eco_occ_ratios[GS_NUM_ECOSYSTEMS];
    bool reg_ok;
    uint16_t unused_roles, min_role_use, min_eco_cnt, dup_jobdesks, bad_entities;
    bool hole_ok;
    uint64_t hole_missing;
    bool pair_sens_ok;
    bool fixtures_ok;
    bool neg_ctrls_ok;
    bool worker_parity_ok;
    uint64_t worker_parity_hash;
} GsRunState;

uint32_t gs_run_all_110_stages(const char *out_dir, uint32_t n_jobs, uint32_t trace_rows);
bool gs_write_results_json(const char *out_dir, const GsRunState *st);
bool gs_finalize_results_json(const char *out_dir);

#endif
