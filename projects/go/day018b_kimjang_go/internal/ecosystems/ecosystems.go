package ecosystems

import (
	"fmt"
	"math"

	"github.com/Orls967/100QB/go/day018b_kimjang_go/internal/registry"
	"github.com/Orls967/100QB/go/day018b_kimjang_go/internal/stock"
)

// EcoProfile defines domain-specific synthetic parameters and process curves for each of the 30 ecosystems.
type EcoProfile struct {
	ID                  int
	Name                string
	AllergenFilterRate  float64
	WasteDiversionRate  float64
	ColdDecayExponent   float64
	VolunteerEfficiency float64
	CalendarStrictness  float64
	SpoilageSensitivity float64
	DonorElasticity     float64
	TargetFulfillment   float64
	FixtureInitialStock int
	FixtureExpectedMin  float64
}

// EcoBenchmarkResult stores the computed control benchmark score for an ecosystem.
type EcoBenchmarkResult struct {
	EcoID           int     `json:"eco_id"`
	Name            string  `json:"name"`
	ControlScore    float64 `json:"control_score"`
	SpoilageIndex   float64 `json:"spoilage_index"`
	FulfillmentRate float64 `json:"fulfillment_rate"`
	FixtureValid    bool    `json:"fixture_valid"`
}

// EcoDomainDefinition holds explicit S20 synthetic domain metadata for each of the 30 ecosystems.
type EcoDomainDefinition struct {
	ID                  int
	Name                string
	Objective           string
	PrimaryMetric       string
	ProcessRule         string
	DemandDist          string
	DonationDist        string
	ShelfLifeDist       string
	UtilDist            string
	FoodTypeDist        string
	AllergenFilterRate  float64
	WasteDiversionRate  float64
	ColdDecayExponent   float64
	VolunteerEfficiency float64
	CalendarStrictness  float64
	DonorElasticity     float64
	FixtureInitialStock int
	FixtureExpectedMin  float64
}

// DomainCatalog defines explicit synthetic parameters for all 30 S20 ecosystems.
var DomainCatalog = [registry.NumEcosystems]EcoDomainDefinition{
	{
		ID:                  0,
		Name:                "SchoolKitchens",
		Objective:           "Serve daily school meal demand with minimal spoilage",
		PrimaryMetric:       "school_meal_fulfillment_ratio",
		ProcessRule:         "RULE_KIMJANG_00_SCHOOL",
		DemandDist:          "Poisson(weekday_school_lambda)",
		DonationDist:        "LogNormal(kitchen_intake)",
		ShelfLifeDist:       "Weibull(1.8, 14.0)",
		UtilDist:            "Beta(2.6, 2.2)",
		FoodTypeDist:        "Categorical(produce, dairy, protein, dry)",
		AllergenFilterRate:  0.045,
		WasteDiversionRate:  0.18,
		ColdDecayExponent:   1.12,
		VolunteerEfficiency: 0.84,
		CalendarStrictness:  0.88,
		DonorElasticity:     0.42,
		FixtureInitialStock: 24,
		FixtureExpectedMin:  120.0,
	},
	{
		ID:                  1,
		Name:                "FoodBanks",
		Objective:           "Aggregate regional donations and buffer cold storage",
		PrimaryMetric:       "hub_throughput_efficiency",
		ProcessRule:         "RULE_KIMJANG_01_HUB",
		DemandDist:          "Poisson(hub_dispatch_lambda)",
		DonationDist:        "ZeroInflatedPoisson_LogNormal",
		ShelfLifeDist:       "Weibull(1.8, 28.0)",
		UtilDist:            "Beta(2.8, 2.0)",
		FoodTypeDist:        "Categorical(produce, dairy, protein, dry)",
		AllergenFilterRate:  0.025,
		WasteDiversionRate:  0.24,
		ColdDecayExponent:   1.08,
		VolunteerEfficiency: 0.88,
		CalendarStrictness:  0.76,
		DonorElasticity:     0.58,
		FixtureInitialStock: 36,
		FixtureExpectedMin:  128.0,
	},
	{
		ID:                  2,
		Name:                "MarketSurplus",
		Objective:           "Rescue short-shelf-life retail market surplus before expiry",
		PrimaryMetric:       "surplus_rescue_rate",
		ProcessRule:         "RULE_KIMJANG_02_SURPLUS",
		DemandDist:          "Poisson(pickup_window_lambda)",
		DonationDist:        "ZeroInflatedPoisson(0.65, 13.5)",
		ShelfLifeDist:       "Weibull(1.8, 10.0)",
		UtilDist:            "Beta(2.2, 2.6)",
		FoodTypeDist:        "Categorical(produce, dairy, protein, dry)",
		AllergenFilterRate:  0.020,
		WasteDiversionRate:  0.30,
		ColdDecayExponent:   1.28,
		VolunteerEfficiency: 0.78,
		CalendarStrictness:  0.62,
		DonorElasticity:     0.72,
		FixtureInitialStock: 20,
		FixtureExpectedMin:  130.0,
	},
	{
		ID:                  3,
		Name:                "Pantries",
		Objective:           "Distribute balanced food parcels to community households",
		PrimaryMetric:       "pantry_equity_fulfillment",
		ProcessRule:         "RULE_KIMJANG_03_PANTRY",
		DemandDist:          "Poisson(pantry_walkin_lambda)",
		DonationDist:        "LogNormal(parcel_mass)",
		ShelfLifeDist:       "Weibull(1.8, 16.0)",
		UtilDist:            "Beta(2.5, 2.3)",
		FoodTypeDist:        "Categorical(produce, dairy, protein, dry)",
		AllergenFilterRate:  0.035,
		WasteDiversionRate:  0.20,
		ColdDecayExponent:   1.16,
		VolunteerEfficiency: 0.81,
		CalendarStrictness:  0.70,
		DonorElasticity:     0.49,
		FixtureInitialStock: 26,
		FixtureExpectedMin:  135.0,
	},
	{
		ID:                  4,
		Name:                "ColdStorageRooms",
		Objective:           "Maintain chilled reserve capacity and prevent thermal overflow",
		PrimaryMetric:       "cold_storage_utilization_ratio",
		ProcessRule:         "RULE_KIMJANG_04_COLD",
		DemandDist:          "Poisson(transfer_out_lambda)",
		DonationDist:        "LogNormal(bulk_chill_mass)",
		ShelfLifeDist:       "Weibull(1.8, 38.0)",
		UtilDist:            "Beta(3.0, 1.9)",
		FoodTypeDist:        "Categorical(produce, dairy, protein, dry)",
		AllergenFilterRate:  0.015,
		WasteDiversionRate:  0.16,
		ColdDecayExponent:   1.04,
		VolunteerEfficiency: 0.86,
		CalendarStrictness:  0.80,
		DonorElasticity:     0.45,
		FixtureInitialStock: 40,
		FixtureExpectedMin:  140.0,
	},
	{
		ID:                  5,
		Name:                "DryGoodsStores",
		Objective:           "Buffer shelf-stable staples against donation droughts",
		PrimaryMetric:       "dry_staple_buffer_days",
		ProcessRule:         "RULE_KIMJANG_05_DRY",
		DemandDist:          "Poisson(staple_draw_lambda)",
		DonationDist:        "Poisson(steady_canned_lambda)",
		ShelfLifeDist:       "Weibull(2.2, 65.0)",
		UtilDist:            "Beta(2.9, 2.0)",
		FoodTypeDist:        "Categorical(dry_dominant)",
		AllergenFilterRate:  0.018,
		WasteDiversionRate:  0.10,
		ColdDecayExponent:   1.01,
		VolunteerEfficiency: 0.89,
		CalendarStrictness:  0.65,
		DonorElasticity:     0.40,
		FixtureInitialStock: 44,
		FixtureExpectedMin:  145.0,
	},
	{
		ID:                  6,
		Name:                "ProduceCrates",
		Objective:           "Accelerate fresh produce turnover before rapid spoilage",
		PrimaryMetric:       "produce_spoilage_fraction",
		ProcessRule:         "RULE_KIMJANG_06_PRODUCE",
		DemandDist:          "Poisson(fresh_crate_lambda)",
		DonationDist:        "LogNormal(crate_weight)",
		ShelfLifeDist:       "Weibull(1.6, 9.0)",
		UtilDist:            "Beta(2.1, 2.7)",
		FoodTypeDist:        "Categorical(produce_dominant)",
		AllergenFilterRate:  0.010,
		WasteDiversionRate:  0.34,
		ColdDecayExponent:   1.36,
		VolunteerEfficiency: 0.79,
		CalendarStrictness:  0.82,
		DonorElasticity:     0.66,
		FixtureInitialStock: 18,
		FixtureExpectedMin:  148.0,
	},
	{
		ID:                  7,
		Name:                "DonorNetworks",
		Objective:           "Coordinate multi-tier donor commitments and intake timing",
		PrimaryMetric:       "donor_pledge_conversion_ratio",
		ProcessRule:         "RULE_KIMJANG_07_DONOR",
		DemandDist:          "Poisson(intake_slot_lambda)",
		DonationDist:        "Poisson_LogNormal(network)",
		ShelfLifeDist:       "Weibull(1.8, 15.0)",
		UtilDist:            "Beta(2.4, 2.4)",
		FoodTypeDist:        "Categorical(produce, dairy, protein, dry)",
		AllergenFilterRate:  0.022,
		WasteDiversionRate:  0.22,
		ColdDecayExponent:   1.18,
		VolunteerEfficiency: 0.83,
		CalendarStrictness:  0.74,
		DonorElasticity:     0.75,
		FixtureInitialStock: 22,
		FixtureExpectedMin:  152.0,
	},
	{
		ID:                  8,
		Name:                "GroceryPartners",
		Objective:           "Streamline near-expiry grocery markdown transfers",
		PrimaryMetric:       "grocery_rescue_yield",
		ProcessRule:         "RULE_KIMJANG_08_GROCERY",
		DemandDist:          "Poisson(daily_pickup_lambda)",
		DonationDist:        "ZeroInflatedPoisson(0.55, 11.0)",
		ShelfLifeDist:       "Weibull(1.7, 12.0)",
		UtilDist:            "Beta(2.3, 2.5)",
		FoodTypeDist:        "Categorical(produce, dairy, protein, dry)",
		AllergenFilterRate:  0.030,
		WasteDiversionRate:  0.28,
		ColdDecayExponent:   1.24,
		VolunteerEfficiency: 0.80,
		CalendarStrictness:  0.68,
		DonorElasticity:     0.70,
		FixtureInitialStock: 24,
		FixtureExpectedMin:  156.0,
	},
	{
		ID:                  9,
		Name:                "FarmGleaners",
		Objective:           "Harvest seasonal farm surplus with variable lot sizes",
		PrimaryMetric:       "gleaned_harvest_utilization",
		ProcessRule:         "RULE_KIMJANG_09_GLEAN",
		DemandDist:          "Poisson(seasonal_lot_lambda)",
		DonationDist:        "LogNormal(harvest_mass)",
		ShelfLifeDist:       "Weibull(1.6, 11.0)",
		UtilDist:            "Beta(2.2, 2.5)",
		FoodTypeDist:        "Categorical(produce_dominant)",
		AllergenFilterRate:  0.012,
		WasteDiversionRate:  0.32,
		ColdDecayExponent:   1.30,
		VolunteerEfficiency: 0.74,
		CalendarStrictness:  0.60,
		DonorElasticity:     0.68,
		FixtureInitialStock: 20,
		FixtureExpectedMin:  160.0,
	},
	{
		ID:                  10,
		Name:                "DeliveryRoutes",
		Objective:           "Balance van route consolidation against delivery wait ticks",
		PrimaryMetric:       "route_wait_cost_ratio",
		ProcessRule:         "RULE_KIMJANG_10_ROUTE",
		DemandDist:          "Poisson(route_stop_lambda)",
		DonationDist:        "LogNormal(manifest_load)",
		ShelfLifeDist:       "Weibull(1.8, 18.0)",
		UtilDist:            "Beta(2.7, 2.1)",
		FoodTypeDist:        "Categorical(mixed_load)",
		AllergenFilterRate:  0.020,
		WasteDiversionRate:  0.15,
		ColdDecayExponent:   1.15,
		VolunteerEfficiency: 0.85,
		CalendarStrictness:  0.84,
		DonorElasticity:     0.44,
		FixtureInitialStock: 28,
		FixtureExpectedMin:  165.0,
	},
	{
		ID:                  11,
		Name:                "VolunteerShifts",
		Objective:           "Match volunteer shift capacity to packing and delivery peaks",
		PrimaryMetric:       "shift_coverage_ratio",
		ProcessRule:         "RULE_KIMJANG_11_VOLUNTEER",
		DemandDist:          "Poisson(shift_task_lambda)",
		DonationDist:        "LogNormal(intake_volume)",
		ShelfLifeDist:       "Weibull(1.8, 18.0)",
		UtilDist:            "Beta(2.5, 2.3)",
		FoodTypeDist:        "Categorical(mixed_load)",
		AllergenFilterRate:  0.025,
		WasteDiversionRate:  0.19,
		ColdDecayExponent:   1.14,
		VolunteerEfficiency: 0.90,
		CalendarStrictness:  0.79,
		DonorElasticity:     0.46,
		FixtureInitialStock: 24,
		FixtureExpectedMin:  170.0,
	},
	{
		ID:                  12,
		Name:                "NutritionistDesks",
		Objective:           "Enforce balanced macro-group meal composition",
		PrimaryMetric:       "nutritional_balance_index",
		ProcessRule:         "RULE_KIMJANG_12_NUTRITION",
		DemandDist:          "Poisson(menu_slot_lambda)",
		DonationDist:        "LogNormal(portion_mass)",
		ShelfLifeDist:       "Weibull(1.9, 24.0)",
		UtilDist:            "Beta(2.8, 2.1)",
		FoodTypeDist:        "Categorical(balanced_four)",
		AllergenFilterRate:  0.055,
		WasteDiversionRate:  0.14,
		ColdDecayExponent:   1.10,
		VolunteerEfficiency: 0.82,
		CalendarStrictness:  0.85,
		DonorElasticity:     0.41,
		FixtureInitialStock: 26,
		FixtureExpectedMin:  175.0,
	},
	{
		ID:                  13,
		Name:                "MenuPlanners",
		Objective:           "Align school and pantry menus with incoming near-expiry stock",
		PrimaryMetric:       "menu_adaptation_rate",
		ProcessRule:         "RULE_KIMJANG_13_MENU",
		DemandDist:          "Poisson(planned_meal_lambda)",
		DonationDist:        "LogNormal(ingredient_lot)",
		ShelfLifeDist:       "Weibull(1.9, 22.0)",
		UtilDist:            "Beta(2.6, 2.2)",
		FoodTypeDist:        "Categorical(balanced_four)",
		AllergenFilterRate:  0.050,
		WasteDiversionRate:  0.21,
		ColdDecayExponent:   1.12,
		VolunteerEfficiency: 0.83,
		CalendarStrictness:  0.86,
		DonorElasticity:     0.43,
		FixtureInitialStock: 25,
		FixtureExpectedMin:  180.0,
	},
	{
		ID:                  14,
		Name:                "AllergenControls",
		Objective:           "Screen donated lots for strict allergen compliance",
		PrimaryMetric:       "allergen_clearance_rate",
		ProcessRule:         "RULE_KIMJANG_14_ALLERGEN",
		DemandDist:          "Poisson(screened_lot_lambda)",
		DonationDist:        "LogNormal(batch_size)",
		ShelfLifeDist:       "Weibull(1.9, 26.0)",
		UtilDist:            "Beta(2.7, 2.2)",
		FoodTypeDist:        "Categorical(allergen_tagged)",
		AllergenFilterRate:  0.085,
		WasteDiversionRate:  0.12,
		ColdDecayExponent:   1.09,
		VolunteerEfficiency: 0.80,
		CalendarStrictness:  0.92,
		DonorElasticity:     0.38,
		FixtureInitialStock: 22,
		FixtureExpectedMin:  185.0,
	},
	{
		ID:                  15,
		Name:                "StudentRegistries",
		Objective:           "Track eligible student meal counts across school calendars",
		PrimaryMetric:       "student_meal_coverage",
		ProcessRule:         "RULE_KIMJANG_15_STUDENT",
		DemandDist:          "Poisson(enrolled_student_lambda)",
		DonationDist:        "LogNormal(school_alloc)",
		ShelfLifeDist:       "Weibull(1.8, 20.0)",
		UtilDist:            "Beta(2.6, 2.1)",
		FoodTypeDist:        "Categorical(school_tray)",
		AllergenFilterRate:  0.048,
		WasteDiversionRate:  0.16,
		ColdDecayExponent:   1.14,
		VolunteerEfficiency: 0.85,
		CalendarStrictness:  0.90,
		DonorElasticity:     0.40,
		FixtureInitialStock: 30,
		FixtureExpectedMin:  190.0,
	},
	{
		ID:                  16,
		Name:                "WeekendPackPrograms",
		Objective:           "Bridge weekend school meal gaps without depleting weekday stock",
		PrimaryMetric:       "weekend_pack_fulfillment",
		ProcessRule:         "RULE_KIMJANG_16_WEEKEND",
		DemandDist:          "Poisson(weekend_pack_lambda)",
		DonationDist:        "LogNormal(pack_weight)",
		ShelfLifeDist:       "Weibull(1.8, 16.0)",
		UtilDist:            "Beta(2.5, 2.4)",
		FoodTypeDist:        "Categorical(portable_pack)",
		AllergenFilterRate:  0.040,
		WasteDiversionRate:  0.17,
		ColdDecayExponent:   1.18,
		VolunteerEfficiency: 0.82,
		CalendarStrictness:  0.84,
		DonorElasticity:     0.47,
		FixtureInitialStock: 24,
		FixtureExpectedMin:  195.0,
	},
	{
		ID:                  17,
		Name:                "HolidayGapMeals",
		Objective:           "Absorb seasonal holiday demand surges when school kitchens close",
		PrimaryMetric:       "holiday_surge_coverage",
		ProcessRule:         "RULE_KIMJANG_17_HOLIDAY",
		DemandDist:          "Poisson(holiday_surge_lambda)",
		DonationDist:        "LogNormal(reserve_draw)",
		ShelfLifeDist:       "Weibull(1.8, 16.0)",
		UtilDist:            "Beta(2.4, 2.5)",
		FoodTypeDist:        "Categorical(family_box)",
		AllergenFilterRate:  0.036,
		WasteDiversionRate:  0.18,
		ColdDecayExponent:   1.19,
		VolunteerEfficiency: 0.79,
		CalendarStrictness:  0.78,
		DonorElasticity:     0.50,
		FixtureInitialStock: 26,
		FixtureExpectedMin:  200.0,
	},
	{
		ID:                  18,
		Name:                "FoodSafetyInspectors",
		Objective:           "Enforce cold-chain temperature thresholds and recall isolation",
		PrimaryMetric:       "safety_compliance_rate",
		ProcessRule:         "RULE_KIMJANG_18_SAFETY",
		DemandDist:          "Poisson(inspection_lot_lambda)",
		DonationDist:        "LogNormal(audit_sample)",
		ShelfLifeDist:       "Weibull(2.0, 25.0)",
		UtilDist:            "Beta(2.8, 2.0)",
		FoodTypeDist:        "Categorical(inspected_all)",
		AllergenFilterRate:  0.060,
		WasteDiversionRate:  0.22,
		ColdDecayExponent:   1.06,
		VolunteerEfficiency: 0.87,
		CalendarStrictness:  0.94,
		DonorElasticity:     0.36,
		FixtureInitialStock: 22,
		FixtureExpectedMin:  205.0,
	},
	{
		ID:                  19,
		Name:                "ExpiryAuditors",
		Objective:           "Flag near-expiry batches for FEFO priority redistribution",
		PrimaryMetric:       "fefo_audit_detection_rate",
		ProcessRule:         "RULE_KIMJANG_19_EXPIRY",
		DemandDist:          "Poisson(audit_scan_lambda)",
		DonationDist:        "LogNormal(batch_age)",
		ShelfLifeDist:       "Weibull(1.9, 22.0)",
		UtilDist:            "Beta(2.7, 2.1)",
		FoodTypeDist:        "Categorical(perishable_tier)",
		AllergenFilterRate:  0.025,
		WasteDiversionRate:  0.29,
		ColdDecayExponent:   1.11,
		VolunteerEfficiency: 0.86,
		CalendarStrictness:  0.89,
		DonorElasticity:     0.42,
		FixtureInitialStock: 24,
		FixtureExpectedMin:  210.0,
	},
	{
		ID:                  20,
		Name:                "RefrigeratedVans",
		Objective:           "Maintain chilled transit integrity across multi-stop routes",
		PrimaryMetric:       "chilled_transit_utilization",
		ProcessRule:         "RULE_KIMJANG_20_VAN",
		DemandDist:          "Poisson(van_dispatch_lambda)",
		DonationDist:        "LogNormal(pallet_mass)",
		ShelfLifeDist:       "Weibull(1.9, 20.0)",
		UtilDist:            "Beta(2.8, 2.0)",
		FoodTypeDist:        "Categorical(chilled_cargo)",
		AllergenFilterRate:  0.018,
		WasteDiversionRate:  0.15,
		ColdDecayExponent:   1.07,
		VolunteerEfficiency: 0.85,
		CalendarStrictness:  0.83,
		DonorElasticity:     0.45,
		FixtureInitialStock: 28,
		FixtureExpectedMin:  215.0,
	},
	{
		ID:                  21,
		Name:                "PackingLines",
		Objective:           "Assemble standardized meal kits within volunteer shift windows",
		PrimaryMetric:       "packing_line_throughput",
		ProcessRule:         "RULE_KIMJANG_21_PACKING",
		DemandDist:          "Poisson(kit_order_lambda)",
		DonationDist:        "LogNormal(bulk_input)",
		ShelfLifeDist:       "Weibull(1.8, 18.0)",
		UtilDist:            "Beta(2.6, 2.2)",
		FoodTypeDist:        "Categorical(kit_components)",
		AllergenFilterRate:  0.042,
		WasteDiversionRate:  0.20,
		ColdDecayExponent:   1.13,
		VolunteerEfficiency: 0.88,
		CalendarStrictness:  0.81,
		DonorElasticity:     0.48,
		FixtureInitialStock: 30,
		FixtureExpectedMin:  220.0,
	},
	{
		ID:                  22,
		Name:                "CommunityFridges",
		Objective:           "Expand 24/7 neighborhood access with decentralized quality trade-offs",
		PrimaryMetric:       "community_fridge_turnover",
		ProcessRule:         "RULE_KIMJANG_22_FRIDGE",
		DemandDist:          "Poisson(neighborhood_draw_lambda)",
		DonationDist:        "LogNormal(local_drop)",
		ShelfLifeDist:       "Weibull(1.6, 12.0)",
		UtilDist:            "Beta(2.2, 2.6)",
		FoodTypeDist:        "Categorical(ready_to_eat)",
		AllergenFilterRate:  0.015,
		WasteDiversionRate:  0.25,
		ColdDecayExponent:   1.32,
		VolunteerEfficiency: 0.72,
		CalendarStrictness:  0.50,
		DonorElasticity:     0.62,
		FixtureInitialStock: 18,
		FixtureExpectedMin:  225.0,
	},
	{
		ID:                  23,
		Name:                "CashDonationFunds",
		Objective:           "Convert monetary gifts into targeted procurement credits",
		PrimaryMetric:       "cash_to_meal_leverage",
		ProcessRule:         "RULE_KIMJANG_23_CASH",
		DemandDist:          "Poisson(grant_draw_lambda)",
		DonationDist:        "LogNormal(cash_gift_credit)",
		ShelfLifeDist:       "Weibull(2.0, 30.0)",
		UtilDist:            "Beta(2.9, 1.9)",
		FoodTypeDist:        "Categorical(credit_backed)",
		AllergenFilterRate:  0.020,
		WasteDiversionRate:  0.10,
		ColdDecayExponent:   1.05,
		VolunteerEfficiency: 0.91,
		CalendarStrictness:  0.75,
		DonorElasticity:     0.78,
		FixtureInitialStock: 32,
		FixtureExpectedMin:  230.0,
	},
	{
		ID:                  24,
		Name:                "ProcurementDesks",
		Objective:           "Execute forecast-driven staple purchases within budget caps",
		PrimaryMetric:       "procurement_budget_efficiency",
		ProcessRule:         "RULE_KIMJANG_24_PROCURE",
		DemandDist:          "Poisson(order_cycle_lambda)",
		DonationDist:        "LogNormal(vendor_lot)",
		ShelfLifeDist:       "Weibull(2.0, 28.0)",
		UtilDist:            "Beta(2.8, 2.1)",
		FoodTypeDist:        "Categorical(procured_mix)",
		AllergenFilterRate:  0.032,
		WasteDiversionRate:  0.13,
		ColdDecayExponent:   1.08,
		VolunteerEfficiency: 0.87,
		CalendarStrictness:  0.85,
		DonorElasticity:     0.39,
		FixtureInitialStock: 34,
		FixtureExpectedMin:  235.0,
	},
	{
		ID:                  25,
		Name:                "SurplusBrokers",
		Objective:           "Match irregular wholesale surpluses to regional food bank capacity",
		PrimaryMetric:       "broker_match_efficiency",
		ProcessRule:         "RULE_KIMJANG_25_BROKER",
		DemandDist:          "Poisson(broker_lot_lambda)",
		DonationDist:        "ZeroInflatedPoisson(0.60, 12.0)",
		ShelfLifeDist:       "Weibull(1.7, 14.0)",
		UtilDist:            "Beta(2.4, 2.4)",
		FoodTypeDist:        "Categorical(wholesale_mix)",
		AllergenFilterRate:  0.028,
		WasteDiversionRate:  0.26,
		ColdDecayExponent:   1.20,
		VolunteerEfficiency: 0.81,
		CalendarStrictness:  0.72,
		DonorElasticity:     0.74,
		FixtureInitialStock: 24,
		FixtureExpectedMin:  240.0,
	},
	{
		ID:                  26,
		Name:                "DistributionCalendars",
		Objective:           "Synchronize pickup windows across kitchens, pantries, and vans",
		PrimaryMetric:       "calendar_window_adherence",
		ProcessRule:         "RULE_KIMJANG_26_CALENDAR",
		DemandDist:          "Poisson(window_slot_lambda)",
		DonationDist:        "LogNormal(scheduled_drop)",
		ShelfLifeDist:       "Weibull(1.8, 22.0)",
		UtilDist:            "Beta(2.7, 2.1)",
		FoodTypeDist:        "Categorical(scheduled_mix)",
		AllergenFilterRate:  0.024,
		WasteDiversionRate:  0.16,
		ColdDecayExponent:   1.12,
		VolunteerEfficiency: 0.86,
		CalendarStrictness:  0.95,
		DonorElasticity:     0.44,
		FixtureInitialStock: 26,
		FixtureExpectedMin:  245.0,
	},
	{
		ID:                  27,
		Name:                "DemandForecasters",
		Objective:           "Predict regional meal demand while bounding forecast-miss overbuy",
		PrimaryMetric:       "forecast_error_spoilage_impact",
		ProcessRule:         "RULE_KIMJANG_27_FORECAST",
		DemandDist:          "Poisson(forecast_horizon_lambda)",
		DonationDist:        "LogNormal(safety_stock)",
		ShelfLifeDist:       "Weibull(1.9, 24.0)",
		UtilDist:            "Beta(2.6, 2.2)",
		FoodTypeDist:        "Categorical(forecast_mix)",
		AllergenFilterRate:  0.022,
		WasteDiversionRate:  0.15,
		ColdDecayExponent:   1.10,
		VolunteerEfficiency: 0.88,
		CalendarStrictness:  0.87,
		DonorElasticity:     0.41,
		FixtureInitialStock: 28,
		FixtureExpectedMin:  250.0,
	},
	{
		ID:                  28,
		Name:                "WasteDiversionBins",
		Objective:           "Divert spoiled or recalled food units out of edible inventory",
		PrimaryMetric:       "waste_diversion_ratio",
		ProcessRule:         "RULE_KIMJANG_28_WASTE",
		DemandDist:          "Poisson(spoilage_stream_lambda)",
		DonationDist:        "LogNormal(compost_mass)",
		ShelfLifeDist:       "Weibull(1.5, 8.0)",
		UtilDist:            "Beta(2.0, 2.8)",
		FoodTypeDist:        "Categorical(expired_tier)",
		AllergenFilterRate:  0.010,
		WasteDiversionRate:  0.45,
		ColdDecayExponent:   1.40,
		VolunteerEfficiency: 0.77,
		CalendarStrictness:  0.66,
		DonorElasticity:     0.35,
		FixtureInitialStock: 16,
		FixtureExpectedMin:  255.0,
	},
	{
		ID:                  29,
		Name:                "PartnerCoordinators",
		Objective:           "Maintain cross-ecosystem SLA equity and inter-cluster handoffs",
		PrimaryMetric:       "federation_equity_score",
		ProcessRule:         "RULE_KIMJANG_29_PARTNER",
		DemandDist:          "Poisson(handoff_lambda)",
		DonationDist:        "LogNormal(partner_transfer)",
		ShelfLifeDist:       "Weibull(1.8, 22.0)",
		UtilDist:            "Beta(2.7, 2.2)",
		FoodTypeDist:        "Categorical(federated_mix)",
		AllergenFilterRate:  0.030,
		WasteDiversionRate:  0.20,
		ColdDecayExponent:   1.14,
		VolunteerEfficiency: 0.85,
		CalendarStrictness:  0.84,
		DonorElasticity:     0.52,
		FixtureInitialStock: 28,
		FixtureExpectedMin:  260.0,
	},
}

// BuildProfiles returns distinct domain parameterizations for all 30 S20 ecosystems.
func BuildProfiles(reg *registry.Registry) [registry.NumEcosystems]EcoProfile {
	var out [registry.NumEcosystems]EcoProfile
	for e := 0; e < registry.NumEcosystems; e++ {
		def := &DomainCatalog[e]
		spec := &reg.Ecosystems[e]
		catFactor := 0.85 + float64(spec.Category)*0.08
		out[e] = EcoProfile{
			ID:                  e,
			Name:                def.Name,
			AllergenFilterRate:  def.AllergenFilterRate,
			WasteDiversionRate:  def.WasteDiversionRate,
			ColdDecayExponent:   def.ColdDecayExponent,
			VolunteerEfficiency: def.VolunteerEfficiency,
			CalendarStrictness:  def.CalendarStrictness,
			SpoilageSensitivity: (1.0 / spec.BaseShelfLife) * catFactor * 12.0,
			DonorElasticity:     def.DonorElasticity,
			TargetFulfillment:   spec.TargetUtil,
			FixtureInitialStock: def.FixtureInitialStock,
			FixtureExpectedMin:  def.FixtureExpectedMin,
		}
	}
	return out
}

// EvaluateEcosystemBenchmarks computes substantive control benchmarks across all 30 ecosystems.
func EvaluateEcosystemBenchmarks(reg *registry.Registry) [registry.NumEcosystems]EcoBenchmarkResult {
	profiles := BuildProfiles(reg)
	var out [registry.NumEcosystems]EcoBenchmarkResult
	for e := 0; e < registry.NumEcosystems; e++ {
		p := &profiles[e]
		spec := &reg.Ecosystems[e]
		spoilIdx := p.SpoilageSensitivity * (1.0 - p.WasteDiversionRate*0.4)
		fulfill := math.Min(0.99, p.TargetFulfillment*(1.0-p.AllergenFilterRate*0.5)+p.VolunteerEfficiency*0.18)
		score := spec.ControlBenchmark + fulfill*25.0 - spoilIdx*4.2
		out[e] = EcoBenchmarkResult{
			EcoID:           e,
			Name:            spec.Name,
			ControlScore:    score,
			SpoilageIndex:   spoilIdx,
			FulfillmentRate: fulfill,
			FixtureValid:    score >= p.FixtureExpectedMin*0.8 && fulfill > 0 && spoilIdx > 0,
		}
	}
	return out
}

// VerifyEcosystemDistinctness checks that at least 20/30 ecosystems have distinct control benchmarks.
func VerifyEcosystemDistinctness(benchmarks []EcoBenchmarkResult) (int, error) {
	seen := make(map[string]struct{}, len(benchmarks))
	for _, b := range benchmarks {
		key := fmt.Sprintf("%.4f", b.ControlScore)
		seen[key] = struct{}{}
	}
	if len(seen) < 20 {
		return len(seen), fmt.Errorf("insufficient distinct ecosystem benchmarks: %d", len(seen))
	}
	return len(seen), nil
}

// VerifyAllEcosystemFixtures validates that every ecosystem in DomainCatalog aligns with Registry and passes its fixture.
func VerifyAllEcosystemFixtures(reg *registry.Registry) (int, error) {
	benches := EvaluateEcosystemBenchmarks(reg)
	passed := 0
	for e := 0; e < registry.NumEcosystems; e++ {
		if DomainCatalog[e].Name != reg.Ecosystems[e].Name {
			return passed, fmt.Errorf("ecosystem %d name mismatch: %s vs %s", e, DomainCatalog[e].Name, reg.Ecosystems[e].Name)
		}
		if !benches[e].FixtureValid {
			return passed, fmt.Errorf("ecosystem %d (%s) fixture invalid: score=%.2f", e, benches[e].Name, benches[e].ControlScore)
		}
		passed++
	}
	return passed, nil
}

// ComputeColdPenalty computes the non-linear spoilage multiplier for an ecosystem under a disruption.
func ComputeColdPenalty(p *EcoProfile, utilization float64, d stock.DisruptionProfile) float64 {
	over := math.Max(0.0, utilization-1.0)
	base := 1.0 + math.Pow(over, p.ColdDecayExponent)*0.45
	if d == stock.D1ColdChainFailure || d == stock.D9CompoundColdChainSurgeDrought {
		base *= 1.65
	}
	return base
}

// DisruptionSpec describes one of the 10 synthetic disruption profiles D0..D9.
type DisruptionSpec struct {
	ID              stock.DisruptionProfile
	Code            string
	StartTick       int
	DurationTicks   int
	AffectedCluster int
	DemandMult      float64
	DonationMult    float64
	ColdChainFail   bool
	TransportScale  float64
	VolunteerScale  float64
	ForecastBias    float64
	Description     string
}

// DisruptionCatalog defines all 10 disruption profiles D0..D9.
var DisruptionCatalog = [stock.NumDisruptions]DisruptionSpec{
	{
		ID:              stock.D0Nominal,
		Code:            "D0_Nominal",
		StartTick:       0,
		DurationTicks:   0,
		AffectedCluster: -1,
		DemandMult:      1.00,
		DonationMult:    1.00,
		ColdChainFail:   false,
		TransportScale:  1.00,
		VolunteerScale:  1.00,
		ForecastBias:    1.00,
		Description:     "Nominal baseline without additional disruptions",
	},
	{
		ID:              stock.D1ColdChainFailure,
		Code:            "D1_ColdChainFailure",
		StartTick:       180,
		DurationTicks:   30,
		AffectedCluster: 0,
		DemandMult:      1.00,
		DonationMult:    1.00,
		ColdChainFail:   true,
		TransportScale:  1.00,
		VolunteerScale:  1.00,
		ForecastBias:    1.00,
		Description:     "Cold-chain failure on storage cluster 0-1 for 30 ticks",
	},
	{
		ID:              stock.D2DonationDrought,
		Code:            "D2_DonationDrought",
		StartTick:       210,
		DurationTicks:   210,
		AffectedCluster: -1,
		DemandMult:      1.00,
		DonationMult:    0.35,
		ColdChainFail:   false,
		TransportScale:  1.00,
		VolunteerScale:  1.00,
		ForecastBias:    1.00,
		Description:     "Sharp donation drop across one full 210-tick cycle",
	},
	{
		ID:              stock.D3DemandSurge,
		Code:            "D3_DemandSurge",
		StartTick:       100,
		DurationTicks:   50,
		AffectedCluster: -1,
		DemandMult:      1.65,
		DonationMult:    1.00,
		ColdChainFail:   false,
		TransportScale:  1.00,
		VolunteerScale:  1.00,
		ForecastBias:    1.00,
		Description:     "School closure or holiday gap demand surge for 50 ticks",
	},
	{
		ID:              stock.D4SurplusGlut,
		Code:            "D4_SurplusGlut",
		StartTick:       120,
		DurationTicks:   30,
		AffectedCluster: -1,
		DemandMult:      1.00,
		DonationMult:    2.80,
		ColdChainFail:   false,
		TransportScale:  1.00,
		VolunteerScale:  1.00,
		ForecastBias:    1.00,
		Description:     "Simultaneous perishable market surplus glut",
	},
	{
		ID:              stock.D5TransportDisruption,
		Code:            "D5_TransportDisruption",
		StartTick:       200,
		DurationTicks:   40,
		AffectedCluster: -1,
		DemandMult:      1.00,
		DonationMult:    1.00,
		ColdChainFail:   false,
		TransportScale:  0.25,
		VolunteerScale:  1.00,
		ForecastBias:    1.00,
		Description:     "Delivery route disruption for 40 ticks",
	},
	{
		ID:              stock.D6VolunteerShortage,
		Code:            "D6_VolunteerShortage",
		StartTick:       210,
		DurationTicks:   210,
		AffectedCluster: -1,
		DemandMult:      1.00,
		DonationMult:    1.00,
		ColdChainFail:   false,
		TransportScale:  1.00,
		VolunteerScale:  0.50,
		ForecastBias:    1.00,
		Description:     "Volunteer shift availability drop across one cycle",
	},
	{
		ID:              stock.D7SupplierRecall,
		Code:            "D7_SupplierRecall",
		StartTick:       240,
		DurationTicks:   20,
		AffectedCluster: 2,
		DemandMult:      1.00,
		DonationMult:    1.00,
		ColdChainFail:   false,
		TransportScale:  1.00,
		VolunteerScale:  1.00,
		ForecastBias:    1.00,
		Description:     "Supplier batch recall withdrawing stock on cluster 2",
	},
	{
		ID:              stock.D8ForecastMiss,
		Code:            "D8_ForecastMiss",
		StartTick:       210,
		DurationTicks:   210,
		AffectedCluster: -1,
		DemandMult:      1.00,
		DonationMult:    1.00,
		ColdChainFail:   false,
		TransportScale:  1.00,
		VolunteerScale:  1.00,
		ForecastBias:    1.85,
		Description:     "Biased demand forecast across one cycle causing over-procurement",
	},
	{
		ID:              stock.D9CompoundColdChainSurgeDrought,
		Code:            "D9_CompoundColdChainSurgeDrought",
		StartTick:       300,
		DurationTicks:   40,
		AffectedCluster: 0,
		DemandMult:      1.55,
		DonationMult:    0.40,
		ColdChainFail:   true,
		TransportScale:  1.00,
		VolunteerScale:  1.00,
		ForecastBias:    1.00,
		Description:     "Compound cold-chain failure, demand surge, and donation drought",
	},
}

// PolicySpec describes one of the 9 synthetic policies POL_0..POL_8.
type PolicySpec struct {
	ID            stock.PolicyID
	Code          string
	Name          string
	PrimaryLever  string
	TradeoffRisk  string
	UpfrontCredit int64
}

// PolicyCatalog defines all 9 policies POL_0..POL_8.
var PolicyCatalog = [stock.NumPolicies]PolicySpec{
	{
		ID:            stock.POL0Control,
		Code:          "POL_0",
		Name:          "ControlBaseline",
		PrimaryLever:  "Baseline FIFO/mixed consumption and standard calendar",
		TradeoffRisk:  "Unmitigated spoilage and unmet holiday/drought gaps",
		UpfrontCredit: 0,
	},
	{
		ID:            stock.POL1FEFORotation,
		Code:          "POL_1",
		Name:          "FEFORotationAndEarlyRedistribution",
		PrimaryLever:  "First-expired-first-out rotation + early redistribution",
		TradeoffRisk:  "Increases handling_cost_credit_unit and extra transfers",
		UpfrontCredit: 0,
	},
	{
		ID:            stock.POL2ColdStorageExpand,
		Code:          "POL_2",
		Name:          "ColdStorageExpansion",
		PrimaryLever:  "Expands chilled storage capacity by 40%",
		TradeoffRisk:  "Consumes upfront budget credit and encourages buffer holding",
		UpfrontCredit: 8000,
	},
	{
		ID:            stock.POL3DonationMatching,
		Code:          "POL_3",
		Name:          "StrictDonationMatching",
		PrimaryLever:  "Matches donations to need by type, freshness, and location",
		TradeoffRisk:  "Slower intake screening increases lost_donation_offer_unit",
		UpfrontCredit: 0,
	},
	{
		ID:            stock.POL4WeekendHolidayPacks,
		Code:          "POL_4",
		Name:          "WeekendAndHolidayPacks",
		PrimaryLever:  "Covers weekend and holiday meal gaps",
		TradeoffRisk:  "Depletes stock earlier, raising weekday unmet demand",
		UpfrontCredit: 0,
	},
	{
		ID:            stock.POL5RouteConsolidation,
		Code:          "POL_5",
		Name:          "RouteConsolidation",
		PrimaryLever:  "Consolidates delivery routes into larger, less frequent batches",
		TradeoffRisk:  "Increases delivery_wait_tick and transit aging",
		UpfrontCredit: 0,
	},
	{
		ID:            stock.POL6ForecastProcurement,
		Code:          "POL_6",
		Name:          "ForecastDrivenProcurement",
		PrimaryLever:  "Proactively purchases staples from demand forecasts",
		TradeoffRisk:  "Over-purchases and spoils stock during D8_ForecastMiss",
		UpfrontCredit: 0,
	},
	{
		ID:            stock.POL7CommunityFridges,
		Code:          "POL_7",
		Name:          "LocalCommunityFridges",
		PrimaryLever:  "Expands decentralized neighborhood access",
		TradeoffRisk:  "Weaker local quality control raises spoilage rate",
		UpfrontCredit: 0,
	},
	{
		ID:            stock.POL8ComboRotationCold,
		Code:          "POL_8",
		Name:          "ComboRotationAndColdStorage",
		PrimaryLever:  "Combines POL_1 + POL_2 under shared budget moderation",
		TradeoffRisk:  "Partial substitutability / redundancy between FEFO and cold cap",
		UpfrontCredit: 5000,
	},
}

// VerifyCatalogCompleteness verifies that all 30 ecosystems, 10 disruptions, and 9 policies are registered.
func VerifyCatalogCompleteness() error {
	if len(DomainCatalog) != registry.NumEcosystems {
		return fmt.Errorf("expected %d ecosystems in DomainCatalog, got %d", registry.NumEcosystems, len(DomainCatalog))
	}
	if len(DisruptionCatalog) != stock.NumDisruptions {
		return fmt.Errorf("expected %d disruptions in DisruptionCatalog, got %d", stock.NumDisruptions, len(DisruptionCatalog))
	}
	if len(PolicyCatalog) != stock.NumPolicies {
		return fmt.Errorf("expected %d policies in PolicyCatalog, got %d", stock.NumPolicies, len(PolicyCatalog))
	}
	for i := range DomainCatalog {
		if DomainCatalog[i].ID != i {
			return fmt.Errorf("DomainCatalog ID mismatch at %d", i)
		}
	}
	for i := range DisruptionCatalog {
		if int(DisruptionCatalog[i].ID) != i {
			return fmt.Errorf("DisruptionCatalog ID mismatch at %d", i)
		}
	}
	for i := range PolicyCatalog {
		if int(PolicyCatalog[i].ID) != i {
			return fmt.Errorf("PolicyCatalog ID mismatch at %d", i)
		}
	}
	return nil
}

// NeedRegimeSpec describes one of the 9 need regimes NEED_0..NEED_8.
type NeedRegimeSpec struct {
	ID          int
	Code        string
	Name        string
	BaseLambda  float64
	PeakLambda  float64
	ClusterBias bool
	Description string
}

// NeedRegimeCatalog defines NEED_0..NEED_8.
var NeedRegimeCatalog = [9]NeedRegimeSpec{
	{ID: 0, Code: "NEED_0", Name: "LowStable", BaseLambda: 3.6, PeakLambda: 3.6, ClusterBias: false, Description: "Low steady baseline meal demand"},
	{ID: 1, Code: "NEED_1", Name: "HighStable", BaseLambda: 8.4, PeakLambda: 8.4, ClusterBias: false, Description: "High steady baseline meal demand"},
	{ID: 2, Code: "NEED_2", Name: "SchoolWeekdays", BaseLambda: 2.6, PeakLambda: 7.8, ClusterBias: false, Description: "Weekday school demand with weekend troughs"},
	{ID: 3, Code: "NEED_3", Name: "HolidaySurge", BaseLambda: 4.6, PeakLambda: 10.8, ClusterBias: false, Description: "Holiday gap surge late in cycle"},
	{ID: 4, Code: "NEED_4", Name: "RightTailSpike", BaseLambda: 4.8, PeakLambda: 11.2, ClusterBias: false, Description: "Periodic right-tail demand spikes"},
	{ID: 5, Code: "NEED_5", Name: "SchoolDominant", BaseLambda: 3.8, PeakLambda: 9.8, ClusterBias: false, Description: "Demand concentrated at SchoolKitchens and StudentRegistries"},
	{ID: 6, Code: "NEED_6", Name: "PantryDominant", BaseLambda: 3.9, PeakLambda: 9.6, ClusterBias: false, Description: "Demand concentrated at Pantries and CommunityFridges"},
	{ID: 7, Code: "NEED_7", Name: "DelayedPulse", BaseLambda: 3.5, PeakLambda: 9.2, ClusterBias: false, Description: "Mid-cycle delayed demand pulse"},
	{ID: 8, Code: "NEED_8", Name: "ClusterCorrelated", BaseLambda: 4.0, PeakLambda: 10.0, ClusterBias: true, Description: "Correlated sinusoidal demand on regional cluster 0-1"},
}

// DonationRegimeSpec describes one of the 5 donation regimes DON_0..DON_4.
type DonationRegimeSpec struct {
	ID           int
	Code         string
	Name         string
	Distribution string
	ZeroInflated bool
	Description  string
}

// DonationRegimeCatalog defines DON_0..DON_4.
var DonationRegimeCatalog = [5]DonationRegimeSpec{
	{ID: 0, Code: "DON_0", Name: "LowSteady", Distribution: "Poisson(3.0)*LogNormal", ZeroInflated: false, Description: "Low steady donation stream"},
	{ID: 1, Code: "DON_1", Name: "ModerateVar", Distribution: "Poisson(5.5)*LogNormal", ZeroInflated: false, Description: "Moderate donation stream with positive variance"},
	{ID: 2, Code: "DON_2", Name: "ZeroInflatedGlut", Distribution: "ZIP(0.65, 13.5)*LogNormal", ZeroInflated: true, Description: "Infrequent large market surplus gluts"},
	{ID: 3, Code: "DON_3", Name: "Seasonal", Distribution: "Poisson(4.5+3.2sin)*LogNormal", ZeroInflated: false, Description: "Seasonal harvest cycle"},
	{ID: 4, Code: "DON_4", Name: "ClusterCorrelated", Distribution: "AlternatingClusterPoisson", ZeroInflated: false, Description: "Supplier-cluster correlated donations"},
}

// RuleSpec describes one of the 6 operation rules RULE_0..RULE_5.
type RuleSpec struct {
	ID           int
	Code         string
	Name         string
	PriorityForm string
}

// RuleCatalog defines RULE_0..RULE_5.
var RuleCatalog = [6]RuleSpec{
	{ID: 0, Code: "RULE_0", Name: "FreshnessFirst", PriorityForm: "1.8*nearExpiry + 0.4*need"},
	{ID: 1, Code: "RULE_1", Name: "NeedFirst", PriorityForm: "need*(1 + needRatio)"},
	{ID: 2, Code: "RULE_2", Name: "CostFirst", PriorityForm: "need/(1 + 1.2*dist)"},
	{ID: 3, Code: "RULE_3", Name: "EquityFirst", PriorityForm: "25*equityDeficit + 0.5*need"},
	{ID: 4, Code: "RULE_4", Name: "SpoilageMinimizing", PriorityForm: "2.4*nearExpiry - 0.5*dist"},
	{ID: 5, Code: "RULE_5", Name: "AdaptiveCalendar", PriorityForm: "need*calMult + 0.7*nearExpiry"},
}

// VerifyNeedDonationRuleCatalogs verifies NEED_0..NEED_8, DON_0..DON_4, and RULE_0..RULE_5.
func VerifyNeedDonationRuleCatalogs() error {
	for i := range NeedRegimeCatalog {
		if NeedRegimeCatalog[i].ID != i {
			return fmt.Errorf("NeedRegimeCatalog ID mismatch at %d", i)
		}
	}
	for i := range DonationRegimeCatalog {
		if DonationRegimeCatalog[i].ID != i {
			return fmt.Errorf("DonationRegimeCatalog ID mismatch at %d", i)
		}
	}
	for i := range RuleCatalog {
		if RuleCatalog[i].ID != i {
			return fmt.Errorf("RuleCatalog ID mismatch at %d", i)
		}
	}
	return nil
}

// EcoMatrixCell summarizes one ecosystem's interaction capacity with another ecosystem.
type EcoMatrixCell struct {
	FromEco  int
	ToEco    int
	Relation registry.PairRelation
	Weight   float64
}

// BuildEcoInteractionSummary computes the 30x30 ecosystem-level interaction summary.
func BuildEcoInteractionSummary(reg *registry.Registry) []EcoMatrixCell {
	cells := make([]EcoMatrixCell, 0, registry.NumEcosystems*registry.NumEcosystems)
	profiles := BuildProfiles(reg)
	for a := 0; a < registry.NumEcosystems; a++ {
		for b := 0; b < registry.NumEcosystems; b++ {
			rel := reg.EcoGraph[a][b]
			w := 0.10
			switch rel {
			case registry.RelDonationMatch:
				w = 0.85 * profiles[a].DonorElasticity
			case registry.RelColdChainDependency:
				w = 0.90 / profiles[b].ColdDecayExponent
			case registry.RelCalendarWindow:
				w = 0.75 * profiles[a].CalendarStrictness
			case registry.RelSpoilageRisk:
				w = 0.65 * profiles[b].SpoilageSensitivity
			case registry.RelSharedRoute:
				w = 0.45 * profiles[a].VolunteerEfficiency
			}
			cells = append(cells, EcoMatrixCell{
				FromEco:  a,
				ToEco:    b,
				Relation: rel,
				Weight:   w,
			})
		}
	}
	return cells
}

// ComputeEcosystemReadiness returns readiness scores for all 30 ecosystems under capacity and disruption.
func ComputeEcosystemReadiness(reg *registry.Registry, capLvl stock.CapacityLevel, d stock.DisruptionProfile) [registry.NumEcosystems]float64 {
	profiles := BuildProfiles(reg)
	mult := stock.CapacityMultiplier(capLvl)
	var scores [registry.NumEcosystems]float64
	for e := 0; e < registry.NumEcosystems; e++ {
		p := &profiles[e]
		pen := ComputeColdPenalty(p, 1.15/mult, d)
		vol := p.VolunteerEfficiency
		if d == stock.D6VolunteerShortage {
			vol *= 0.65
		}
		cal := p.CalendarStrictness
		if d == stock.D5TransportDisruption {
			cal *= 0.70
		}
		scores[e] = (vol*40.0 + cal*35.0 + p.TargetFulfillment*25.0) / pen
	}
	return scores
}

// SummarizeAllDisruptions returns the count of disruptions affecting cold chain, supply, and demand.
func SummarizeAllDisruptions() (coldCount, supplyCount, demandCount int) {
	for _, d := range DisruptionCatalog {
		if d.ColdChainFail {
			coldCount++
		}
		if d.DonationMult != 1.0 {
			supplyCount++
		}
		if d.DemandMult != 1.0 {
			demandCount++
		}
	}
	return coldCount, supplyCount, demandCount
}

// VerifyPolicyTradeoffCatalog checks that all 9 policies have non-empty levers and trade-off risks.
func VerifyPolicyTradeoffCatalog() (int, error) {
	upfrontCount := 0
	for _, p := range PolicyCatalog {
		if p.Code == "" || p.PrimaryLever == "" || p.TradeoffRisk == "" {
			return 0, fmt.Errorf("incomplete policy catalog entry: %+v", p)
		}
		if p.UpfrontCredit > 0 {
			upfrontCount++
		}
	}
	if upfrontCount < 2 {
		return upfrontCount, fmt.Errorf("expected at least 2 policies with upfront credit, got %d", upfrontCount)
	}
	return upfrontCount, nil
}
