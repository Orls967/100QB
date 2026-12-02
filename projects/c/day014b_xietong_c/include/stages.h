#ifndef XIETONG_STAGES_H
#define XIETONG_STAGES_H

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
    XtAuditSummary audit;
    XtValidationReport val;
    XtPolicyCrnRow crn_rows[XT_NUM_POLICIES];
    int crn_sig_cnt;
    XtHypothesisResult c13a, c13b_int, c13b_use, c13c_eff, c13c_disp, c13d_neg;
    double eco_used_ratios[XT_NUM_ECOSYSTEMS];
    bool reg_ok;
    uint16_t unused_roles, min_role_use, min_eco_cnt, dup_jobdesks, bad_entities;
    bool hole_ok;
    uint64_t hole_missing;
    bool pair_sens_ok;
    bool fixtures_ok;
    bool neg_ctrls_ok;
    bool worker_parity_ok;
    uint64_t worker_parity_hash;
} XtRunState;

uint32_t xt_run_all_110_stages(const char *out_dir, uint32_t n_jobs, uint32_t trace_rows);
bool xt_write_results_json(const char *out_dir, const XtRunState *st);
bool xt_finalize_results_json(const char *out_dir);

#endif
