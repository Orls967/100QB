#ifndef NG_INTRADAY_LSM_H
#define NG_INTRADAY_LSM_H

#include "model.h"
#include "nagare.h"
#include "registry.h"

typedef struct {
    double gross_submitted;
    double bilateral_offset;
    double multilateral_offset;
    double queued_end_of_day;
    double throughput_pct;
    double gridlock_risk;
} NgLsmReport;

NgLsmReport ng_intraday_lsm_solve(const NgRegistry *reg, const NgModelTables *mt, int d, int k, int p);

#endif /* NG_INTRADAY_LSM_H */
