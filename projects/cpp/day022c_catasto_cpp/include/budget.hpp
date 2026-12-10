#pragma once

#include <cstdint>

namespace catasto {

struct BudgetLedger {
    int64_t initial_budget_unit = 0;
    int64_t fee_income_unit = 0;
    int64_t survey_cost_unit = 0;
    int64_t mediation_cost_unit = 0;
    int64_t court_cost_unit = 0;
    int64_t admin_cost_unit = 0;
    int64_t final_budget_unit = 0;

    int64_t residual() const {
        return (initial_budget_unit + fee_income_unit) -
               (survey_cost_unit + mediation_cost_unit + court_cost_unit + admin_cost_unit + final_budget_unit);
    }

    int64_t deficit_unit() const {
        return final_budget_unit < 0 ? -final_budget_unit : 0;
    }
};

void init_budget_ledger(BudgetLedger& bl, int64_t initial_budget);
void apply_tick_budget_flows(
    BudgetLedger& bl,
    int64_t fee_income,
    int64_t survey_cost,
    int64_t mediation_cost,
    int64_t court_cost,
    int64_t admin_cost);

}  // namespace catasto
