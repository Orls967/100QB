#ifndef DJ_ECO_RULES_H
#define DJ_ECO_RULES_H

#include "model.h"
#include "registry.h"

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint16_t eco_id;
    double primary_score_bp;
    double secondary_penalty_bp;
    double effective_efficiency;
    bool domain_gate_passed;
} DjEcoDomainEval;

DjEcoDomainEval dj_eval_ecosystem_domain_rule(const DjEcosystemSpec *eco,
                                              const DjWaterLedger *ledger,
                                              int64_t qrej_kl,
                                              int64_t conflict_sum);

bool dj_verify_all_40_eco_domain_rules(const DjRegistry *reg);

#endif /* DJ_ECO_RULES_H */
