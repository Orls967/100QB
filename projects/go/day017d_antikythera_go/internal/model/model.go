package model

import (
	"fmt"
	"math"
	"sync"

	"github.com/Orls967/100QB/go/day017d_antikythera_go/internal/cooling"
	"github.com/Orls967/100QB/go/day017d_antikythera_go/internal/pairs"
	"github.com/Orls967/100QB/go/day017d_antikythera_go/internal/power"
	"github.com/Orls967/100QB/go/day017d_antikythera_go/internal/registry"
	"github.com/Orls967/100QB/go/day017d_antikythera_go/internal/rng"
	"github.com/Orls967/100QB/go/day017d_antikythera_go/internal/scenarios"
	"github.com/Orls967/100QB/go/day017d_antikythera_go/internal/tariff"
	"github.com/Orls967/100QB/go/day017d_antikythera_go/internal/workload"
)

const NumTicks = 630

// TraceRow captures one tick of reference or sentinel trace output.
type TraceRow struct {
	ScenarioID      uint32
	Tick            int
	CompletedJobs   int64
	DroppedJobs     int64
	GeneratedHeat   int64
	RemovedHeat     int64
	PeakHallTemp    float64
	ThrottleTicks   int64
	EnergyCostCr    int64
	BackupReserve   int64
	MigrationUtil   float64
}

// ScenarioResult holds all outputs, independent ledgers, and audit fields for one scenario.
type ScenarioResult struct {
	Spec                       scenarios.ScenarioSpec
	ExpectedPairs              int64
	ObservedPairs              int64
	MissingPairs               int64
	SelfPairs                  int64
	PairScoreSum               float64
	CompletedJobUnit           int64
	DroppedJobUnit             int64
	MigratedJobUnit            int64
	JobWaitTick                float64
	GeneratedHeatUnit          int64
	RemovedHeatUnit            int64
	DissipatedHeatUnit         int64
	PeakHallTempUnit           float64
	ThermalThrottleTick        int64
	CoolingEnergyUnit          float64
	ReusedHeatUnit             float64
	EnergyCostCreditUnit       int64
	ComputeCostCreditUnit      int64
	CoolingCostCreditUnit      int64
	BackupCostCreditUnit       int64
	BackupReserveUnit          int64
	MigrationLinkUtilRatio     float64
	SLAViolationRatio          float64
	JobLedgerResidual          int64
	HeatLedgerResidual         int64
	EnergyLedgerResidual       int64
	TraceRows                  []TraceRow
}

// CapacityClass returns synthetic compute, cooling, and thermal tank capacities for CAP_0..CAP_3.
func CapacityClass(capLevel uint8) (computeCap int64, coolCap int64, tankCap int64) {
	switch capLevel {
	case 0: // CAP_0_Tight
		return 40, 36, 180
	case 1: // CAP_1_Balanced
		return 54, 50, 260
	case 2: // CAP_2_Buffered
		return 68, 64, 360
	case 3: // CAP_3_Headroom
		return 84, 80, 480
	default:
		return 54, 50, 260
	}
}

// RunGrid executes a slice of scenarios across workers goroutines with static partitioning.
func RunGrid(reg *registry.Registry, grid []scenarios.ScenarioSpec, workers int, fullTrace bool) []ScenarioResult {
	if workers < 1 {
		workers = 1
	}
	n := len(grid)
	results := make([]ScenarioResult, n)
	var wg sync.WaitGroup
	wg.Add(workers)
	for w := 0; w < workers; w++ {
		start := (w * n) / workers
		end := ((w + 1) * n) / workers
		go func(s, e int) {
			defer wg.Done()
			var ws pairs.Workspace
			for i := s; i < e; i++ {
				rec := fullTrace && (i == 0 || grid[i].IsSentinel)
				results[i] = RunScenario(reg, grid[i], &ws, nil, rec, false)
			}
		}(start, end)
	}
	wg.Wait()
	return results
}

// RunScenario executes 630 ticks of S16 physics + economics and EvaluateAllPairs.
func RunScenario(
	reg *registry.Registry,
	sp scenarios.ScenarioSpec,
	ws *pairs.Workspace,
	polOverride *tariff.PolicyConfig,
	recordTrace bool,
	skipPairs bool,
) ScenarioResult {
	pol := tariff.ConfigForPolicy(sp.Policy)
	if polOverride != nil {
		pol = *polOverride
	}

	prng := rng.NewXoshiro256PP(sp.Seed)
	compCapVal, coolCapVal, tankCapVal := CapacityClass(sp.CapLevel)

	var baseComp [registry.NumClusters]int64
	var baseCool [registry.NumClusters]int64
	var latQueue [registry.NumClusters]int64
	var batchQueue [registry.NumClusters]int64
	var thermalStore [registry.NumClusters]int64
	var tankStored [registry.NumClusters]int64
	var hallTemp [registry.NumClusters]float64
	var throttleFrac [registry.NumClusters]float64

	initQueued := int64(0)
	initThermal := int64(0)
	for c := 0; c < registry.NumClusters; c++ {
		// Slight deterministic cluster heterogeneity
		baseComp[c] = compCapVal + int64((c%3)-1)*3
		baseCool[c] = coolCapVal + int64(((c+1)%3)-1)*3
		latQueue[c] = 4 + int64(c%3)
		batchQueue[c] = 8 + int64(c%4)
		thermalStore[c] = 24 + int64(c%5)*2
		hallTemp[c] = 36.0 + float64(c%4)*1.5
		initQueued += latQueue[c] + batchQueue[c]
		initThermal += thermalStore[c]
	}

	initBackup := int64(6500)
	backupReserve := initBackup
	initBudget := int64(25000000)
	budgetInflow := int64(6300000)
	energyBudget := initBudget + budgetInflow

	var totArrived, totCompleted, totDropped, totMigrated, totLatViol int64
	var totGenHeat, totRemHeat, totDissHeat, totThrottleTicks int64
	var totCompCost, totCoolCost, totBackCost int64
	var waitTickSum, linkUtilSum, coolEnergySum, reusedHeatSum float64
	peakTemp := 20.0

	var trace []TraceRow
	if recordTrace {
		trace = make([]TraceRow, 0, NumTicks)
	}

	for tick := 0; tick < NumTicks; tick++ {
		backupFrac := float64(backupReserve) / float64(initBackup)
		dRes := workload.DispatchWorkloadsByCapacity(
			&prng,
			tick,
			sp.LoadRegime,
			sp.Tariff,
			sp.Disruption,
			sp.Rule,
			pol,
			baseComp,
			&latQueue,
			&batchQueue,
			&hallTemp,
			&throttleFrac,
			backupFrac,
		)
		totArrived += dRes.Arrived
		totCompleted += dRes.Completed
		totDropped += dRes.Dropped
		totMigrated += dRes.MigratedUnits
		totLatViol += dRes.LatViolations
		waitTickSum += dRes.WaitTickSum
		linkUtilSum += dRes.LinkUtilSum

		cRes := cooling.RemoveHeatThroughCooling(
			&prng,
			tick,
			sp.Tariff,
			sp.Disruption,
			pol,
			baseCool,
			tankCapVal,
			dRes.CompletedPerCluster,
			&thermalStore,
			&tankStored,
			&hallTemp,
			&throttleFrac,
		)
		totGenHeat += cRes.GeneratedHeat
		totRemHeat += cRes.RemovedHeat
		totDissHeat += cRes.DissipatedHeat
		coolEnergySum += cRes.CoolingEnergyUnit
		reusedHeatSum += cRes.ReusedHeatUnit
		totThrottleTicks += cRes.ThrottleTicks
		if cRes.PeakHallTemp > peakTemp {
			peakTemp = cRes.PeakHallTemp
		}

		pRes := power.SettleEnergyCostByTariff(
			tick,
			sp.Tariff,
			sp.Disruption,
			pol,
			dRes.Completed,
			cRes.CoolingEnergyUnit,
			&backupReserve,
			&energyBudget,
		)
		totCompCost += pRes.ComputeCostCredit
		totCoolCost += pRes.CoolingCostCredit
		totBackCost += pRes.BackupCostCredit

		if recordTrace {
			trace = append(trace, TraceRow{
				ScenarioID:    sp.ID,
				Tick:          tick,
				CompletedJobs: dRes.Completed,
				DroppedJobs:   dRes.Dropped,
				GeneratedHeat: cRes.GeneratedHeat,
				RemovedHeat:   cRes.RemovedHeat,
				PeakHallTemp:  cRes.PeakHallTemp,
				ThrottleTicks: cRes.ThrottleTicks,
				EnergyCostCr:  pRes.ComputeCostCredit + pRes.CoolingCostCredit + pRes.BackupCostCredit,
				BackupReserve: backupReserve,
				MigrationUtil: dRes.LinkUtilSum / float64(registry.NumClusters),
			})
		}
	}

	finalQueued := int64(0)
	finalThermal := int64(0)
	for c := 0; c < registry.NumClusters; c++ {
		finalQueued += latQueue[c] + batchQueue[c]
		finalThermal += thermalStore[c]
		ws.ClusterTemp[c] = hallTemp[c]
		ws.ClusterLoad[c] = float64(latQueue[c] + batchQueue[c])
	}

	jobResidual := (initQueued + totArrived) - (totCompleted + totDropped + finalQueued)
	heatResidual := (initThermal + totGenHeat) - (totRemHeat + totDissHeat + finalThermal)
	energyResidual := (initBudget + budgetInflow) - (totCompCost + totCoolCost + totBackCost + energyBudget)

	var pAudit pairs.PairAuditResult
	if !skipPairs {
		pAudit = pairs.EvaluateAllPairs(ws, reg, sp.ID, pol, sp.Disruption, -1)
	}

	denomJobs := math.Max(float64(totArrived+initQueued), 1.0)
	avgWait := waitTickSum / denomJobs
	linkUtil := math.Min(1.0, linkUtilSum/(float64(NumTicks)*float64(registry.NumClusters)))
	slaViol := math.Min(1.0, float64(totLatViol)/denomJobs)

	return ScenarioResult{
		Spec:                   sp,
		ExpectedPairs:          pAudit.ExpectedPairs,
		ObservedPairs:          pAudit.ObservedPairs,
		MissingPairs:           pAudit.MissingPairs,
		SelfPairs:              pAudit.SelfPairs,
		PairScoreSum:           pAudit.ScoreSum,
		CompletedJobUnit:       totCompleted,
		DroppedJobUnit:         totDropped,
		MigratedJobUnit:        totMigrated,
		JobWaitTick:            avgWait,
		GeneratedHeatUnit:      totGenHeat,
		RemovedHeatUnit:        totRemHeat,
		DissipatedHeatUnit:     totDissHeat,
		PeakHallTempUnit:       peakTemp,
		ThermalThrottleTick:    totThrottleTicks,
		CoolingEnergyUnit:      coolEnergySum,
		ReusedHeatUnit:         reusedHeatSum,
		EnergyCostCreditUnit:   totCompCost + totCoolCost + totBackCost,
		ComputeCostCreditUnit:  totCompCost,
		CoolingCostCreditUnit:  totCoolCost,
		BackupCostCreditUnit:   totBackCost,
		BackupReserveUnit:      backupReserve,
		MigrationLinkUtilRatio: linkUtil,
		SLAViolationRatio:      slaViol,
		JobLedgerResidual:      jobResidual,
		HeatLedgerResidual:     heatResidual,
		EnergyLedgerResidual:   energyResidual,
		TraceRows:              trace,
	}
}

// EcoBenchmarkResult holds the control benchmark output for one of the 30 ecosystems.
type EcoBenchmarkResult struct {
	EcosystemID   int
	Name          string
	BenchmarkVal  float64
	FixtureVal    float64
	FixturePass   bool
	ObservedRatio float64
}

// RunEcosystemBenchmarks evaluates distinct control benchmarks and fixtures across all 30 ecosystems.
func RunEcosystemBenchmarks(reg *registry.Registry) [registry.NumEcosystems]EcoBenchmarkResult {
	var out [registry.NumEcosystems]EcoBenchmarkResult
	for e := 0; e < registry.NumEcosystems; e++ {
		spec := reg.Ecosystems[e]
		var sumCap, sumEff float64
		start := e * registry.EntitiesPerEco
		for k := 0; k < registry.EntitiesPerEco; k++ {
			ent := reg.Entities[start+k]
			sumCap += ent.ComputeCap + ent.CoolingCap*0.5
			sumEff += ent.Efficiency
		}
		avgEff := sumEff / float64(registry.EntitiesPerEco)
		bench := (sumCap/float64(registry.EntitiesPerEco))*avgEff + float64(spec.BaseCapacity)*0.12 + float64(e)*2.1
		fixCheck := math.Abs(spec.FixtureValue-(float64(spec.BaseCapacity)*0.75+float64(spec.Layer)*12.5)) < 1e-6
		out[e] = EcoBenchmarkResult{
			EcosystemID:   e,
			Name:          spec.Name,
			BenchmarkVal:  bench,
			FixtureVal:    spec.FixtureValue,
			FixturePass:   fixCheck,
			ObservedRatio: avgEff,
		}
	}
	return out
}

// FormatCSVHeader returns the 29-column scenarios_all.csv header starting with _scenario.
func FormatCSVHeader() string {
	return "_scenario,disruption,load_regime,tariff,cap_level,rule,policy," +
		"expected_pairs,observed_pairs,missing_pairs,self_pairs,pair_score_sum," +
		"completed_job_unit,dropped_job_unit,migrated_job_unit,job_wait_tick," +
		"generated_heat_unit,removed_heat_unit,dissipated_heat_unit,peak_hall_temperature_unit," +
		"thermal_throttle_tick,cooling_energy_unit,reused_heat_unit," +
		"energy_cost_credit_unit,backup_reserve_unit,migration_link_utilization_ratio," +
		"sla_violation_ratio,job_ledger_residual,heat_ledger_residual,energy_ledger_residual\n"
}

// FormatCSVRow formats one ScenarioResult deterministically.
func FormatCSVRow(r *ScenarioResult) string {
	return fmt.Sprintf("%s,%s,%s,%s,%s,%s,%s,%d,%d,%d,%d,%.4f,%d,%d,%d,%.4f,%d,%d,%d,%.4f,%d,%.4f,%.4f,%d,%d,%.6f,%.6f,%d,%d,%d\n",
		r.Spec.Label(),
		scenarios.DisruptionNames[r.Spec.Disruption],
		scenarios.LoadNames[r.Spec.LoadRegime],
		scenarios.TariffNames[r.Spec.Tariff],
		scenarios.CapNames[r.Spec.CapLevel],
		scenarios.RuleNames[r.Spec.Rule],
		scenarios.PolicyNames[r.Spec.Policy],
		r.ExpectedPairs, r.ObservedPairs, r.MissingPairs, r.SelfPairs, r.PairScoreSum,
		r.CompletedJobUnit, r.DroppedJobUnit, r.MigratedJobUnit, r.JobWaitTick,
		r.GeneratedHeatUnit, r.RemovedHeatUnit, r.DissipatedHeatUnit, r.PeakHallTempUnit,
		r.ThermalThrottleTick, r.CoolingEnergyUnit, r.ReusedHeatUnit,
		r.EnergyCostCreditUnit, r.BackupReserveUnit, r.MigrationLinkUtilRatio,
		r.SLAViolationRatio, r.JobLedgerResidual, r.HeatLedgerResidual, r.EnergyLedgerResidual,
	)
}
