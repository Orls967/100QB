#ifndef NG_COLLATERAL_HAIRCUT_MATRIX_H
#define NG_COLLATERAL_HAIRCUT_MATRIX_H

#include "model.h"
#include "nagare.h"
#include "registry.h"

typedef struct {
    double grid_bps[NG_NUM_QUALITIES][4];
    double basel_floor_bps[4];
    int floor_violations;
} NgHaircutMatrixReport;

NgHaircutMatrixReport ng_haircut_matrix_calibrate(const NgRegistry *reg, const NgModelTables *mt,
                                                  int d, int p);

#endif /* NG_COLLATERAL_HAIRCUT_MATRIX_H */
