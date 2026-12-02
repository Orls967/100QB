#ifndef SHAKKEI_ECO_RULES_H
#define SHAKKEI_ECO_RULES_H

#include "registry.h"

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    int32_t meta_bonus_bp;
    int32_t territory_relax_bp;
    int32_t expiry_delta_bp;
    int32_t leak_delta_bp;
    int32_t clear_cap_delta;
    int32_t sublic_delta_bp;
    int32_t special_score_bp;
} ShEcoRuleOutcome;

ShEcoRuleOutcome sh_eval_eco_domain_rule(uint16_t eco_id, uint8_t rights_type, uint8_t territory_match,
                                         int32_t meta_eff_bp, int32_t clarity_eff_bp, uint8_t policy_id);
bool sh_verify_all_40_eco_rules(uint16_t *distinct_count);

#endif
