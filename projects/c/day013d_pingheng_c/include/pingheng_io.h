#ifndef PH_PINGHENG_IO_H
#define PH_PINGHENG_IO_H

#include "audit.h"
#include "pingheng.h"
#include "registry.h"
#include "scenarios.h"



int ph_telemetry_write_reports(const PhRegistry *reg, const PhModelTables *mt,
                               const PhScenarioBatch *batch, const PhAuditBundle *bundle,
                               const char *out_dir);



int ph_svg_generate_all(const PhRegistry *reg, const PhScenarioBatch *batch,
                        const PhAuditBundle *bundle, const char *out_dir,
                        int *out_count, int *out_max_bytes, uint64_t *out_fnv1a);

int ph_svg_write_gallery(const char *out_dir, int svg_count);



typedef struct {
    char id[8];
    char group[24];
    char name[48];
    char artifact[64];
    double metric;
    int passed;
} PhStageRecord;

typedef struct {
    char group[24];
    int total;
    int passed;
    double mean_metric;
} PhStageGroupSummary;

void ph_stages_execute_all(const PhRegistry *reg, const PhModelTables *mt,
                           const PhScenarioBatch *batch, const PhAuditBundle *bundle,
                           const char *out_dir, PhStageRecord stages[PH_NUM_STAGES]);

int ph_stages_summarize_groups(const PhStageRecord stages[PH_NUM_STAGES],
                               PhStageGroupSummary groups[16], int max_groups);



int ph_validate_csv_columns_and_const(const PhScenarioBatch *batch, int *out_const_cols,
                                      int *out_bad_rows, char *out_vacuous, size_t vac_sz);
int ph_validate_results_json_schema(const char *path);
int ph_validate_csv_gz_reconcile(const char *gz_path, const PhScenarioBatch *batch,
                                 uint64_t seed, int sample_rows);
int ph_validate_ecosystems_csv_sum(const char *eco_csv_path, const PhEnergyLedger *ref_total);
int ph_validate_samples_parity(const char *out_dir, const PhScenarioBatch *batch);
int ph_validate_svgs_xml_and_size(const char *out_dir, int expected_count);



int ph_output_write_scenarios_csv(const PhScenarioBatch *batch, const char *out_dir,
                                  uint64_t *out_csv_hash);
int ph_output_write_samples(const PhScenarioBatch *batch, const char *out_dir);
int ph_output_write_ecosystems_csv(const PhRegistry *reg, const PhScenarioBatch *batch,
                                   const char *out_dir);
int ph_output_write_reference_trace(const PhRegistry *reg, const PhModelTables *mt,
                                    const char *out_dir);
int ph_output_write_audits_json(const PhAuditBundle *bundle, const char *out_dir);
int ph_output_write_stage_manifest(const PhStageRecord stages[PH_NUM_STAGES], int svg_count,
                                   int scenario_count, const char *out_dir,
                                   int *out_manifest_entries);
int ph_output_write_results_json(const PhCriterion criteria[PH_NUM_CRITERIA],
                                 const PhAuditBundle *bundle, const PhScenarioBatch *batch,
                                 const char *out_dir, double elapsed_sec, double peak_rss_mb,
                                 int workers, int small_mode, int logical_lines, int total_lines,
                                 uint64_t csv_hash, uint64_t svg_hash, uint64_t worker_hash,
                                 uint64_t run1_hash, uint64_t run2_hash, int svg_count,
                                 int max_svg_bytes, int manifest_entries, int stages_passed,
                                 int run_completed_ok, int archive_verified);


#endif /* PH_PINGHENG_IO_H */
