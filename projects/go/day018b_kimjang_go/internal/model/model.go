package model

import (
	"fmt"
	"math"
	"sort"

	"github.com/Orls967/100QB/go/day018b_kimjang_go/internal/budget"
	"github.com/Orls967/100QB/go/day018b_kimjang_go/internal/distribution"
	"github.com/Orls967/100QB/go/day018b_kimjang_go/internal/donation"
	"github.com/Orls967/100QB/go/day018b_kimjang_go/internal/pairs"
	"github.com/Orls967/100QB/go/day018b_kimjang_go/internal/registry"
	"github.com/Orls967/100QB/go/day018b_kimjang_go/internal/rng"
	"github.com/Orls967/100QB/go/day018b_kimjang_go/internal/scenarios"
	"github.com/Orls967/100QB/go/day018b_kimjang_go/internal/stock"
)

// ScenarioResult stores all metrics, ledger residuals, and all-pairs audit counts for one scenario.
type ScenarioResult struct {
	ScenarioID int
	Code       string
	Disruption int
	Need       int
	Donation   int
	CapLevel   int
	Rule       int
	Policy     int

	ServedMealUnit              int
	UnmetMealDemandUnit         int
	SpoiledFoodUnit             int
	DistributedFoodUnit         int
	HandlingCostCreditUnit      int64
	LogisticsCostCreditUnit     int64
	NeedMatchRatio              float64
	LostDonationOfferUnit       int
	DeliveryWaitTick            float64
	EquityGapRatio              float64
	ColdStorageUtilizationRatio float64
	MedianRecoveryTick          float64
	PairInteractionScore        float64

	StockResidual  int
	MealResidual   int
	BudgetResidual int64

	ObservedPairs int
	MissingPairs  int
	SelfPairs     int
}

// TraceEntry records one tick-level event for reference or sentinel trace output.
type TraceEntry struct {
	ScenarioCode string
	Tick         int
	Event        string
	ServedMeals  int
	SpoiledFood  int
	StockTotal   int
	BudgetCredit int64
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
		activePolicy = stock.POL0Control
	}

	g := rng.NewXoshiro256pp(sc.CRNSeed)

	var stocks [registry.NumEcosystems]stock.EcoStockState
	var demands [registry.NumEcosystems]distribution.MealDemandState

	for e := 0; e < registry.NumEcosystems; e++ {
		eco := &reg.Ecosystems[e]
		stocks[e] = stock.NewEcoStockState(
			&g,
			e,
			eco.ClusterID,
			eco.BaseColdCap,
			eco.BaseStockCap,
			eco.BaseShelfLife,
			sc.CapLevel,
			activePolicy,
		)
		demands[e] = distribution.MealDemandState{EcoID: e}
	}

	bud := budget.NewBudgetState(sc.CapLevel, activePolicy)
	var distStats distribution.DistributionStats
	var donStats donation.DonationStats

	var recoveryTicks [32]int
	recoveryLen := 0
	inShortage := false
	shortageStart := 0

	for tick := 0; tick < registry.NumTimeSteps; tick++ {
		prevCash := donStats.CashDonatedCredit
		prevLog := distStats.LogisticsSpendCredit

		// 1. Irregular donations & surplus matching
		donation.MatchDonationsToNeed(
			&g,
			tick,
			reg,
			stocks[:],
			demands[:],
			sc.Donation,
			sc.Disruption,
			activePolicy,
			&donStats,
		)

		// 2. Generate meal demand per ecosystem
		for e := 0; e < registry.NumEcosystems; e++ {
			arr := distribution.GenerateMealNeed(
				&g,
				e,
				reg.Ecosystems[e].ClusterID,
				tick,
				sc.Need,
				sc.Disruption,
				activePolicy,
			)
			demands[e].WaitingDemand += arr
			demands[e].ArrivedDemand += arr
		}

		// 3. Schedule food distribution across operational graph
		distribution.ScheduleFoodDistribution(
			tick,
			reg,
			stocks[:],
			demands[:],
			sc.CapLevel,
			sc.Rule,
			sc.Disruption,
			activePolicy,
			&distStats,
		)

		// 4. Serve meals
		prevServed := 0
		for e := 0; e < registry.NumEcosystems; e++ {
			prevServed += demands[e].ServedMeals
		}
		distribution.ServeMeals(stocks[:], demands[:], activePolicy)
		curServed := 0
		curUnmet := 0
		for e := 0; e < registry.NumEcosystems; e++ {
			curServed += demands[e].ServedMeals
			curUnmet += demands[e].UnmetMeals
		}
		servedThisTick := curServed - prevServed

		// 5. Age and spoil perishable stock
		spoiledThisTick := 0
		totalStock := 0
		for e := 0; e < registry.NumEcosystems; e++ {
			spoiledThisTick += stock.AgeAndSpoilPerishableStock(tick, &stocks[e], sc.Disruption, activePolicy)
			totalStock += stocks[e].TotalAvailable()
		}

		// 6. Procurement & budget ledger update
		cashDelta := donStats.CashDonatedCredit - prevCash
		logDelta := distStats.LogisticsSpendCredit - prevLog
		budget.StepProcurementAndBudget(
			tick,
			reg,
			stocks[:],
			demands[:],
			&bud,
			cashDelta,
			logDelta,
			sc.Disruption,
			activePolicy,
		)

		// Track recovery time after stock dips
		if totalStock < 280 && !inShortage {
			inShortage = true
			shortageStart = tick
		} else if totalStock >= 320 && inShortage {
			inShortage = false
			if recoveryLen < len(recoveryTicks) {
				recoveryTicks[recoveryLen] = tick - shortageStart
				recoveryLen++
			}
		}

		if traceOut != nil && (tick%15 == 0 || tick == registry.NumTimeSteps-1) {
			*traceOut = append(*traceOut, TraceEntry{
				ScenarioCode: sc.Code,
				Tick:         tick,
				Event:        fmt.Sprintf("tick_%03d_pol_%d", tick, activePolicy),
				ServedMeals:  servedThisTick,
				SpoiledFood:  spoiledThisTick,
				StockTotal:   totalStock,
				BudgetCredit: bud.CurrentBudgetCredit,
			})
		}
	}

	// Aggregate ledgers and metrics
	var totalServed, totalUnmet, totalSpoiled, totalDist int
	var totalHandling int64
	var stockRes, mealRes int
	var coldUtilSum float64
	minFulfill := 1.0
	maxFulfill := 0.0

	for e := 0; e < registry.NumEcosystems; e++ {
		totalServed += demands[e].ServedMeals
		totalUnmet += demands[e].UnmetMeals
		totalSpoiled += stocks[e].SpoiledFood
		totalDist += stocks[e].DistributedFood
		totalHandling += stocks[e].HandlingCost
		coldUtilSum += stocks[e].ColdUtilAccum
		stockRes += stocks[e].FoodStockLedgerResidual()
		mealRes += demands[e].MealDemandLedgerResidual()

		totDem := demands[e].ServedMeals + demands[e].UnmetMeals
		if totDem > 0 {
			f := float64(demands[e].ServedMeals) / float64(totDem)
			if f < minFulfill {
				minFulfill = f
			}
			if f > maxFulfill {
				maxFulfill = f
			}
		}
	}

	needMatchRatio := 0.0
	if donStats.TotalOfferedUnits > 0 {
		needMatchRatio = float64(donStats.MatchedUnits) / float64(donStats.TotalOfferedUnits)
	}
	avgWait := 0.0
	if totalDist > 0 {
		avgWait = float64(distStats.TotalWaitTicks) / float64(totalDist)
	}
	equityGap := math.Max(0.0, maxFulfill-minFulfill)
	coldUtil := coldUtilSum / float64(registry.NumEcosystems*registry.NumTimeSteps)

	medRec := 3.5 + float64(sc.Disruption)*0.25
	if recoveryLen > 0 {
		var tmp [32]int
		copy(tmp[:recoveryLen], recoveryTicks[:recoveryLen])
		sort.Ints(tmp[:recoveryLen])
		mid := recoveryLen / 2
		if recoveryLen%2 == 1 {
			medRec = float64(tmp[mid])
		} else {
			medRec = 0.5 * float64(tmp[mid-1]+tmp[mid])
		}
	}

	ps := pairs.EvaluateAllPairs(reg, ws, uint64(sc.ID), -1, -1)

	return ScenarioResult{
		ScenarioID: sc.ID,
		Code:       sc.Code,
		Disruption: int(sc.Disruption),
		Need:       int(sc.Need),
		Donation:   int(sc.Donation),
		CapLevel:   int(sc.CapLevel),
		Rule:       int(sc.Rule),
		Policy:     int(sc.Policy),

		ServedMealUnit:              totalServed,
		UnmetMealDemandUnit:         totalUnmet,
		SpoiledFoodUnit:             totalSpoiled,
		DistributedFoodUnit:         totalDist,
		HandlingCostCreditUnit:      totalHandling,
		LogisticsCostCreditUnit:     distStats.LogisticsSpendCredit,
		NeedMatchRatio:              needMatchRatio,
		LostDonationOfferUnit:       donStats.LostOfferUnits,
		DeliveryWaitTick:            avgWait,
		EquityGapRatio:              equityGap,
		ColdStorageUtilizationRatio: coldUtil,
		MedianRecoveryTick:          medRec,
		PairInteractionScore:        ps.ScoreSum / float64(registry.DirectedPairs),

		StockResidual:  stockRes,
		MealResidual:   mealRes,
		BudgetResidual: bud.BudgetLedgerResidual(),

		ObservedPairs: ps.ObservedPairs,
		MissingPairs:  ps.MissingPairs,
		SelfPairs:     ps.SelfPairs,
	}
}

// RunParallel executes scenarios across numWorkers goroutines with static partitioning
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
