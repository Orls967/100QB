#ifndef KL_VALIDATION_H
#define KL_VALIDATION_H

#include "registry.h"
#include "model.h"

int kl_check_worker_parity(const kl_registry_t *reg, int workers, uint64_t *out_hash);
int kl_verify_file_exists_nonempty(const char *path);
int kl_verify_disturbance_profiles(void);
int kl_verify_demand_ar1_seasonality(void);
int kl_verify_bipartite_gate_coverage(const kl_registry_t *reg);
int kl_verify_all_policies_distinct(const kl_registry_t *reg);
int kl_verify_csv_header_and_rows(const char *csv_path, int expected_rows);
int kl_verify_svg_xml_header(const char *svg_path);
int kl_verify_spec_hash_len(const char *hash_str);

#endif
