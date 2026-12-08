#ifndef CLOACA_AUDIT_H
#define CLOACA_AUDIT_H

#include "model.h"
#include "registry.h"

typedef struct {
    int entities;
    int roles;
    int ecosystems;
    int entities_per_eco;
    int unused_roles;
    int min_role_usage;
    int invalid_entities;
    int ok;
} cl_registry_audit_t;

typedef struct {
    int total_lines;
    int logic_lines_total;
    int logic_lines_catalog;
    int logic_lines_non_catalog;
} cl_line_counts_t;

cl_registry_audit_t cl_check_registry(const cl_registry_t *reg);
int cl_check_ledgers(const cl_scenario_result_t *results, int count);
void cl_check_all_pairs(const cl_scenario_result_t *results, int count, int *pair_fail, int *self_sum);
void cl_check_finite_and_bounds(const cl_scenario_result_t *results, int count, int *non_finite, int *oob);
int cl_check_constant_columns(const cl_scenario_result_t *results, int count);
int cl_verify_trace(const cl_trace_record_t *records, int count);
cl_line_counts_t cl_count_c_lines(const char *project_root);

#endif
