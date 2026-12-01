#ifndef NG_VALIDATION_H
#define NG_VALIDATION_H

#include "model.h"
#include "nagare.h"
#include "scenarios.h"

typedef struct {
    int csv_rows_ok;
    int svg_valid_count;
    int svg_oversize_count;
    int gallery_ok;
    int trace_ok;
    int haircut_monotonic_ok;
    int capacity_order_ok;
    int rtgs_outage_latency_ok;
    int ccp_netting_ok;
    int sovereign_stress_ok;
    int fire_sale_loss_ok;
    int bank_run_ok;
    int fx_squeeze_ok;
    int balanced_vs_laissez_ok;
    int zero_missing_samples_ok;
} NgValidationReport;

void ng_validation_check_batch(const NgScenarioBatch *batch, NgValidationReport *rep);
void ng_validation_check_files(const char *out_dir, NgValidationReport *rep);

#endif /* NG_VALIDATION_H */
