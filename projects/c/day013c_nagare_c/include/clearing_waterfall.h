#ifndef NG_CLEARING_WATERFALL_H
#define NG_CLEARING_WATERFALL_H

#include "model.h"
#include "nagare.h"
#include "registry.h"

typedef struct {
    double defaulter_im_used;
    double defaulter_df_used;
    double ccp_sitg_used;
    double mutualized_df_used;
    double assessment_called;
    double vmgh_haircut_loss;
    double uncovered_residual;
    int waterfall_exhausted;
} NgWaterfallResult;

NgWaterfallResult ng_clearing_waterfall_run(const NgRegistry *reg, const NgModelTables *mt,
                                            int d, int m, int p, int num_defaulters);
double ng_clearing_cover2_adequacy(const NgRegistry *reg, const NgModelTables *mt, int d, int m, int p);
int ng_clearing_waterfall_sweep(const NgRegistry *reg, const NgModelTables *mt, int m, int p);

#endif /* NG_CLEARING_WATERFALL_H */
