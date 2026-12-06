package stats

import (
	"math"

	"github.com/Orls967/100QB/go/day018b_kimjang_go/internal/model"
	"github.com/Orls967/100QB/go/day018b_kimjang_go/internal/stock"
)

// PolicyCRNSummary holds CRN summary statistics for one policy (POL_0..POL_8).
type PolicyCRNSummary struct {
	PolicyID          int     `json:"policy_id"`
	PolicyName        string  `json:"policy_name"`
	N                 int     `json:"n"`
	MeanServedMeals   float64 `json:"mean_served_meals"`
	MeanUnmetMeals    float64 `json:"mean_unmet_meals"`
	MeanSpoiledFood   float64 `json:"mean_spoiled_food"`
	MeanHandlingCost  float64 `json:"mean_handling_cost"`
	MeanLogisticsCost float64 `json:"mean_logistics_cost"`
	MeanMatchRatio    float64 `json:"mean_need_match_ratio"`
	MeanLostOffers    float64 `json:"mean_lost_donation_offers"`
	MeanDeliveryWait  float64 `json:"mean_delivery_wait_tick"`
	SESpoiledFood     float64 `json:"se_spoiled_food"`
	CI95Low           float64 `json:"ci95_low_spoiled_food"`
	CI95High          float64 `json:"ci95_high_spoiled_food"`
	TStatVsControl    float64 `json:"t_stat_vs_control"`
	CohensD           float64 `json:"cohens_d_vs_control"`
	Vacuous           bool    `json:"vacuous"`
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

// InteractionEval records the POL_1 x POL_2 redundancy/synergy interaction.
type InteractionEval struct {
	Name           string  `json:"name"`
	POL1Effect     float64 `json:"pol1_spoil_diff"`
	POL2Effect     float64 `json:"pol2_spoil_diff"`
	POL8Effect     float64 `json:"pol8_combo_spoil_diff"`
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

var policyNames = [stock.NumPolicies]string{
	"POL_0_Control",
	"POL_1_FEFORotation",
	"POL_2_ColdStorageExpand",
	"POL_3_DonationMatching",
	"POL_4_WeekendHolidayPacks",
	"POL_5_RouteConsolidation",
	"POL_6_ForecastProcurement",
	"POL_7_CommunityFridges",
	"POL_8_ComboRotationCold",
}

// ComputePolicyCRN computes CRN summaries across all 9 policies.
func ComputePolicyCRN(results []model.ScenarioResult) ([]PolicyCRNSummary, []string) {
	nPol := stock.NumPolicies
	counts := make([]int, nPol)
	sumServed := make([]float64, nPol)
	sumUnmet := make([]float64, nPol)
	sumSpoil := make([]float64, nPol)
	sumHand := make([]float64, nPol)
	sumLog := make([]float64, nPol)
	sumMatch := make([]float64, nPol)
	sumLostOff := make([]float64, nPol)
	sumWait := make([]float64, nPol)

	for i := range results {
		p := results[i].Policy
		counts[p]++
		sumServed[p] += float64(results[i].ServedMealUnit)
		sumUnmet[p] += float64(results[i].UnmetMealDemandUnit)
		sumSpoil[p] += float64(results[i].SpoiledFoodUnit)
		sumHand[p] += float64(results[i].HandlingCostCreditUnit)
		sumLog[p] += float64(results[i].LogisticsCostCreditUnit)
		sumMatch[p] += results[i].NeedMatchRatio
		sumLostOff[p] += float64(results[i].LostDonationOfferUnit)
		sumWait[p] += results[i].DeliveryWaitTick
	}

	diffSum := make([]float64, nPol)
	diffSq := make([]float64, nPol)
	diffN := make([]int, nPol)

	for i := 0; i+nPol <= len(results); i += nPol {
		ctrl := float64(results[i].SpoiledFoodUnit)
		for p := 0; p < nPol; p++ {
			d := float64(results[i+p].SpoiledFoodUnit) - ctrl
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
		meanSpoil := sumSpoil[p] / n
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
			PolicyID:          p,
			PolicyName:        policyNames[p],
			N:                 counts[p],
			MeanServedMeals:   sumServed[p] / n,
			MeanUnmetMeals:    sumUnmet[p] / n,
			MeanSpoiledFood:   meanSpoil,
			MeanHandlingCost:  sumHand[p] / n,
			MeanLogisticsCost: sumLog[p] / n,
			MeanMatchRatio:    sumMatch[p] / n,
			MeanLostOffers:    sumLostOff[p] / n,
			MeanDeliveryWait:  sumWait[p] / n,
			SESpoiledFood:     se,
			CI95Low:           meanSpoil - 1.96*se,
			CI95High:          meanSpoil + 1.96*se,
			TStatVsControl:    tStat,
			CohensD:           cohensD,
			Vacuous:           vac,
		}
	}
	return out, vacFlags
}

// EvaluateHypotheses evaluates H1, H2, H3 and POL_1 x POL_2 interaction.
func EvaluateHypotheses(results []model.ScenarioResult) ([]HypothesisEval, InteractionEval) {
	// H1: On D1, POL_1 reduces spoiled_food_unit >= 5% and increases handling_cost_credit_unit >= 3% vs POL_0
	var d1CtrlSpoil, d1Pol1Spoil, d1CtrlHand, d1Pol1Hand float64
	var d1N int
	// H2: POL_3 increases need_match_ratio >= 5% and increases lost_donation_offer_unit >= 3% vs POL_0
	var ctrlMatch, pol3Match, ctrlLostOff, pol3LostOff float64
	var h2N int
	// H3: POL_5 reduces logistics_cost_credit_unit >= 5% and increases delivery_wait_tick >= 3% vs POL_0
	var ctrlLog, pol5Log, ctrlWait, pol5Wait float64
	var h3N int

	// Interaction POL_1 x POL_2 (POL_8 vs POL_1 + POL_2)
	var pol0Spoil, pol1Spoil, pol2Spoil, pol8Spoil float64
	var intN int

	for i := range results {
		r := &results[i]
		if r.Disruption == int(stock.D1ColdChainFailure) {
			if r.Policy == int(stock.POL0Control) {
				d1CtrlSpoil += float64(r.SpoiledFoodUnit)
				d1CtrlHand += float64(r.HandlingCostCreditUnit)
				d1N++
			} else if r.Policy == int(stock.POL1FEFORotation) {
				d1Pol1Spoil += float64(r.SpoiledFoodUnit)
				d1Pol1Hand += float64(r.HandlingCostCreditUnit)
			}
		}
		if r.Policy == int(stock.POL0Control) {
			ctrlMatch += r.NeedMatchRatio
			ctrlLostOff += float64(r.LostDonationOfferUnit)
			ctrlLog += float64(r.LogisticsCostCreditUnit)
			ctrlWait += r.DeliveryWaitTick
			pol0Spoil += float64(r.SpoiledFoodUnit)
			h2N++
			h3N++
			intN++
		} else if r.Policy == int(stock.POL3DonationMatching) {
			pol3Match += r.NeedMatchRatio
			pol3LostOff += float64(r.LostDonationOfferUnit)
		} else if r.Policy == int(stock.POL5RouteConsolidation) {
			pol5Log += float64(r.LogisticsCostCreditUnit)
			pol5Wait += r.DeliveryWaitTick
		} else if r.Policy == int(stock.POL1FEFORotation) {
			pol1Spoil += float64(r.SpoiledFoodUnit)
		} else if r.Policy == int(stock.POL2ColdStorageExpand) {
			pol2Spoil += float64(r.SpoiledFoodUnit)
		} else if r.Policy == int(stock.POL8ComboRotationCold) {
			pol8Spoil += float64(r.SpoiledFoodUnit)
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

	h1SpoilPct := pctChange(d1Pol1Spoil, d1CtrlSpoil)
	h1HandPct := pctChange(d1Pol1Hand, d1CtrlHand)
	h1Pass := d1N > 0 && h1SpoilPct <= -5.0 && h1HandPct >= 3.0

	h2MatchPct := pctChange(pol3Match, ctrlMatch)
	h2LostPct := pctChange(pol3LostOff, ctrlLostOff)
	h2Pass := h2N > 0 && h2MatchPct >= 5.0 && h2LostPct >= 3.0

	h3LogPct := pctChange(pol5Log, ctrlLog)
	h3WaitPct := pctChange(pol5Wait, ctrlWait)
	h3Pass := h3N > 0 && h3LogPct <= -5.0 && h3WaitPct >= 3.0

	hyps := []HypothesisEval{
		{
			ID:          "H1_POL1_RotationHandling",
			Description: "On D1, POL_1 reduces spoiled_food_unit >= 5% and increases handling_cost_credit_unit >= 3%",
			Passed:      h1Pass,
			MetricA:     h1SpoilPct,
			MetricB:     h1HandPct,
			Falsifier:   "spoiled_food_pct > -5.0 or handling_cost_pct < 3.0",
		},
		{
			ID:          "H2_POL3_MatchingLoss",
			Description: "POL_3 increases need_match_ratio >= 5% and increases lost_donation_offer_unit >= 3%",
			Passed:      h2Pass,
			MetricA:     h2MatchPct,
			MetricB:     h2LostPct,
			Falsifier:   "need_match_pct < 5.0 or lost_offer_pct < 3.0",
		},
		{
			ID:          "H3_POL5_RouteConsolidation",
			Description: "POL_5 reduces logistics_cost_credit_unit >= 5% and increases delivery_wait_tick >= 3%",
			Passed:      h3Pass,
			MetricA:     h3LogPct,
			MetricB:     h3WaitPct,
			Falsifier:   "logistics_cost_pct > -5.0 or delivery_wait_pct < 3.0",
		},
	}

	if intN == 0 {
		intN = 1
	}
	e1 := (pol1Spoil - pol0Spoil) / float64(intN)
	e2 := (pol2Spoil - pol0Spoil) / float64(intN)
	e8 := (pol8Spoil - pol0Spoil) / float64(intN)
	inter := InteractionEval{
		Name:           "POL_1_x_POL_2_Substitutability",
		POL1Effect:     e1,
		POL2Effect:     e2,
		POL8Effect:     e8,
		ExpectedAdd:    e1 + e2,
		InteractionGap: e8 - (e1 + e2),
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
		if r.ServedMealUnit != r0.ServedMealUnit {
			same[0] = false
		}
		if r.UnmetMealDemandUnit != r0.UnmetMealDemandUnit {
			same[1] = false
		}
		if r.SpoiledFoodUnit != r0.SpoiledFoodUnit {
			same[2] = false
		}
		if r.DistributedFoodUnit != r0.DistributedFoodUnit {
			same[3] = false
		}
		if r.HandlingCostCreditUnit != r0.HandlingCostCreditUnit {
			same[4] = false
		}
		if r.LogisticsCostCreditUnit != r0.LogisticsCostCreditUnit {
			same[5] = false
		}
		if r.NeedMatchRatio != r0.NeedMatchRatio {
			same[6] = false
		}
		if r.LostDonationOfferUnit != r0.LostDonationOfferUnit {
			same[7] = false
		}
		if r.DeliveryWaitTick != r0.DeliveryWaitTick {
			same[8] = false
		}
		if r.EquityGapRatio != r0.EquityGapRatio {
			same[9] = false
		}
		if r.ColdStorageUtilizationRatio != r0.ColdStorageUtilizationRatio {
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
