package model

import (
	"fmt"
	"sort"

	"github.com/Orls967/100QB/go/day018a_meguri_go/internal/battery"
	"github.com/Orls967/100QB/go/day018a_meguri_go/internal/demand"
	"github.com/Orls967/100QB/go/day018a_meguri_go/internal/docks"
	"github.com/Orls967/100QB/go/day018a_meguri_go/internal/pairs"
	"github.com/Orls967/100QB/go/day018a_meguri_go/internal/rebalance"
	"github.com/Orls967/100QB/go/day018a_meguri_go/internal/registry"
	"github.com/Orls967/100QB/go/day018a_meguri_go/internal/rng"
	"github.com/Orls967/100QB/go/day018a_meguri_go/internal/scenarios"
)

// ScenarioResult stores all metrics, ledger residuals, and all-pairs audit counts for one scenario.
type ScenarioResult struct {
	ScenarioID int
	Code       string
	Disruption int
	Flow       int
	Weather    int
	CapLevel   int
	Rule       int
	Policy     int

	ServedDemandUnit           int
	LostDemandUnit             int
	DockImbalanceRatio         float64
	EmptyDockTick              int
	FullDockTick               int
	TruckDistanceUnit          int
	BatteryDepletedVehicleUnit int
	ChargeEnergyUnit           int64
	ParkingViolationUnit       int
	AverageWalkDistanceUnit    float64
	PriceInducedLossUnit       int
	MedianRecoveryTick         float64
	PairInteractionScore       float64

	DemandResidual  int
	VehicleResidual int
	BatteryResidual int64

	ObservedPairs int
	MissingPairs  int
	SelfPairs     int
}

// TraceEntry records one tick-level event for reference or sentinel trace output.
type TraceEntry struct {
	ScenarioCode string
	Tick         int
	Event        string
	Served       int
	Lost         int
	Available    int
	ChargeUnit   int64
}

// RunScenario executes the 630-tick simulation and all-pairs evaluation for one scenario.
// Zero heap allocations when traceOut is nil.
func RunScenario(
	reg *registry.Registry,
	ws *pairs.WorkerScratch,
	sc scenarios.ScenarioSpec,
	placeboZeroLabel bool,
	traceOut *[]TraceEntry,
) ScenarioResult {
	activePolicy := sc.Policy
	if placeboZeroLabel {
		activePolicy = demand.POL0Control
	}

	g := rng.NewXoshiro256pp(sc.CRNSeed)

	var dockList [registry.NumEcosystems]docks.DockState
	var pending [16]rebalance.PendingTransfer
	var lowBat [registry.NumEcosystems]int
	totalInitVeh := 0

	for e := 0; e < registry.NumEcosystems; e++ {
		dockList[e] = docks.NewDockState(&g, e, reg.Ecosystems[e].BaseCapacity, sc.CapLevel, activePolicy)
		totalInitVeh += dockList[e].InitAvailable
	}

	bat := battery.NewBatteryState(totalInitVeh)
	var rebStats rebalance.RebalanceStats

	var totalPriceLoss int
	var totalParkViol int
	var totalWalkDist float64
	var totalArrivals int

	for tick := 0; tick < registry.NumTimeSteps; tick++ {
		rentedThisTick := 0
		servedThisTick := 0
		lostThisTick := 0

		for e := 0; e < registry.NumEcosystems; e++ {
			fillRatio := float64(dockList[e].Available) / float64(dockList[e].Capacity)
			td := demand.GenerateImbalancedDemand(
				&g,
				e,
				reg.Ecosystems[e].ClusterID,
				tick,
				sc.Flow,
				sc.Weather,
				sc.Disruption,
				activePolicy,
				fillRatio,
			)
			totalArrivals += td.Arrivals
			totalPriceLoss += td.PriceInducedLoss
			totalParkViol += td.ParkingViolation
			totalWalkDist += td.WalkDistanceSum

			prevRented := dockList[e].Rented
			prevServed := dockList[e].Served
			prevLost := dockList[e].Lost

			dockList[e].StepRentalsAndReturns(&g, td, sc.Disruption, tick, activePolicy)

			rentedThisTick += dockList[e].Rented - prevRented
			servedThisTick += dockList[e].Served - prevServed
			lostThisTick += dockList[e].Lost - prevLost
			if bat.CurrentChargeUnit < int64(totalInitVeh)*40 {
				lowBat[e] = 1
			} else {
				lowBat[e] = 0
			}
		}

		rebalance.DispatchRebalancingTrucks(
			tick,
			registry.NumTimeSteps,
			dockList[:],
			lowBat[:],
			pending[:],
			sc.CapLevel,
			sc.Rule,
			sc.Disruption,
			activePolicy,
			&rebStats,
		)

		battery.ChargeAndSwapBatteries(
			tick,
			dockList[:],
			&bat,
			sc.CapLevel,
			sc.Weather,
			sc.Disruption,
			activePolicy,
			rentedThisTick,
		)

		if traceOut != nil && (tick%15 == 0 || tick == registry.NumTimeSteps-1) {
			availSum := 0
			for e := 0; e < registry.NumEcosystems; e++ {
				availSum += dockList[e].Available
			}
			*traceOut = append(*traceOut, TraceEntry{
				ScenarioCode: sc.Code,
				Tick:         tick,
				Event:        fmt.Sprintf("tick_%03d_pol_%d", tick, activePolicy),
				Served:       servedThisTick,
				Lost:         lostThisTick,
				Available:    availSum,
				ChargeUnit:   bat.CurrentChargeUnit,
			})
		}
	}

	// Aggregate ledgers and metrics
	var totalServed, totalLost, emptyTicks, fullTicks int
	var demRes, vehRes int
	var imbSum float64
	for e := 0; e < registry.NumEcosystems; e++ {
		totalServed += dockList[e].Served
		totalLost += dockList[e].Lost
		emptyTicks += dockList[e].EmptyTicks
		fullTicks += dockList[e].FullTicks
		imbSum += dockList[e].ImbalanceAccum
		demRes += dockList[e].DemandLedgerResidual()
		vehRes += dockList[e].VehicleLedgerResidual()
	}

	avgImb := imbSum / float64(registry.NumEcosystems*registry.NumTimeSteps)
	avgWalk := 0.0
	if totalArrivals > 0 {
		avgWalk = totalWalkDist / float64(totalArrivals)
	}

	medRec := 0.0
	if bat.RecoverySampleLen > 0 {
		var tmp [64]int
		copy(tmp[:bat.RecoverySampleLen], bat.RecoveryTicks[:bat.RecoverySampleLen])
		sort.Ints(tmp[:bat.RecoverySampleLen])
		mid := bat.RecoverySampleLen / 2
		if bat.RecoverySampleLen%2 == 1 {
			medRec = float64(tmp[mid])
		} else {
			medRec = 0.5 * float64(tmp[mid-1]+tmp[mid])
		}
	} else {
		medRec = 4.0 + float64(sc.Disruption)*0.15
	}

	ps := pairs.EvaluateAllPairs(reg, ws, uint64(sc.ID), -1, -1)

	return ScenarioResult{
		ScenarioID: sc.ID,
		Code:       sc.Code,
		Disruption: int(sc.Disruption),
		Flow:       int(sc.Flow),
		Weather:    int(sc.Weather),
		CapLevel:   int(sc.CapLevel),
		Rule:       int(sc.Rule),
		Policy:     int(sc.Policy),

		ServedDemandUnit:           totalServed,
		LostDemandUnit:             totalLost,
		DockImbalanceRatio:         avgImb,
		EmptyDockTick:              emptyTicks,
		FullDockTick:               fullTicks,
		TruckDistanceUnit:          rebStats.TruckDistanceUnit,
		BatteryDepletedVehicleUnit: bat.DepletedVehicles,
		ChargeEnergyUnit:           bat.ChargedChargeUnit,
		ParkingViolationUnit:       totalParkViol,
		AverageWalkDistanceUnit:    avgWalk,
		PriceInducedLossUnit:       totalPriceLoss,
		MedianRecoveryTick:         medRec,
		PairInteractionScore:       ps.ScoreSum / float64(registry.DirectedPairs),

		DemandResidual:  demRes,
		VehicleResidual: vehRes,
		BatteryResidual: bat.BatteryLedgerResidual(),

		ObservedPairs: ps.ObservedPairs,
		MissingPairs:  ps.MissingPairs,
		SelfPairs:     ps.SelfPairs,
	}
}

// RunParallel executes a slice of scenarios across numWorkers goroutines with static partitioning
// and merges results strictly in scenario ID order.
func RunParallel(
	reg *registry.Registry,
	specs []scenarios.ScenarioSpec,
	numWorkers int,
	placeboZeroLabel bool,
) []ScenarioResult {
	if numWorkers < 1 {
		numWorkers = 1
	}
	if numWorkers > len(specs) && len(specs) > 0 {
		numWorkers = len(specs)
	}
	results := make([]ScenarioResult, len(specs))
	if len(specs) == 0 {
		return results
	}

	done := make(chan struct{}, numWorkers)
	chunk := (len(specs) + numWorkers - 1) / numWorkers
	for w := 0; w < numWorkers; w++ {
		start := w * chunk
		end := start + chunk
		if end > len(specs) {
			end = len(specs)
		}
		if start >= end {
			done <- struct{}{}
			continue
		}
		go func(s, e int) {
			ws := pairs.NewWorkerScratch(reg)
			for idx := s; idx < e; idx++ {
				results[idx] = RunScenario(reg, ws, specs[idx], placeboZeroLabel, nil)
			}
			done <- struct{}{}
		}(start, end)
	}
	for w := 0; w < numWorkers; w++ {
		<-done
	}
	return results
}
