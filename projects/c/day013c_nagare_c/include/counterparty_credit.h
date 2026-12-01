#ifndef NG_COUNTERPARTY_CREDIT_H
#define NG_COUNTERPARTY_CREDIT_H

#include "model.h"
#include "nagare.h"
#include "registry.h"

typedef struct {
    double mean_pd_bps;
    double downgrade_migration_pct;
    double credit_line_withdrawal_pct;
    double expected_loss_rate;
    int high_risk_ecos;
} NgCounterpartyCreditReport;

NgCounterpartyCreditReport ng_counterparty_credit_eval(const NgRegistry *reg, const NgModelTables *mt,
                                                       int d, int q, int p);

#endif /* NG_COUNTERPARTY_CREDIT_H */
