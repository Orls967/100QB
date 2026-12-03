#ifndef LM_ECO_RULES_H
#define LM_ECO_RULES_H

#include "registry.h"
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    int32_t cap_bonus_u;
    int32_t moist_pen_bp;
    int32_t lend_shift_bp;
    int32_t burn_factor_bp;
    uint32_t signature;
} LmEcoRuleEffect;

LmEcoRuleEffect lm_eco_apply_rule(uint8_t eco_id, uint8_t dis_id, uint8_t fuel_id,
                                  uint8_t pol_id, int32_t raw_offer_u);
bool lm_verify_all_20_eco_rules(uint16_t *distinct_count);

#endif
