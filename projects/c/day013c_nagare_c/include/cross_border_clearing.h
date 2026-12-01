#ifndef NG_CROSS_BORDER_CLEARING_H
#define NG_CROSS_BORDER_CLEARING_H

#include "model.h"
#include "nagare.h"
#include "registry.h"

typedef struct {
    double pooling_efficiency;
    double ringfence_trapped_liq;
    double timezone_overlap_hours;
    double resolution_stay_coverage;
} NgCrossBorderReport;

NgCrossBorderReport ng_cross_border_clearing_eval(const NgRegistry *reg, const NgModelTables *mt,
                                                  int d, int m, int p);

#endif /* NG_CROSS_BORDER_CLEARING_H */
