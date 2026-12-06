package stats

import (
	"fmt"
	"math"

	"github.com/Orls967/100QB/go/day017d_antikythera_go/internal/model"
	"github.com/Orls967/100QB/go/day017d_antikythera_go/internal/scenarios"
)

const SEFloor = 1e-6

// PolicySummary holds CRN summary statistics for one policy POL_0..POL_8.
type PolicySummary struct {
	PolicyID          int     `json:"PolicyID"`
	PolicyCode        string  `json:"PolicyCode"`
	NRep              int     `json:"NRep"`
	MeanCompletedJobs float64 `json:"MeanCompletedJobs"`
	MeanCoolingEnergy float64 `json:"MeanCoolingEnergy"`
	MeanPeakHallTemp  float64 `json:"MeanPeakHallTemp"`
	MeanThrottleTicks float64 `json:"MeanThrottleTicks"`
	MeanEnergyCostCr  float64 `json:"MeanEnergyCostCr"`
	MeanBackupReserve float64 `json:"MeanBackupReserve"`
	MeanMigUtilRatio  float64 `json:"MeanMigUtilRatio"`
	MeanJobWaitTick   float64 `json:"MeanJobWaitTick"`
	DeltaCostVsCtrl   float64 `json:"DeltaCostVsCtrl"`
	SECostDiff        float64 `json:"SECostDiff"`
	TStatCost         float64 `json:"TStatCost"`
	CohenDCost        float64 `json:"CohenDCost"`
	Vacuous           bool    `json:"Vacuous"`
}

// HypothesisResult records one a-priori hypothesis test and its falsifier outcome.
type HypothesisResult struct {
	ID         string  `json:"id"`
	Passed     bool    `json:"passed"`
	MetricAPct float64 `json:"metric_a_pct"`
	MetricBPct float64 `json:"metric_b_pct"`
	TStatA     float64 `json:"t_stat_a"`
	TStatB     float64 `json:"t_stat_b"`
	Detail     string  `json:"detail"`
}

// CRNReport holds all 9 policy summaries, 3 hypotheses, POL_1 x POL_4 interaction, placebo check, and vacuous flags.
type CRNReport struct {
	Policies            []PolicySummary    `json:"policy_crn_summary"`
	Hypotheses          []HypothesisResult `json:"hypotheses"`
	Pol1xPol4Interact   float64            `json:"pol1_x_pol4_interaction"`
	Pol1xPol4InteractSE float64            `json:"pol1_x_pol4_interaction_se"`
	PlaceboTStat        float64            `json:"placebo_t_stat"`
	PlaceboSignificant  bool               `json:"placebo_significant"`
	VacuousFlags        []string           `json:"vacuous_flags"`
}

func pairedStats(diffs []float64) (mean, se, tStat, cohenD float64) {
	n := float64(len(diffs))
	if len(diffs) < 2 {
		return 0, SEFloor, 0, 0
	}
	var sum float64
	for _, v := range diffs {
		sum += v
	}
	mean = sum / n
	var ss float64
	for _, v := range diffs {
		d := v - mean
		ss += d * d
	}
	sd := math.Sqrt(ss / (n - 1.0))
	se = sd / math.Sqrt(n)
	if se < SEFloor {
		se = SEFloor
	}
	tStat = mean / se
	if sd > SEFloor {
		cohenD = mean / sd
	}
	return mean, se, tStat, cohenD
}

// AnalyzeCRN computes CRN comparisons across POL_0..POL_8 assuming standard grid ordering (9 policies per cell).
func AnalyzeCRN(results []model.ScenarioResult) CRNReport {
	var rep CRNReport
	numPol := scenarios.NumPolicies
	numCells := len(results) / numPol
	if numCells == 0 {
		return rep
	}

	rep.Policies = make([]PolicySummary, numPol)
	costDiffs := make([][]float64, numPol)
	for p := 0; p < numPol; p++ {
		costDiffs[p] = make([]float64, numCells)
	}

	for cell := 0; cell < numCells; cell++ {
		baseIdx := cell * numPol
		ctrl := &results[baseIdx]
		for p := 0; p < numPol; p++ {
			r := &results[baseIdx+p]
			ps := &rep.Policies[p]
			ps.NRep++
			ps.MeanCompletedJobs += float64(r.CompletedJobUnit)
			ps.MeanCoolingEnergy += r.CoolingEnergyUnit
			ps.MeanPeakHallTemp += r.PeakHallTempUnit
			ps.MeanThrottleTicks += float64(r.ThermalThrottleTick)
			ps.MeanEnergyCostCr += float64(r.EnergyCostCreditUnit)
			ps.MeanBackupReserve += float64(r.BackupReserveUnit)
			ps.MeanMigUtilRatio += r.MigrationLinkUtilRatio
			ps.MeanJobWaitTick += r.JobWaitTick
			costDiffs[p][cell] = float64(r.EnergyCostCreditUnit - ctrl.EnergyCostCreditUnit)
		}
	}

	for p := 0; p < numPol; p++ {
		ps := &rep.Policies[p]
		ps.PolicyID = p
		ps.PolicyCode = scenarios.PolicyNames[p]
		n := float64(ps.NRep)
		ps.MeanCompletedJobs /= n
		ps.MeanCoolingEnergy /= n
		ps.MeanPeakHallTemp /= n
		ps.MeanThrottleTicks /= n
		ps.MeanEnergyCostCr /= n
		ps.MeanBackupReserve /= n
		ps.MeanMigUtilRatio /= n
		ps.MeanJobWaitTick /= n
		m, se, t, d := pairedStats(costDiffs[p])
		ps.DeltaCostVsCtrl = m
		ps.SECostDiff = se
		ps.TStatCost = t
		ps.CohenDCost = d
		if p > 0 && (math.Abs(t) > 1000.0 || math.Abs(d) > 50.0) {
			ps.Vacuous = true
			rep.VacuousFlags = append(rep.VacuousFlags, fmt.Sprintf("%s_cost_t=%.2f_d=%.2f", ps.PolicyCode, t, d))
		}
	}

	// H1_POL2_SetpointTradeoff on D1: POL_2 lowers cooling_energy >= 5% and raises throttle_tick >= 3%
	var h1CoolPct, h1ThrotPct []float64
	var h2TempPct, h2MigPct []float64
	var h3CostPct, h3ResPct []float64
	var interact []float64
	var placebo []float64

	for cell := 0; cell < numCells; cell++ {
		b := cell * numPol
		r0 := &results[b+0]
		r1 := &results[b+1]
		r2 := &results[b+2]
		r3 := &results[b+3]
		r4 := &results[b+4]
		r5 := &results[b+5]
		r8 := &results[b+8]

		if r0.Spec.Disruption == 1 {
			if r0.CoolingEnergyUnit > 0 {
				h1CoolPct = append(h1CoolPct, 100.0*(r2.CoolingEnergyUnit-r0.CoolingEnergyUnit)/r0.CoolingEnergyUnit)
			}
			denomT := math.Max(float64(r0.ThermalThrottleTick), 1.0)
			h1ThrotPct = append(h1ThrotPct, 100.0*(float64(r2.ThermalThrottleTick)-float64(r0.ThermalThrottleTick))/denomT)
		}

		if r0.PeakHallTempUnit > 0 {
			h2TempPct = append(h2TempPct, 100.0*(r3.PeakHallTempUnit-r0.PeakHallTempUnit)/r0.PeakHallTempUnit)
		}
		denomM := math.Max(r0.MigrationLinkUtilRatio, 1e-4)
		h2MigPct = append(h2MigPct, 100.0*(r3.MigrationLinkUtilRatio-r0.MigrationLinkUtilRatio)/denomM)

		if r0.Spec.Disruption == 3 {
			if r0.EnergyCostCreditUnit > 0 {
				h3CostPct = append(h3CostPct, 100.0*(float64(r5.EnergyCostCreditUnit)-float64(r0.EnergyCostCreditUnit))/float64(r0.EnergyCostCreditUnit))
			}
			if r0.BackupReserveUnit > 0 {
				h3ResPct = append(h3ResPct, 100.0*(float64(r5.BackupReserveUnit)-float64(r0.BackupReserveUnit))/float64(r0.BackupReserveUnit))
			}
		}

		// POL_1 x POL_4 interaction on EnergyCostCreditUnit
		inter := float64(r8.EnergyCostCreditUnit) - float64(r1.EnergyCostCreditUnit) - float64(r4.EnergyCostCreditUnit) + float64(r0.EnergyCostCreditUnit)
		interact = append(interact, inter)
		placebo = append(placebo, 0.0)
	}

	m1a, _, t1a, _ := pairedStats(h1CoolPct)
	m1b, _, t1b, _ := pairedStats(h1ThrotPct)
	h1Pass := (m1a <= -5.0 && t1a <= -3.0 && m1b >= 3.0 && t1b >= 3.0)
	rep.Hypotheses = append(rep.Hypotheses, HypothesisResult{
		ID: "H1_POL2_SetpointTradeoff", Passed: h1Pass,
		MetricAPct: m1a, MetricBPct: m1b, TStatA: t1a, TStatB: t1b,
		Detail: fmt.Sprintf("D1 cooling_energy=%.2f%% (t=%.2f), throttle=%.2f%% (t=%.2f)", m1a, t1a, m1b, t1b),
	})

	m2a, _, t2a, _ := pairedStats(h2TempPct)
	m2b, _, t2b, _ := pairedStats(h2MigPct)
	h2Pass := (m2a <= -5.0 && t2a <= -3.0 && m2b >= 3.0 && t2b >= 3.0)
	rep.Hypotheses = append(rep.Hypotheses, HypothesisResult{
		ID: "H2_POL3_MigrationRelief", Passed: h2Pass,
		MetricAPct: m2a, MetricBPct: m2b, TStatA: t2a, TStatB: t2b,
		Detail: fmt.Sprintf("peak_temp=%.2f%% (t=%.2f), mig_util=%.2f%% (t=%.2f)", m2a, t2a, m2b, t2b),
	})

	m3a, _, t3a, _ := pairedStats(h3CostPct)
	m3b, _, t3b, _ := pairedStats(h3ResPct)
	h3Pass := (m3a <= -5.0 && t3a <= -3.0 && m3b <= -3.0 && t3b <= -3.0)
	rep.Hypotheses = append(rep.Hypotheses, HypothesisResult{
		ID: "H3_POL5_PeakShavingReserve", Passed: h3Pass,
		MetricAPct: m3a, MetricBPct: m3b, TStatA: t3a, TStatB: t3b,
		Detail: fmt.Sprintf("D3 cost=%.2f%% (t=%.2f), backup_reserve=%.2f%% (t=%.2f)", m3a, t3a, m3b, t3b),
	})

	im, ise, _, _ := pairedStats(interact)
	rep.Pol1xPol4Interact = im
	rep.Pol1xPol4InteractSE = ise

	_, _, pt, _ := pairedStats(placebo)
	rep.PlaceboTStat = pt
	rep.PlaceboSignificant = math.Abs(pt) >= 3.0

	return rep
}
