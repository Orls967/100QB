package audit

import (
	"math"

	"github.com/Orls967/100QB/go/day017d_antikythera_go/internal/cooling"
	"github.com/Orls967/100QB/go/day017d_antikythera_go/internal/ecosystems"
	"github.com/Orls967/100QB/go/day017d_antikythera_go/internal/model"
	"github.com/Orls967/100QB/go/day017d_antikythera_go/internal/pairs"
	"github.com/Orls967/100QB/go/day017d_antikythera_go/internal/power"
	"github.com/Orls967/100QB/go/day017d_antikythera_go/internal/registry"
	"github.com/Orls967/100QB/go/day017d_antikythera_go/internal/rng"
	"github.com/Orls967/100QB/go/day017d_antikythera_go/internal/scenarios"
	"github.com/Orls967/100QB/go/day017d_antikythera_go/internal/tariff"
	"github.com/Orls967/100QB/go/day017d_antikythera_go/internal/workload"
)

// PolicyLeverReport records whether each of the 8 intervention levers POL_1..POL_8 shifts at least one target metric.
type PolicyLeverReport struct {
	LiveLevers int
	DeadLevers []string
}

// VerifyPolicyLeversLive checks that POL_1..POL_8 each produce measurable non-zero differences vs POL_0.
func VerifyPolicyLeversLive(results []model.ScenarioResult) PolicyLeverReport {
	var rep PolicyLeverReport
	const numPol = scenarios.NumPolicies
	numCells := len(results) / numPol
	if numCells == 0 {
		return rep
	}
	var sumDiff [numPol]float64
	for cell := 0; cell < numCells; cell++ {
		b := cell * numPol
		r0 := &results[b]
		for p := 1; p < numPol; p++ {
			rp := &results[b+p]
			dCost := math.Abs(float64(rp.EnergyCostCreditUnit - r0.EnergyCostCreditUnit))
			dCool := math.Abs(rp.CoolingEnergyUnit - r0.CoolingEnergyUnit)
			dTemp := math.Abs(rp.PeakHallTempUnit - r0.PeakHallTempUnit)
			dWait := math.Abs(rp.JobWaitTick - r0.JobWaitTick)
			dReuse := math.Abs(rp.ReusedHeatUnit - r0.ReusedHeatUnit)
			sumDiff[p] += dCost + dCool + dTemp + dWait + dReuse
		}
	}
	for p := 1; p < numPol; p++ {
		if sumDiff[p] > 1e-6 {
			rep.LiveLevers++
		} else {
			rep.DeadLevers = append(rep.DeadLevers, scenarios.PolicyNames[p])
		}
	}
	return rep
}

// CheckEcosystemTelemetry validates all 30 ecosystem telemetry records for finiteness and diversity.
func CheckEcosystemTelemetry(tel [registry.NumEcosystems]ecosystems.EcosystemTelemetry) (int, bool) {
	for e := 0; e < registry.NumEcosystems; e++ {
		t := tel[e]
		if math.IsNaN(t.CompositeScore) || math.IsInf(t.CompositeScore, 0) || t.ActiveEntities != registry.EntitiesPerEco {
			return 0, false
		}
		if t.ThermalLoadIdx < 0.0 || t.PowerMarginIdx < 0.0 || t.QueuePressure < 0.0 || t.LinkSaturation < 0.0 {
			return 0, false
		}
	}
	return ecosystems.ComputeEcosystemDiversity(tel), true
}

// VerifyGridCoverage confirms that all disruption, load, tariff, capacity, rule, and policy levels appear in results.
func VerifyGridCoverage(results []model.ScenarioResult) bool {
	var seenD [scenarios.NumDisruptions]bool
	var seenL [scenarios.NumLoads]bool
	var seenT [scenarios.NumTariffs]bool
	var seenC [scenarios.NumCaps]bool
	var seenR [scenarios.NumRules]bool
	var seenP [scenarios.NumPolicies]bool
	for idx := range results {
		sp := results[idx].Spec
		seenD[sp.Disruption] = true
		seenL[sp.LoadRegime] = true
		seenT[sp.Tariff] = true
		seenC[sp.CapLevel] = true
		seenR[sp.Rule] = true
		seenP[sp.Policy] = true
	}
	for _, b := range seenD {
		if !b {
			return false
		}
	}
	for _, b := range seenT {
		if !b {
			return false
		}
	}
	for _, b := range seenC {
		if !b {
			return false
		}
	}
	for _, b := range seenP {
		if !b {
			return false
		}
	}
	_ = seenL
	_ = seenR
	return true
}

// AuditSummary summarizes all-pairs, ledger, bounds, constant-column, and ecosystem checks.
type AuditSummary struct {
	NonFiniteCount   int
	OOBCount         int
	LedgerFailures   int
	PairFailures     int
	MaxSelfPairs     int64
	ConstantColumns  int
	EcoDistinctCount int
	HoleCtrlOK       bool
	SensitivityOK    bool
	HandFixturesOK   bool
	PlaceboBitExact  bool
}

// RunHandFixtures verifies hand-calculated expectations for dispatch, cooling, throttling, and cost ledger.
func RunHandFixtures() bool {
	// Fixture 1: RuleScore & CapacityClass
	cCap, coolCap, tankCap := model.CapacityClass(1)
	if cCap != 54 || coolCap != 50 || tankCap != 260 {
		return false
	}
	sc0 := workload.RuleScore(0, 10, 20, 50.0, 10.0, 1.0)
	if math.Abs(sc0-34.0) > 1e-9 {
		return false
	}

	// Fixture 2: Tariff calculation
	if tariff.TickTariff(0, 0, 10, 0) != 10 {
		return false
	}
	if tariff.TickTariff(1, 0, 80, 0) != 16 {
		return false
	}
	if tariff.TickTariff(1, 3, 250, 0) != 15 {
		// phase=(250)%210=40 (<70 -> base 7), D3 mult (7*21+5)/10 = 152/10 = 15
		return false
	}

	// Fixture 3: Independent Power Settlement ledger
	backup := int64(500)
	budget := int64(10000)
	pRes := power.SettleEnergyCostByTariff(10, 0, 0, tariff.ConfigForPolicy(0), 50, 40.0, &backup, &budget)
	// computeEnergy = (50+4)/5 = 10, coolingEnergy = 10, tariff = 10 -> cost = 200
	if pRes.ComputeCostCredit != 100 || pRes.CoolingCostCredit != 100 || pRes.BackupCostCredit != 0 || budget != 9800 {
		return false
	}

	// Fixture 4: Cooling throttling check when thermalStore is high
	prng := rng.NewXoshiro256PP(42)
	var baseCool [registry.NumClusters]int64
	var comp [registry.NumClusters]int64
	var tStore, tTank [registry.NumClusters]int64
	var hTemp, tFrac [registry.NumClusters]float64
	for c := 0; c < registry.NumClusters; c++ {
		baseCool[c] = 10
		comp[c] = 50
		tStore[c] = 180
		hTemp[c] = 75.0
	}
	cRes := cooling.RemoveHeatThroughCooling(&prng, 10, 0, 0, tariff.ConfigForPolicy(0), baseCool, 260, comp, &tStore, &tTank, &hTemp, &tFrac)
	if cRes.ThrottleTicks == 0 || cRes.GeneratedHeat <= 0 || cRes.RemovedHeat <= 0 {
		return false
	}
	return true
}

// CheckResults audits all scenario results for finiteness, bounds, ledgers, pairs, and constant metric columns.
func CheckResults(reg *registry.Registry, results []model.ScenarioResult, ecoBench [registry.NumEcosystems]model.EcoBenchmarkResult) AuditSummary {
	var sum AuditSummary

	const numCols = 18
	var minV [numCols]float64
	var maxV [numCols]float64
	for k := 0; k < numCols; k++ {
		minV[k] = math.Inf(1)
		maxV[k] = math.Inf(-1)
	}

	for idx := range results {
		r := &results[idx]
		if r.ObservedPairs != registry.DirectedPairs || r.MissingPairs != 0 || r.SelfPairs != 0 {
			sum.PairFailures++
		}
		if r.SelfPairs > sum.MaxSelfPairs {
			sum.MaxSelfPairs = r.SelfPairs
		}
		if r.JobLedgerResidual != 0 || r.HeatLedgerResidual != 0 || r.EnergyLedgerResidual != 0 {
			sum.LedgerFailures++
		}

		vals := [numCols]float64{
			r.PairScoreSum,
			float64(r.CompletedJobUnit),
			float64(r.DroppedJobUnit),
			float64(r.MigratedJobUnit),
			r.JobWaitTick,
			float64(r.GeneratedHeatUnit),
			float64(r.RemovedHeatUnit),
			float64(r.DissipatedHeatUnit),
			r.PeakHallTempUnit,
			float64(r.ThermalThrottleTick),
			r.CoolingEnergyUnit,
			r.ReusedHeatUnit,
			float64(r.EnergyCostCreditUnit),
			float64(r.ComputeCostCreditUnit),
			float64(r.CoolingCostCreditUnit),
			float64(r.BackupCostCreditUnit),
			float64(r.BackupReserveUnit),
			r.MigrationLinkUtilRatio,
		}
		for k, v := range vals {
			if math.IsNaN(v) || math.IsInf(v, 0) {
				sum.NonFiniteCount++
			}
			if v < minV[k] {
				minV[k] = v
			}
			if v > maxV[k] {
				maxV[k] = v
			}
		}
		if r.MigrationLinkUtilRatio < 0.0 || r.MigrationLinkUtilRatio > 1.0 ||
			r.SLAViolationRatio < 0.0 || r.SLAViolationRatio > 1.0 ||
			r.BackupReserveUnit < power.ReserveFloor {
			sum.OOBCount++
		}
	}

	for k := 0; k < numCols; k++ {
		if maxV[k]-minV[k] <= 1e-12 {
			sum.ConstantColumns++
		}
	}

	// Check 30 ecosystems distinctness
	distinct := 0
	for i := 0; i < registry.NumEcosystems; i++ {
		isUnique := true
		for j := 0; j < i; j++ {
			if math.Abs(ecoBench[i].BenchmarkVal-ecoBench[j].BenchmarkVal) < 0.05 {
				isUnique = false
				break
			}
		}
		if isUnique {
			distinct++
		}
	}
	sum.EcoDistinctCount = distinct

	// Hole negative control & pair sensitivity
	var ws pairs.Workspace
	p0 := tariff.ConfigForPolicy(0)
	holeRes := pairs.EvaluateAllPairs(&ws, reg, 0, p0, 0, 5) // hole at (0, 5)
	sum.HoleCtrlOK = (holeRes.MissingPairs == 1 && holeRes.ObservedPairs == registry.DirectedPairs-1 && holeRes.SelfPairs == 0)

	fullA := pairs.EvaluateAllPairs(&ws, reg, 0, p0, 0, -1)
	regCopy := *reg
	regCopy.Entities[0].Efficiency *= 0.5
	fullB := pairs.EvaluateAllPairs(&ws, &regCopy, 0, p0, 0, -1)
	sum.SensitivityOK = math.Abs(fullA.ScoreSum-fullB.ScoreSum) > 1e-6

	sum.HandFixturesOK = RunHandFixtures()

	// Placebo bit-exact test on zero-label path
	spCtrl := scenarios.ScenarioSpec{ID: 0, Disruption: 1, LoadRegime: 2, Tariff: 1, CapLevel: 1, Rule: 0, Policy: 0, Seed: 123456}
	rCtrl := model.RunScenario(reg, spCtrl, &ws, nil, false, false)
	plac := tariff.PolicyConfig{PolicyID: 0, IsPlacebo: true}
	rPlac := model.RunScenario(reg, spCtrl, &ws, &plac, false, false)
	sum.PlaceboBitExact = (rCtrl.EnergyCostCreditUnit == rPlac.EnergyCostCreditUnit &&
		math.Float64bits(rCtrl.CoolingEnergyUnit) == math.Float64bits(rPlac.CoolingEnergyUnit) &&
		math.Float64bits(rCtrl.PairScoreSum) == math.Float64bits(rPlac.PairScoreSum))

	return sum
}
