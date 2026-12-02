#ifndef SHAKKEI_ROYALTY_REPORT_H
#define SHAKKEI_ROYALTY_REPORT_H

#include "pairs.h"
#include "registry.h"

#include <stdbool.h>
#include <stdint.h>

#define SH_ROYALTY_BINS 10

typedef struct {
    double pol_dis_royalty[SH_NUM_POLICIES][SH_NUM_DISRUPTIONS];
    double pol_dis_dispute[SH_NUM_POLICIES][SH_NUM_DISRUPTIONS];
    double pol_qual_licensed[SH_NUM_POLICIES][SH_NUM_QUALITIES];
    double pol_qual_conflict[SH_NUM_POLICIES][SH_NUM_QUALITIES];
    double eco_royalty_share[SH_NUM_ECOSYSTEMS];
    double hhi_index;
    double theil_t_index;
    double theil_l_index;
    double atkinson_index;
    double top10_share;
    int64_t total_royalty_k;
    int64_t total_tx_cost_k;
    uint32_t scenarios_aggregated;
} ShRoyaltyReport;

ShRoyaltyReport sh_build_royalty_report(const ShScenarioResult *results, uint32_t n_jobs,
                                        const ShRegistry *reg, const ShPairTable *pt);
bool sh_verify_royalty_report_invariants(const ShRoyaltyReport *rr);
bool sh_write_royalty_report_json(const char *out_dir, const ShRoyaltyReport *rr);

#endif
