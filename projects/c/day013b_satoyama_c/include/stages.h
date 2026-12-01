#ifndef SY_STAGES_H
#define SY_STAGES_H

#include "analytics.h"
#include "audit.h"
#include "output.h"
#include "scenarios.h"
#include "validation.h"

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    int workers;
    bool small_mode;
    double elapsed_sec;
    double peak_rss_mb;
    uint64_t worker_parity_fnv1a;
    bool worker_parity_ok;
    uint64_t run1_hash;
    uint64_t run2_hash;
    uint64_t total_loop_allocs;
    bool hole_neg_ctrl_ok;
    uint32_t hole_missing;
    bool model_fixtures_ok;
    bool eco_fixtures_ok;
    uint32_t logical_c_lines;
    uint32_t total_c_lines;
    const char *os_name;
    const char *arch_name;
} SyRunContext;

bool sy_run_all_274_stages(const char *out_dir,
                           const SyRegistry *reg,
                           const SyPairTable *pt,
                           const SyScenarioRow *rows,
                           uint32_t n_rows,
                           const SyAuditSummary *aud,
                           const SyAnalyticsSummary *ana,
                           const SyDeepAnalytics *deep,
                           const SyValidationReport *val,
                           const SyCrnSummary *crn,
                           const SyQualitySensitivity *qsens,
                           const SyOutputSummary *out_sum,
                           const SyRunContext *ctx);

bool sy_finalize_results_json(const char *out_dir,
                              const char *run2_hash_hex,
                              bool o0_parity_ok,
                              bool doc_refs_ok,
                              bool partial_repro_ok,
                              uint32_t new_tracked_files);

#endif /* SY_STAGES_H */
