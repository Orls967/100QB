#ifndef CLOACA_OUTPUT_H
#define CLOACA_OUTPUT_H

#include "audit.h"
#include "model.h"
#include "report_svg.h"
#include "stages.h"
#include "stats.h"

const char *cl_csv_header(void);
int cl_format_scenario_row(const cl_scenario_result_t *r, char *buf, int cap);
void cl_write_scenarios_csv(const char *path, const cl_scenario_result_t *results, int count, char hash_out[17]);
void cl_write_samples(const char *samples_dir, const cl_scenario_result_t *results, int count);
void cl_write_traces(const char *path, const cl_trace_record_t *records, int count);
void cl_write_stages(const char *stages_dir, const cl_stage_entry_t list[CL_NUM_STAGES]);
int cl_write_manifest(const char *out_dir, int sc_count, int svg_count, int stage_count, int trace_count, int sample_count);
int cl_load_scenarios_csv(const char *path, cl_scenario_result_t *out, int max_count, char hash_out[17]);

void cl_write_results_json(
    const char *path,
    const char *spec_lock_hash,
    const char *csv_hash,
    const char *svg_hash,
    const char *worker_parity_hash,
    const char *run1_hash,
    const char *run2_hash,
    const char *small_hash,
    double sim_seconds,
    double total_seconds,
    const cl_line_counts_t *lc,
    const cl_svg_summary_t *svg_sum,
    int manifest_entries,
    int trace_records,
    int const_cols,
    int hole_ok,
    int sens_ok,
    const char vac_flags[8][96],
    int vac_count,
    const cl_hypothesis_eval_t hyps[3],
    const cl_interaction_eval_t *inter,
    const cl_placebo_eval_t *placebo,
    const cl_criterion_result_t criteria[15],
    const cl_policy_crn_entry_t policy_crn[CL_NUM_POLICIES]
);

#endif
