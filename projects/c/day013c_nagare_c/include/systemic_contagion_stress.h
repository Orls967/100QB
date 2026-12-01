#ifndef NG_SYSTEMIC_CONTAGION_STRESS_H
#define NG_SYSTEMIC_CONTAGION_STRESS_H

#include "model.h"
#include "nagare.h"
#include "pairs.h"
#include "registry.h"

typedef struct {
    double direct_default_loss;
    double repo_freeze_spillover;
    double fire_sale_markdown;
    double rtgs_withholding_drag;
    double total_systemic_loss_pct;
    int distressed_ecosystems;
} NgSystemicContagionReport;

NgSystemicContagionReport ng_systemic_contagion_run(const NgRegistry *reg, const NgPairTable *pt,
                                                    const NgModelTables *mt, int d, int q, int p);

#endif /* NG_SYSTEMIC_CONTAGION_STRESS_H */
