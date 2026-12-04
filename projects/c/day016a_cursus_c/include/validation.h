#ifndef CURSUS_VALIDATION_H
#define CURSUS_VALIDATION_H

#include "audit.h"
#include "output.h"
#include "scenarios.h"
#include "stats.h"
#include <stdint.h>

typedef struct {
    char spec_lock_hash[128];
    int32_t logical_c_lines;
    int32_t total_c_lines;
    int32_t stages_completed;
    int64_t logical_manifest_entries;
    uint64_t run1_hash;
    uint64_t run2_hash;
    uint64_t worker_parity_fnv1a;
    int32_t workers_used;
    double elapsed_sec;
    double peak_rss_mb;
    int archive_verified;
    int reg_ok;
    int reg_unused;
    int reg_min_role;
    int reg_dup;
    int reg_eco_min;
    int fixtures_ok;
    int eco_bench_ok;
    int eco_distinct;
    double eco_ontime[CR_NUM_ECOSYSTEMS];
    cr_svg_summary_t svg;
    cr_audit_summary_t audit;
    cr_stats_report_t stats;
} cr_finalize_ctx_t;

int cr_write_results_json(const char *out_dir, const cr_finalize_ctx_t *ctx);

#endif
