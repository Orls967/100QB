#ifndef SY_CONTRACTS_H
#define SY_CONTRACTS_H

#include "pairs.h"
#include "registry.h"

#include <stdbool.h>
#include <stdint.h>

#define SY_STEP_BINS 12U /* 12 x 86 = 1032 steps */

typedef struct {
    uint16_t contract_id;
    double permit_strictness;
    double cross_friction;
    uint32_t active_pairs;
} SyContractAuditRow;

typedef struct {
    uint32_t bin_id;
    uint32_t start_step;
    uint32_t end_step;
    uint32_t pair_count;
    double share_pct;
} SyStepBinRow;

typedef struct {
    SyContractAuditRow contracts[SY_NUM_CONTRACTS];
    SyStepBinRow step_bins[SY_STEP_BINS];
    uint32_t total_step_pairs;
    bool step_coverage_ok;
} SyContractReport;

void sy_build_contract_report(const SyRegistry *reg,
                              const SyPairTable *pt,
                              SyContractReport *out);

bool sy_verify_contract_report(const SyContractReport *rep);

#endif /* SY_CONTRACTS_H */
