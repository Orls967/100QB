#ifndef NG_DOMAIN_ANALYTICS_H
#define NG_DOMAIN_ANALYTICS_H

#include "model.h"
#include "nagare.h"
#include "registry.h"

typedef struct {
    double metric_a;
    double metric_b;
    double metric_c;
    double stress_score;
    int passed;
} NgDomainMetric;

NgDomainMetric ng_analyze_collateral_haircut(const NgRegistry *reg, const NgModelTables *mt, int d, int q, int p);
NgDomainMetric ng_analyze_netting_engine(const NgRegistry *reg, const NgModelTables *mt, int m, int p);
NgDomainMetric ng_analyze_contagion_graph(const NgRegistry *reg, const NgModelTables *mt, int d, int p);
NgDomainMetric ng_analyze_rtgs_rails(const NgRegistry *reg, const NgModelTables *mt, int d, int k, int p);
NgDomainMetric ng_analyze_repo_markets(const NgRegistry *reg, const NgModelTables *mt, int d, int f, int p);
NgDomainMetric ng_analyze_ccp_margin(const NgRegistry *reg, const NgModelTables *mt, int d, int m, int p);
NgDomainMetric ng_analyze_liquidity_buffers(const NgRegistry *reg, const NgModelTables *mt, int d, int q, int p);
NgDomainMetric ng_analyze_resolution_regimes(const NgRegistry *reg, const NgModelTables *mt, int d, int p);
NgDomainMetric ng_analyze_trade_finance(const NgRegistry *reg, const NgModelTables *mt, int d, int f, int p);
NgDomainMetric ng_analyze_digital_reserves(const NgRegistry *reg, const NgModelTables *mt, int d, int q, int p);
NgDomainMetric ng_analyze_supervisory_stress(const NgRegistry *reg, const NgModelTables *mt, int d, int p);

#endif /* NG_DOMAIN_ANALYTICS_H */
