#ifndef SHAKKEI_CONTRACTS_H
#define SHAKKEI_CONTRACTS_H

#include "model.h"
#include "pairs.h"
#include "registry.h"

#include <stdbool.h>
#include <stdint.h>

#define SH_CONTRACT_BINS 11
#define SH_STEPS_PER_BIN 75

typedef struct {
    int64_t bin_offered[SH_CONTRACT_BINS];
    int64_t bin_licensed[SH_CONTRACT_BINS];
    int64_t bin_sublicensed[SH_CONTRACT_BINS];
    int64_t bin_rejected[SH_CONTRACT_BINS];
    int64_t bin_lost[SH_CONTRACT_BINS];
    int64_t bin_queued[SH_CONTRACT_BINS];
    double contract_lic_ratio[SH_NUM_CONTRACTS];
    double contract_sublic_ratio[SH_NUM_CONTRACTS];
    double contract_dispute_idx[SH_NUM_CONTRACTS];
    bool all_bins_balanced;
} ShContractReport;

ShContractReport sh_build_contract_report(const ShScenarioResult *results, uint32_t n_jobs,
                                          const ShRegistry *reg, const ShPairTable *pt);
bool sh_verify_contract_report(const ShContractReport *cr);
bool sh_write_contract_report_json(const char *out_dir, const ShContractReport *cr);

#endif
