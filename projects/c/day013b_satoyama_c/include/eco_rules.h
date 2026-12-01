#ifndef SY_ECO_RULES_H
#define SY_ECO_RULES_H

#include "model.h"
#include "registry.h"

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint16_t eco_id;
    double primary_score_bp;
    double eco_stress_bp;
    double effective_throughput;
    bool domain_gate_passed;
} SyEcoDomainEval;

SyEcoDomainEval sy_eval_ecosystem_domain_rule(const SyEcosystemSpec *eco,
                                              const SyQuotaLedger *ledger,
                                              int64_t drej_ph,
                                              int64_t conflict_sum);

bool sy_verify_all_50_eco_domain_rules(const SyRegistry *reg);

#endif /* SY_ECO_RULES_H */
