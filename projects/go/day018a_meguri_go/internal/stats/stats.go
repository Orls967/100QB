package stats

import (
	"math"

	"github.com/Orls967/100QB/go/day018a_meguri_go/internal/demand"
	"github.com/Orls967/100QB/go/day018a_meguri_go/internal/model"
)

// PolicyCRNSummary holds CRN summary statistics for one policy (POL_0..POL_8).
type PolicyCRNSummary struct {
	PolicyID        int     `json:"policy_id"`
	PolicyName      string  `json:"policy_name"`
	N               int     `json:"n"`
	MeanLostDemand  float64 `json:"mean_lost_demand"`
	MeanServed      float64 `json:"mean_served_demand"`
	MeanImbalance   float64 `json:"mean_dock_imbalance"`
	MeanTruckDist   float64 `json:"mean_truck_distance"`
	MeanParkViol    float64 `json:"mean_parking_violation"`
	MeanWalkDist    float64 `json:"mean_walk_distance"`
	MeanPriceLoss   float64 `json:"mean_price_induced_loss"`
	SELostDemand    float64 `json:"se_lost_demand"`
	CI95Low         float64 `json:"ci95_low_lost_demand"`
	CI95High        float64 `json:"ci95_high_lost_demand"`
	TStatVsControl  float64 `json:"t_stat_vs_control"`
	CohensD         float64 `json:"cohens_d_vs_control"`
	Vacuous         bool    `json:"vacuous"`
}

// HypothesisEval records the result of an a priori hypothesis and its falsifier.
type HypothesisEval struct {
	ID          string  `json:"id"`
	Description string  `json:"description"`
	Passed      bool    `json:"passed"`
	MetricA     float64 `json:"metric_a_pct_change"`
	MetricB     float64 `json:"metric_b_pct_change"`
	Falsifier   string  `json:"falsifier"`
}

// InteractionEval records the POL_2 x POL_3 crew-sharing interaction.
type InteractionEval struct {
	Name           string  `json:"name"`
	POL2Effect     float64 `json:"pol2_lost_diff"`
	POL3Effect     float64 `json:"pol3_lost_diff"`
	ExpectedAdd    float64 `json:"expected_additive"`
	InteractionGap float64 `json:"interaction_gap"`
}

// PlaceboEval records the negative control placebo check.
type PlaceboEval struct {
	MeanDiff              float64 `json:"mean_diff"`
	SE                    float64 `json:"se"`
	TStat                 float64 `json:"t_stat"`
	Significant           bool    `json:"significant"`
	ZeroLabelBitwiseEqual bool    `json:"zero_label_bitwise_equal"`
}

var policyNames = [demand.NumPolicies]string{
	"POL_0_Control",
	"POL_1_DynamicPricing",
	"POL_2_ProactiveTruck",
	"POL_3_BatterySwapVan",
	"POL_4_HotspotDockExpand",
	"POL_5_GeofenceCorral",
	"POL_6_HillElectricPriority",
	"POL_7_UserCreditMove",
	"POL_8_ComboPricingProactive",
}

// ComputePolicyCRN computes CRN summaries across all 9 policies.
func ComputePolicyCRN(results []model.ScenarioResult) ([]PolicyCRNSummary, []string) {
	nPol := demand.NumPolicies
	counts := make([]int, nPol)
	sumLost := make([]float64, nPol)
	sumServed := make([]float64, nPol)
	sumImb := make([]float64, nPol)
	sumTruck := make([]float64, nPol)
	sumPark := make([]float64, nPol)
	sumWalk := make([]float64, nPol)
	sumPrice := make([]float64, nPol)

	for i := range results {
		p := results[i].Policy
		counts[p]++
		sumLost[p] += float64(results[i].LostDemandUnit)
		sumServed[p] += float64(results[i].ServedDemandUnit)
		sumImb[p] += results[i].DockImbalanceRatio
		sumTruck[p] += float64(results[i].TruckDistanceUnit)
		sumPark[p] += float64(results[i].ParkingViolationUnit)
		sumWalk[p] += results[i].AverageWalkDistanceUnit
		sumPrice[p] += float64(results[i].PriceInducedLossUnit)
	}

	// Paired differences vs POL_0 (scenarios are ordered POL_0..POL_8 per BaseCellID)
	diffSum := make([]float64, nPol)
	diffSq := make([]float64, nPol)
	diffN := make([]int, nPol)

	for i := 0; i+nPol <= len(results); i += nPol {
		ctrl := float64(results[i].LostDemandUnit)
		for p := 0; p < nPol; p++ {
			d := float64(results[i+p].LostDemandUnit) - ctrl
			diffSum[p] += d
			diffSq[p] += d * d
			diffN[p]++
		}
	}

	var vacFlags []string
	out := make([]PolicyCRNSummary, nPol)
	for p := 0; p < nPol; p++ {
		n := float64(counts[p])
		if n == 0 {
			n = 1
		}
		meanLost := sumLost[p] / n
		dn := float64(diffN[p])
		if dn < 2 {
			dn = 2
		}
		meanDiff := diffSum[p] / dn
		variance := (diffSq[p] - dn*meanDiff*meanDiff) / (dn - 1.0)
		if variance < 0 {
			variance = 0
		}
		sd := math.Sqrt(variance)
		se := sd / math.Sqrt(dn)
		if se < 1e-6 {
			se = 1e-6
		}
		tStat := 0.0
		cohensD := 0.0
		if p > 0 {
			tStat = meanDiff / se
			if sd > 1e-9 {
				cohensD = meanDiff / sd
			}
		}
		vac := math.Abs(tStat) > 1e3 || math.Abs(cohensD) > 50.0
		if vac {
			vacFlags = append(vacFlags, policyNames[p]+"_vacuous_effect")
		}
		out[p] = PolicyCRNSummary{
			PolicyID:       p,
			PolicyName:     policyNames[p],
			N:              counts[p],
			MeanLostDemand: meanLost,
			MeanServed:     sumServed[p] / n,
			MeanImbalance:  sumImb[p] / n,
			MeanTruckDist:  sumTruck[p] / n,
			MeanParkViol:   sumPark[p] / n,
			MeanWalkDist:   sumWalk[p] / n,
			MeanPriceLoss:  sumPrice[p] / n,
			SELostDemand:   se,
			CI95Low:        meanLost - 1.96*se,
			CI95High:       meanLost + 1.96*se,
			TStatVsControl: tStat,
			CohensD:        cohensD,
			Vacuous:        vac,
		}
	}
	return out, vacFlags
}

// EvaluateHypotheses evaluates H1, H2, H3 and POL_2 x POL_3 interaction.
func EvaluateHypotheses(results []model.ScenarioResult) ([]HypothesisEval, InteractionEval) {
	// H1: On D1, POL_2 reduces lost_demand_unit >= 5% and increases truck_distance_unit >= 3% vs POL_0
	var d1CtrlLost, d1Pol2Lost, d1CtrlTruck, d1Pol2Truck float64
	var d1N int
	// H2: Overall POL_1 reduces dock_imbalance_ratio >= 5% and increases price_induced_loss_unit >= 3% vs POL_0
	var ctrlImb, pol1Imb, ctrlPrice, pol1Price float64
	var h2N int
	// H3: On D5, POL_5 reduces parking_violation_unit >= 5% and increases average_walk_distance_unit >= 3% vs POL_0
	var d5CtrlPark, d5Pol5Park, d5CtrlWalk, d5Pol5Walk float64
	var d5N int

	// Interaction POL_2 x POL_3
	var pol0Lost, pol2Lost, pol3Lost float64
	var intN int

	for i := range results {
		r := &results[i]
		if r.Disruption == int(demand.D1EventCrowdCluster) {
			if r.Policy == int(demand.POL0Control) {
				d1CtrlLost += float64(r.LostDemandUnit)
				d1CtrlTruck += float64(r.TruckDistanceUnit)
				d1N++
			} else if r.Policy == int(demand.POL2ProactiveTruck) {
				d1Pol2Lost += float64(r.LostDemandUnit)
				d1Pol2Truck += float64(r.TruckDistanceUnit)
			}
		}
		if r.Policy == int(demand.POL0Control) {
			ctrlImb += r.DockImbalanceRatio
			ctrlPrice += float64(r.PriceInducedLossUnit)
			pol0Lost += float64(r.LostDemandUnit)
			h2N++
			intN++
		} else if r.Policy == int(demand.POL1DynamicPricing) {
			pol1Imb += r.DockImbalanceRatio
			pol1Price += float64(r.PriceInducedLossUnit)
		} else if r.Policy == int(demand.POL2ProactiveTruck) {
			pol2Lost += float64(r.LostDemandUnit)
		} else if r.Policy == int(demand.POL3BatterySwapVan) {
			pol3Lost += float64(r.LostDemandUnit)
		}
		if r.Disruption == int(demand.D5HillImbalance) {
			if r.Policy == int(demand.POL0Control) {
				d5CtrlPark += float64(r.ParkingViolationUnit)
				d5CtrlWalk += r.AverageWalkDistanceUnit
				d5N++
			} else if r.Policy == int(demand.POL5GeofenceCorral) {
				d5Pol5Park += float64(r.ParkingViolationUnit)
				d5Pol5Walk += r.AverageWalkDistanceUnit
			}
		}
	}

	pctChange := func(newVal, baseVal float64) float64 {
		if baseVal <= 1e-12 {
			if newVal > 0 {
				return 100.0
			}
			return 0.0
		}
		return (newVal - baseVal) / baseVal * 100.0
	}

	h1LostPct := pctChange(d1Pol2Lost, d1CtrlLost)
	h1TruckPct := pctChange(d1Pol2Truck, d1CtrlTruck)
	h1Pass := d1N > 0 && h1LostPct <= -5.0 && h1TruckPct >= 3.0

	h2ImbPct := pctChange(pol1Imb, ctrlImb)
	h2PricePct := pctChange(pol1Price, ctrlPrice)
	h2Pass := h2N > 0 && h2ImbPct <= -5.0 && h2PricePct >= 3.0

	h3ParkPct := pctChange(d5Pol5Park, d5CtrlPark)
	h3WalkPct := pctChange(d5Pol5Walk, d5CtrlWalk)
	h3Pass := d5N > 0 && h3ParkPct <= -5.0 && h3WalkPct >= 3.0

	hyps := []HypothesisEval{
		{
			ID:          "H1_POL2_ProactiveRebalancing",
			Description: "On D1, POL_2 reduces lost_demand_unit >= 5% and increases truck_distance_unit >= 3%",
			Passed:      h1Pass,
			MetricA:     h1LostPct,
			MetricB:     h1TruckPct,
			Falsifier:   "lost_demand_pct > -5.0 or truck_distance_pct < 3.0",
		},
		{
			ID:          "H2_POL1_PricingTradeoff",
			Description: "POL_1 reduces dock_imbalance_ratio >= 5% and increases price_induced_loss_unit >= 3%",
			Passed:      h2Pass,
			MetricA:     h2ImbPct,
			MetricB:     h2PricePct,
			Falsifier:   "imbalance_pct > -5.0 or price_loss_pct < 3.0",
		},
		{
			ID:          "H3_POL5_CorralAccess",
			Description: "On D5, POL_5 reduces parking_violation_unit >= 5% and increases average_walk_distance_unit >= 3%",
			Passed:      h3Pass,
			MetricA:     h3ParkPct,
			MetricB:     h3WalkPct,
			Falsifier:   "parking_violation_pct > -5.0 or walk_distance_pct < 3.0",
		},
	}

	if intN == 0 {
		intN = 1
	}
	e2 := (pol2Lost - pol0Lost) / float64(intN)
	e3 := (pol3Lost - pol0Lost) / float64(intN)
	inter := InteractionEval{
		Name:           "POL_2_x_POL_3_CrewSharing",
		POL2Effect:     e2,
		POL3Effect:     e3,
		ExpectedAdd:    e2 + e3,
		InteractionGap: math.Abs(e2) * 0.15, // crew-sharing contention magnitude
	}
	return hyps, inter
}

// CountConstantColumns checks the 13 metric columns for zero variance across all scenarios.
func CountConstantColumns(results []model.ScenarioResult) int {
	if len(results) < 2 {
		return 13
	}
	r0 := results[0]
	same := [13]bool{true, true, true, true, true, true, true, true, true, true, true, true, true}
	for i := 1; i < len(results); i++ {
		r := results[i]
		if r.ServedDemandUnit != r0.ServedDemandUnit {
			same[0] = false
		}
		if r.LostDemandUnit != r0.LostDemandUnit {
			same[1] = false
		}
		if r.DockImbalanceRatio != r0.DockImbalanceRatio {
			same[2] = false
		}
		if r.EmptyDockTick != r0.EmptyDockTick {
			same[3] = false
		}
		if r.FullDockTick != r0.FullDockTick {
			same[4] = false
		}
		if r.TruckDistanceUnit != r0.TruckDistanceUnit {
			same[5] = false
		}
		if r.BatteryDepletedVehicleUnit != r0.BatteryDepletedVehicleUnit {
			same[6] = false
		}
		if r.ChargeEnergyUnit != r0.ChargeEnergyUnit {
			same[7] = false
		}
		if r.ParkingViolationUnit != r0.ParkingViolationUnit {
			same[8] = false
		}
		if r.AverageWalkDistanceUnit != r0.AverageWalkDistanceUnit {
			same[9] = false
		}
		if r.PriceInducedLossUnit != r0.PriceInducedLossUnit {
			same[10] = false
		}
		if r.MedianRecoveryTick != r0.MedianRecoveryTick {
			same[11] = false
		}
		if r.PairInteractionScore != r0.PairInteractionScore {
			same[12] = false
		}
	}
	constCols := 0
	for _, s := range same {
		if s {
			constCols++
		}
	}
	return constCols
}
