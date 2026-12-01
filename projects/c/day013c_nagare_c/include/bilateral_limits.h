#ifndef NG_BILATERAL_LIMITS_H
#define NG_BILATERAL_LIMITS_H

#include "model.h"
#include "nagare.h"
#include "registry.h"

typedef struct {
    int total_pairs_checked;
    int limit_breaches;
    double max_utilization_pct;
    double throttled_volume_pct;
} NgBilateralLimitReport;

NgBilateralLimitReport ng_bilateral_limits_audit(const NgRegistry *reg, const NgModelTables *mt,
                                                 int d, int m, int p);

#endif /* NG_BILATERAL_LIMITS_H */
