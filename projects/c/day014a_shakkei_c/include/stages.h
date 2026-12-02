#ifndef SHAKKEI_STAGES_H
#define SHAKKEI_STAGES_H

#include "analytics.h"
#include "audit.h"
#include "diagnostics.h"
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
    bool o0_parity_ok;
    ShAuditSummary audit;
    ShDiagnosticsReport diag;
    ShValidationReport val;
    ShPolicyCrnRow crn_rows[SH_NUM_POLICIES];
    int crn_sig_cnt;
    ShQualitySensReport qsens;
    ShHypothesisResult c25a, c25b, c25c_lic, c25c_disp, c25d_neg, c26_grad;
    double eco_lic_ratios[SH_NUM_ECOSYSTEMS];
    bool reg_ok;
    uint16_t unused_roles, min_role_use, min_eco_cnt, dup_jobdesks, bad_entities;
    bool hole_ok;
    uint64_t hole_missing;
    bool pair_sens_ok;
    bool fixtures_ok;
    bool neg_ctrls_ok;
    bool analytics_ok;
    bool worker_parity_ok;
    uint64_t worker_parity_hash;
} ShRunState;

uint32_t sh_run_all_219_stages(const char *out_dir, uint32_t n_jobs, uint32_t trace_rows);
bool sh_write_results_json(const char *out_dir, const ShRunState *st);
bool sh_finalize_results_json(const char *out_dir);

#endif
