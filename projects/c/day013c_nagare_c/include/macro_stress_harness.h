#ifndef NG_MACRO_STRESS_HARNESS_H
#define NG_MACRO_STRESS_HARNESS_H

#include "model.h"
#include "nagare.h"
#include "pairs.h"
#include "registry.h"

typedef struct {
    double disruption_severity[NG_NUM_DISRUPTIONS];
    double policy_mitigation[NG_NUM_POLICIES];
    double category_vulnerability[7];
    double worst_case_shortfall;
    double best_case_mitigation;
    int most_vulnerable_category;
    int most_effective_policy;
    int checks_passed;
} NgMacroStressReport;

NgMacroStressReport ng_macro_stress_harness_run(const NgRegistry *reg, const NgPairTable *pt,
                                                const NgModelTables *mt);
int ng_macro_stress_verify_policy_dominance(const NgMacroStressReport *rep);
int ng_macro_stress_check_all_pillars(const NgRegistry *reg, const NgModelTables *mt, int d, int p);
int ng_macro_stress_write_summary(const char *path, const NgMacroStressReport *rep);

#endif /* NG_MACRO_STRESS_HARNESS_H */
