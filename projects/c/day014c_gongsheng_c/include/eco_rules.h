#ifndef GONGSHENG_ECO_RULES_H
#define GONGSHENG_ECO_RULES_H

#include "registry.h"

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    int32_t hab_bonus_bp;
    int32_t decay_delta_bp;
    int32_t void_delta_bp;
    int32_t cap_delta_u;
    int32_t sublet_delta_bp;
    int32_t special_score_bp;
} GsEcoRuleOutcome;

GsEcoRuleOutcome gs_eval_eco_domain_rule(uint16_t eco_id, uint8_t size_cls, uint8_t dist_match,
                                         int32_t hab_eff_bp, int32_t sanit_eff_bp, uint8_t policy_id);
bool gs_verify_all_20_eco_rules(uint16_t *distinct_count);

#endif
