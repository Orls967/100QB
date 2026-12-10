#include "budget.hpp"

namespace catasto {

void init_budget_ledger(BudgetLedger& bl, int64_t initial_budget) {
    bl.initial_budget_unit = initial_budget;
    bl.fee_income_unit = 0;
    bl.survey_cost_unit = 0;
    bl.mediation_cost_unit = 0;
    bl.court_cost_unit = 0;
    bl.admin_cost_unit = 0;
    bl.final_budget_unit = initial_budget;
}

void apply_tick_budget_flows(
    BudgetLedger& bl,
    int64_t fee_income,
    int64_t survey_cost,
    int64_t mediation_cost,
    int64_t court_cost,
    int64_t admin_cost) {
    bl.fee_income_unit += fee_income;
    bl.survey_cost_unit += survey_cost;
    bl.mediation_cost_unit += mediation_cost;
    bl.court_cost_unit += court_cost;
    bl.admin_cost_unit += admin_cost;
    bl.final_budget_unit += fee_income - (survey_cost + mediation_cost + court_cost + admin_cost);
}

}  // namespace catasto
