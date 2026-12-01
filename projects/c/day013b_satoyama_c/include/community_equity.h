#ifndef SY_COMMUNITY_EQUITY_H
#define SY_COMMUNITY_EQUITY_H

#include "audit.h"
#include "scenarios.h"

#include <stdbool.h>
#include <stdint.h>

#define SY_COMMUNITY_ECOS 8U

typedef struct {
    uint16_t eco_id;
    const char *name;
    double resident_consent_idx;
    double served_share;
    double conflict_intensity;
} SyCommunityStat;

typedef struct {
    SyCommunityStat sites[SY_COMMUNITY_ECOS];
    double mean_consent_idx;
    double homestay_to_hotel_ratio;
    double cultural_load_balance;
} SyCommunityEquityReport;

void sy_analyze_community_equity(const SyRegistry *reg,
                                 const SyAnalyticsSummary *ana,
                                 const SyEcoAgg *eco_agg,
                                 SyCommunityEquityReport *out);

bool sy_verify_community_equity_invariants(const SyCommunityEquityReport *rep);

#endif /* SY_COMMUNITY_EQUITY_H */
