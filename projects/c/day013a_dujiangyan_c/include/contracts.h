#ifndef DJ_CONTRACTS_H
#define DJ_CONTRACTS_H

#include "pairs.h"
#include "registry.h"

#include <stdbool.h>
#include <stdint.h>

#define DJ_STEP_BINS 11U /* 11 x 75 = 825 steps */

typedef struct {
    uint16_t contract_id;
    double mean_turn_fairness;
    double priority_adherence;
    double friction_loss_ratio;
    uint32_t active_pairs;
} DjContractAuditRow;

typedef struct {
    uint32_t bin_id;
    uint32_t start_step;
    uint32_t end_step;
    uint32_t pair_count;
    double share_pct;
} DjStepBinRow;

typedef struct {
    DjContractAuditRow contracts[DJ_NUM_CONTRACTS];
    DjStepBinRow step_bins[DJ_STEP_BINS];
    uint32_t total_step_pairs;
    bool step_coverage_ok;
} DjContractReport;

void dj_build_contract_report(const DjRegistry *reg,
                              const DjPairTable *pt,
                              DjContractReport *out);

bool dj_write_contract_report_csvs(const char *out_dir,
                                   const DjRegistry *reg,
                                   const DjContractReport *rep);

bool dj_verify_contract_report(const DjContractReport *rep);

#endif /* DJ_CONTRACTS_H */
