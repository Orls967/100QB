#ifndef NG_CREDIT_VALUATION_H
#define NG_CREDIT_VALUATION_H

#include "model.h"
#include "nagare.h"
#include "registry.h"

typedef struct {
    double cva_bps;
    double dva_bps;
    double fva_bps;
    double mva_bps;
    double kva_bps;
    double total_xva_bps;
} NgXvaReport;

NgXvaReport ng_credit_valuation_eval(const NgRegistry *reg, const NgModelTables *mt,
                                     int d, int f, int m, int p);

#endif /* NG_CREDIT_VALUATION_H */
