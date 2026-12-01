#ifndef DJ_STAGES_H
#define DJ_STAGES_H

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
} DjRunContext;

bool dj_run_all_219_stages(const char *out_dir,
                           const DjRegistry *reg,
                           const DjPairTable *pt,
                           const DjScenarioRow *rows,
                           uint32_t n_rows,
                           const DjAuditSummary *aud,
                           const DjAnalyticsSummary *ana,
                           const DjDeepAnalytics *deep,
                           const DjValidationReport *val,
                           const DjCrnSummary *crn,
                           const DjQualitySensitivity *qsens,
                           const DjOutputSummary *out_sum,
                           const DjRunContext *ctx);

bool dj_finalize_results_json(const char *out_dir,
                              const char *run2_hash_hex,
                              bool o0_parity_ok,
                              bool doc_refs_ok);

#endif /* DJ_STAGES_H */
