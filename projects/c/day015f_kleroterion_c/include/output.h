#ifndef KL_OUTPUT_H
#define KL_OUTPUT_H

#include "audit.h"
#include "model.h"
#include "pairs.h"
#include "registry.h"
#include "stages.h"
#include "stats.h"
#include <stdint.h>

#define KL_TARGET_SVGS 6555
#define KL_SAMPLE_CSVS 60
#define KL_MAX_SVG_BYTES 15360

typedef struct {
    int svg_count;
    int chart_types;
    int unique_hashes;
    int min_svg_bytes;
    int med_svg_bytes;
    int max_svg_bytes;
    uint64_t det_svg_fnv1a;
} kl_svg_summary_t;

int kl_write_scenarios_csv(const char *out_dir, const kl_scenario_res_t *results,
                           int n_jobs, uint64_t *out_csv_hash);
int kl_write_traces(const char *out_dir, const kl_trace_entry_t *trace_buf,
                    int trace_len, const kl_crn_study_t *crn);
int kl_write_registry_and_policy_audit(const char *out_dir, const kl_registry_t *reg,
                                       const kl_scenario_res_t *results, int n_jobs);
int kl_write_svgs(const char *out_dir, const kl_scenario_res_t *results, int n_jobs,
                  const kl_crn_study_t *crn, kl_svg_summary_t *out_sum);
int kl_write_stage_manifests(const char *out_dir, const kl_stage_info_t *stages,
                             int total_manifest_entries);
int kl_write_results_json(const char *out_dir, const kl_registry_t *reg,
                          const kl_scenario_res_t *results, int n_jobs,
                          const kl_audit_summary_t *audit, const kl_crn_study_t *crn,
                          const kl_svg_summary_t *svg_sum, int total_manifest,
                          double elapsed_sec, double peak_rss_mb, int workers,
                          int small_mode, uint64_t csv_hash, uint64_t worker_hash,
                          uint64_t run1_hash, uint64_t run2_hash, int archive_verified);

#endif
