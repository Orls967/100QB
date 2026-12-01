#ifndef NG_REPO_TRIPARTY_H
#define NG_REPO_TRIPARTY_H

#include "model.h"
#include "nagare.h"
#include "registry.h"

typedef struct {
    double gc_basket_fill_pct;
    double fail_to_deliver_bps;
    double overnight_roll_share;
    double triparty_agent_buffer;
} NgRepoTripartyReport;

NgRepoTripartyReport ng_repo_triparty_eval(const NgRegistry *reg, const NgModelTables *mt, int d, int q, int p);

#endif /* NG_REPO_TRIPARTY_H */
