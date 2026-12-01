#ifndef NG_STAGES_H
#define NG_STAGES_H

#include "audit.h"
#include "model.h"
#include "nagare.h"
#include "pairs.h"
#include "registry.h"
#include "scenarios.h"
#include "validation.h"

void ng_stages_execute_all(const NgConfig *cfg, const NgRegistry *reg, const NgPairTable *pt,
                           const NgModelTables *mt, const NgScenarioBatch *batch,
                           const NgAuditBundle *audits, const NgValidationReport *vrep,
                           NgStageRecord stages[NG_NUM_STAGES]);

void ng_criteria_evaluate_all(const NgConfig *cfg, const NgRegistry *reg, const NgPairTable *pt,
                              const NgScenarioBatch *batch, const NgAuditBundle *audits,
                              const NgValidationReport *vrep, const NgRunSummary *summary,
                              const NgStageRecord stages[NG_NUM_STAGES],
                              NgCriterion criteria[NG_NUM_CRITERIA]);

#endif /* NG_STAGES_H */
