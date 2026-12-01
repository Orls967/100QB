#ifndef NG_PROCYCLICAL_FEEDBACK_H
#define NG_PROCYCLICAL_FEEDBACK_H

#include "model.h"
#include "nagare.h"
#include "registry.h"

typedef struct {
    double initial_leverage;
    double final_leverage;
    double cumulative_deleveraging;
    double price_impact_pct;
    double margin_spiral_amp;
    int circuit_breaker_trips;
} NgFeedbackReport;

NgFeedbackReport ng_procyclical_feedback_run(const NgRegistry *reg, const NgModelTables *mt,
                                             int d, int q, int p, int rounds);

#endif /* NG_PROCYCLICAL_FEEDBACK_H */
