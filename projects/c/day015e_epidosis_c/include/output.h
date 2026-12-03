#ifndef EP_OUTPUT_H
#define EP_OUTPUT_H

#include "audit.h"
#include "stats.h"
#include "validation.h"
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    const EpRegistry *reg;
    const EpScenarioResult *res;
    uint32_t scenario_count;
    bool small_mode;
    int workers;
    double elapsed_sec;
    double peak_rss_mb;
    uint32_t unused_roles;
    uint32_t min_role_use;
    uint32_t min_eco_cnt;
    uint32_t dup_jobdesks;
    bool hole_ok;
    bool pair_sens_ok;
    bool fixtures_ok;
    bool neg_ok;
    bool eco_bench_ok;
    uint32_t distinct_eco_cnt;
    uint32_t stages_completed;
    uint32_t trace_rows;
    uint32_t svg_count;
    uint32_t svg_chart_types;
    uint32_t svg_unique_hashes;
    uint32_t min_svg_bytes;
    uint32_t med_svg_bytes;
    uint32_t max_svg_bytes;
    uint64_t manifest_entries;
    uint64_t csv_hash;
    uint64_t svg_hash;
    uint64_t worker_parity_hash;
    uint64_t run1_hash;
    uint64_t run2_hash;
    bool worker_parity_ok;
    EpGlobalAudit audit;
    EpCrnRow crn_rows[EP_NUM_POLICIES];
    uint32_t crn_sig_cnt;
    EpHypothesisResult c13a;
    EpHypothesisResult c13b;
    EpHypothesisResult c13c;
    EpHypothesisResult c13d_placebo;
    EpValidation val;
} EpFinalState;

uint64_t ep_write_scenarios_csv_and_samples(const char *out_dir,
                                            const EpScenarioResult *res,
                                            uint32_t count);
uint32_t ep_write_reference_trace(const char *out_dir, const EpRegistry *reg,
                                  const EpPairTable *pt);
uint64_t ep_write_svgs(const char *out_dir, const EpScenarioResult *res,
                       uint32_t count, const EpGlobalAudit *audit,
                       const EpCrnRow crn_rows[EP_NUM_POLICIES],
                       uint32_t *svg_count_out, uint32_t *chart_types_out,
                       uint32_t *unique_hashes_out, uint32_t *min_bytes_out,
                       uint32_t *med_bytes_out, uint32_t *max_bytes_out);
uint64_t ep_write_manifest(const char *out_dir, const EpRegistry *reg,
                           uint32_t scenario_count, uint32_t svg_count);
bool ep_write_eco_and_policy_reports(const char *out_dir, const EpRegistry *reg,
                                     const EpGlobalAudit *audit);
bool ep_write_results_json(const char *out_dir, const EpFinalState *st,
                           bool archive_verified);
uint64_t ep_hash_file_fnv1a(const char *path);

#endif
