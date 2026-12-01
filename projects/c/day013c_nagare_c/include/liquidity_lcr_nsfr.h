#ifndef NG_LIQUIDITY_LCR_NSFR_H
#define NG_LIQUIDITY_LCR_NSFR_H

#include "model.h"
#include "nagare.h"
#include "registry.h"

typedef struct {
    double hqla_level1;
    double hqla_level2a;
    double hqla_level2b;
    double net_cash_outflow_30d;
    double lcr_ratio;
    double nsfr_ratio;
    int ecosystems_below_100pct;
} NgLcrNsfrReport;

NgLcrNsfrReport ng_lcr_nsfr_evaluate(const NgRegistry *reg, const NgModelTables *mt, int d, int q, int p);
double ng_lcr_ecosystem(const NgEcoRule *er, const NgDisruptionProfile *dp, const NgQualityRegime *qr,
                        const NgPolicySpec *ps, double *out_nsfr);

#endif /* NG_LIQUIDITY_LCR_NSFR_H */
