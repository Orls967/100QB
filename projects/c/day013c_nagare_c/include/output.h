#ifndef NG_OUTPUT_H
#define NG_OUTPUT_H

#include "audit.h"
#include "model.h"
#include "nagare.h"
#include "registry.h"
#include "scenarios.h"

int ng_output_write_all(const NgConfig *cfg, const NgRegistry *reg, const NgModelTables *mt,
                        const NgScenarioBatch *batch, const NgAuditBundle *audits,
                        const NgStageRecord stages[NG_NUM_STAGES],
                        const NgCriterion criteria[NG_NUM_CRITERIA],
                        const NgRunSummary *summary, int write_svgs);

int ng_output_write_results_json(const char *out_dir, const NgStageRecord stages[NG_NUM_STAGES],
                                 const NgCriterion criteria[NG_NUM_CRITERIA],
                                 const NgRunSummary *summary, const NgAuditBundle *audits);

#endif /* NG_OUTPUT_H */
