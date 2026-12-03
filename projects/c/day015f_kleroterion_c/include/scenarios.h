#ifndef KL_SCENARIOS_H
#define KL_SCENARIOS_H

#include "model.h"
#include "pairs.h"
#include "registry.h"
#include <stdint.h>

#define KL_TOTAL_SCENARIOS (KL_NUM_DIS * KL_NUM_ISC * KL_NUM_DEM * KL_NUM_CAP * KL_NUM_RULE * KL_NUM_POL)
#define KL_SMALL_SCENARIOS 360

void kl_build_factorial_jobs(kl_scenario_cfg_t *jobs, int n_jobs);
void kl_simulate_scenario(const kl_registry_t *reg, const kl_scenario_cfg_t *cfg,
                          kl_pair_bitmap_t *bm, kl_scenario_res_t *res,
                          kl_trace_entry_t *trace_buf, int trace_cap, int *trace_len,
                          int full_pair_mode);
void kl_run_factorial_workers(const kl_registry_t *reg, const kl_scenario_cfg_t *jobs,
                              int n_jobs, int workers, kl_scenario_res_t *results,
                              kl_trace_entry_t *ref_trace, int ref_cap, int *ref_len);
uint64_t kl_hash_scenario_results(const kl_scenario_res_t *results, int n_jobs);
void kl_hot_loop_alloc_reset(void);
void kl_hot_loop_alloc_record(void);
uint64_t kl_hot_loop_alloc_count(void);

#endif
