#ifndef NG_MATRIX_SOLVERS_H
#define NG_MATRIX_SOLVERS_H

#include "model.h"
#include "nagare.h"
#include "pairs.h"
#include "registry.h"

typedef struct {
    double total_obligations;
    double total_cleared;
    double shortfall;
    double max_residual;
    int iterations;
    int defaulting_ecosystems;
} NgClearingVectorReport;

NgClearingVectorReport ng_solve_eisenberg_noe_60(const NgRegistry *reg, const NgPairTable *pt,
                                                 const NgModelTables *mt, int d, int p);

#endif /* NG_MATRIX_SOLVERS_H */
