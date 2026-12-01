#ifndef NG_ECO_RULES_H
#define NG_ECO_RULES_H

#include "nagare.h"

typedef enum {
    NG_ECO_TIER_SOVEREIGN = 0,
    NG_ECO_TIER_MONEY_MKT = 1,
    NG_ECO_TIER_CAPITAL_MKT = 2,
    NG_ECO_TIER_DERIVATIVES = 3,
    NG_ECO_TIER_INFRA_CLEARING = 4,
    NG_ECO_TIER_BANKING_CREDIT = 5,
    NG_ECO_TIER_NONBANK_ALT = 6
} NgEcoCategory;

typedef struct {
    int id;
    char code[40];
    NgEcoCategory category;
    int tenor_days;
    double base_haircut_bps;
    double exposure_limit_bps;
    double default_loss_bps;
    double netting_affinity;
    int collateral_tier; /* 1=HQLA Level 1, 2=Level 2A/B, 3=Corporate/Credit, 4=Structured/Illiquid */
    double rtgs_dependency;
    double benchmark_settled_pct;
    double liquidity_scale;
} NgEcoRule;

void ng_eco_rules_init(NgEcoRule rules[NG_NUM_ECOSYSTEMS]);
const char *ng_eco_category_name(NgEcoCategory cat);
double ng_eco_pair_affinity(const NgEcoRule *src, const NgEcoRule *dst);
double ng_eco_effective_haircut_bps(const NgEcoRule *rule, int quality_idx, int disruption_idx);
int ng_eco_rules_verify_unique(const NgEcoRule rules[NG_NUM_ECOSYSTEMS]);

#endif /* NG_ECO_RULES_H */
