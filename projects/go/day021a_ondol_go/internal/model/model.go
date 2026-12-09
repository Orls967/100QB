package model

import (
	"math"
	"sort"
	"sync"

	"github.com/Orls967/100QB/go/day021a_ondol_go/internal/heating"
	"github.com/Orls967/100QB/go/day021a_ondol_go/internal/pairs"
	"github.com/Orls967/100QB/go/day021a_ondol_go/internal/peaks"
	"github.com/Orls967/100QB/go/day021a_ondol_go/internal/registry"
	"github.com/Orls967/100QB/go/day021a_ondol_go/internal/retrofit"
	"github.com/Orls967/100QB/go/day021a_ondol_go/internal/rng"
	"github.com/Orls967/100QB/go/day021a_ondol_go/internal/scenarios"
)

// TraceRecord captures tick-level or pair-level trace events for reference/sentinel scenarios.
type TraceRecord struct {
	ScenarioID int
	Tick       int
	SrcEnt     int
	DstEnt     int
	RouteKind  uint8
	Delivered  int64
	PipeLoss   int64
	Completed  int64
	SlotsUsed  int64
}

// ScenarioResult holds all independent ledgers, metrics, and pair audit outputs for one scenario.
type ScenarioResult struct {
	Spec scenarios.ScenarioSpec

	// Heat ledger (exact integer conservation)
	InitBufHeatUnit      int64
	GeneratedHeatUnit    int64
	DeliveredHeatUnit    int64
	PipeLossHeatUnit     int64
	FinalBufHeatUnit     int64
	InternalXferHeatUnit int64

	// Retrofit ledger (exact integer conservation)
	InitBacklogRetrofitUnit  int64
	ReqRetrofitUnit          int64
	CompletedRetrofitUnit    int64
	DeferredRetrofitUnit     int64
	FinalBacklogRetrofitUnit int64

	// Crew slot ledger (exact integer conservation)
	InitFreeSlotUnit  int64
	OpenedSlotUnit    int64
	UsedSlotUnit      int64
	IdleLostSlotUnit  int64
	FinalFreeSlotUnit int64

	// Domain metrics (different units, non-constant)
	UnmetHeatUnit       int64
	PeakHeatLoadUnit    int64
	RetrofitWaitTick    float64
	NewblockWaitTick    float64
	ColdWaitTick        float64
	NoShowIdleSlotUnit  int64
	SummerIdleSlotUnit  int64
	InsulationGapRatio  float64
	MedianRecoveryTick  float64
	PairCouplingScore   float64

	// All-pairs bitmap audit
	ExpectedPairs int64
	ObservedPairs int64
	MissingPairs  int64
	SelfPairs     int64

	// Ledger check flags
	HeatLedgerOK     bool
	RetrofitLedgerOK bool
	SlotLedgerOK     bool
}

// RunScenario executes the 630-tick Ondol simulation and 1,039,380-pair evaluation for one scenario.
func RunScenario(
	reg *registry.Registry,
	ws *pairs.WorkerScratch,
	sc scenarios.ScenarioSpec,
	recordTrace bool,
	traces *[]TraceRecord,
) ScenarioResult {
	// CRN PRNG: identical stream & consumption order across policies for the same cell!
	prng := rng.NewXoshiro256pp(sc.BaseSeed)

	placeboZero := sc.IsPlacebo
	pol := sc.Policy

	bufCap := heating.EffectiveBufferCap(sc.Capacity, pol, placeboZero)
	initBuf := bufCap / 3
	bufLevel := initBuf

	var cs heating.ClusterState
	for c := 0; c < registry.NumClusters; c++ {
		// Beta-like initial insulation gap: OldBlocks worse than NewBlocks
		bOld := prng.Beta(4.2, 2.8)
		bNew := prng.Beta(2.4, 4.6)
		cs.OldInsulationGap[c] = 0.55 + 0.35*bOld
		cs.NewInsulationGap[c] = 0.25 + 0.25*bNew
	}

	rq := retrofit.RetrofitQueueState{
		OldBacklog: 42,
		NewBacklog: 24,
	}
	initBacklog := rq.OldBacklog + rq.NewBacklog

	_, _, _, baseCrew := heating.CapacityParams(sc.Capacity)
	initFreeSlots := baseCrew / 2
	freeSlots := initFreeSlots

	var genTotal, delivTotal, lossTotal, unmetTotal, internalTotal, peakLoad int64
	var reqTotal, compTotal, defTotal int64
	var openedTotal, usedTotal, idleLostTotal, noShowTotal, summerIdleTotal int64
	var coldWaitAccum int64
	var recTicks [32]int64
	recCount := 0

	// Weibull equipment shock tick
	weibullShockTick := int(math.Round(prng.Weibull(2.2, 180.0)))

	for t := 0; t < scenarios.NumTicks; t++ {
		// Consume identical PRNG draws per tick regardless of policy (CRN + Placebo alignment)
		noiseU := prng.NextFloat64()
		weatherShock := prng.Normal()
		poissonReq := prng.Poisson(16.0 + float64(sc.HeatRegime)*1.0)
		gammaDur := prng.Gamma(3.0, 0.34)
		leakShock := prng.Poisson(0.25)

		if t == weibullShockTick && sc.Disruption == 0 {
			leakShock += 1
		}

		// 1. DispatchDistrictHeat
		hOut := heating.DispatchDistrictHeat(heating.HeatStepInput{
			Tick:            t,
			Disruption:      sc.Disruption,
			HeatRegime:      sc.HeatRegime,
			ClimRegime:      sc.ClimRegime,
			Capacity:        sc.Capacity,
			Policy:          pol,
			PlaceboZeroPath: placeboZero,
			BufferLevel:     bufLevel,
			BufferCap:       bufCap,
			Pol1Active:      pol == 1,
			Pol3Active:      pol == 3 || pol == 8,
			Pol4Active:      pol == 4,
			Pol7Active:      pol == 7,
			Pol8Active:      pol == 8,
			NoiseU:          noiseU,
			WeatherShock:    weatherShock,
			LeakShock:       leakShock,
		}, &cs)

		bufLevel = hOut.NewBufferLevel
		genTotal += hOut.GeneratedHeat
		delivTotal += hOut.DeliveredHeat
		lossTotal += hOut.PipeLossHeat
		unmetTotal += hOut.UnmetHeat
		internalTotal += hOut.InternalTransfer
		if hOut.PeakDemand > peakLoad {
			peakLoad = hOut.PeakDemand
		}

		// 2. BalanceThermalPeaks (slot opening, maintenance, no-show & summer idle)
		pOut := peaks.BalanceThermalPeaks(peaks.PeakStepInput{
			Tick:            t,
			Disruption:      sc.Disruption,
			Capacity:        sc.Capacity,
			Rule:            sc.Rule,
			Policy:          pol,
			PlaceboZeroPath: placeboZero,
			IsWinter:        hOut.IsWinter,
			FreeSlotsBefore: freeSlots,
			ColdClusters:    hOut.ColdClusters,
			NoiseU:          noiseU,
		}, &cs)

		availAfterMaint := freeSlots + pOut.OpenedSlots - pOut.MaintSlotsUsed - pOut.NoShowIdleLost - pOut.SummerIdleLost
		if availAfterMaint < 0 {
			availAfterMaint = 0
		}

		// 3. ScheduleBuildingRetrofit
		rOut := retrofit.ScheduleBuildingRetrofit(retrofit.RetrofitStepInput{
			Tick:            t,
			Disruption:      sc.Disruption,
			Capacity:        sc.Capacity,
			Rule:            sc.Rule,
			Policy:          pol,
			PlaceboZeroPath: placeboZero,
			AvailCrewSlots:  availAfterMaint,
			PoissonReq:      poissonReq,
			GammaDurScale:   gammaDur,
			IsWinter:        hOut.IsWinter,
		}, &rq, &cs)

		reqTotal += rOut.RequestedRetrofit
		compTotal += rOut.CompletedRetrofit
		defTotal += rOut.DeferredRetrofit

		tickUsed := pOut.MaintSlotsUsed + rOut.SlotsUsedRetrofit
		tickIdle := pOut.NoShowIdleLost + pOut.SummerIdleLost + pOut.OtherIdleLost

		newFree := freeSlots + pOut.OpenedSlots - tickUsed - tickIdle
		// Cap rollover slots at baseCrew so excess expires as idle_lost_slot_unit
		if newFree > baseCrew {
			excess := newFree - baseCrew
			tickIdle += excess
			if !hOut.IsWinter {
				pOut.SummerIdleLost += excess
			}
			newFree = baseCrew
		}
		freeSlots = newFree

		openedTotal += pOut.OpenedSlots
		usedTotal += tickUsed
		idleLostTotal += tickIdle
		noShowTotal += pOut.NoShowIdleLost
		summerIdleTotal += pOut.SummerIdleLost
		coldWaitAccum += pOut.ColdWaitInc
		if pOut.RecoveryTickScore > 0 && recCount < len(recTicks) {
			recTicks[recCount] = pOut.RecoveryTickScore
			recCount++
		}

		if recordTrace && traces != nil && (t%20 == 0 || t == scenarios.NumTicks-1) {
			src := (t * 17) % registry.NumEntities
			dst := (src + 35) % registry.NumEntities
			*traces = append(*traces, TraceRecord{
				ScenarioID: sc.ID,
				Tick:       t,
				SrcEnt:     src,
				DstEnt:     dst,
				RouteKind:  reg.RouteMatrix[src*registry.NumEntities+dst],
				Delivered:  hOut.DeliveredHeat,
				PipeLoss:   hOut.PipeLossHeat,
				Completed:  rOut.CompletedRetrofit,
				SlotsUsed:  tickUsed,
			})
		}
	}

	var gapSum float64
	for c := 0; c < registry.NumClusters; c++ {
		gapSum += cs.OldInsulationGap[c]*0.65 + cs.NewInsulationGap[c]*0.35
	}
	insulGapRatio := gapSum / float64(registry.NumClusters)

	medianRec := 0.0
	if recCount > 0 {
		s := recTicks[:recCount]
		sort.Slice(s, func(i, j int) bool { return s[i] < s[j] })
		medianRec = float64(s[recCount/2])
	}

	// 4. EvaluateAllPairs (1,039,380 directed pairs)
	pa := pairs.EvaluateAllPairs(reg, ws, uint64(sc.ID), insulGapRatio, -1, -1)

	finalBacklog := rq.OldBacklog + rq.NewBacklog
	heatOK := (initBuf + genTotal) == (delivTotal + lossTotal + bufLevel)
	retOK := (initBacklog + reqTotal) == (compTotal + defTotal + finalBacklog)
	slotOK := (initFreeSlots + openedTotal) == (usedTotal + idleLostTotal + freeSlots)

	return ScenarioResult{
		Spec:                     sc,
		InitBufHeatUnit:          initBuf,
		GeneratedHeatUnit:        genTotal,
		DeliveredHeatUnit:        delivTotal,
		PipeLossHeatUnit:         lossTotal,
		FinalBufHeatUnit:         bufLevel,
		InternalXferHeatUnit:     internalTotal,
		InitBacklogRetrofitUnit:  initBacklog,
		ReqRetrofitUnit:          reqTotal,
		CompletedRetrofitUnit:    compTotal,
		DeferredRetrofitUnit:     defTotal,
		FinalBacklogRetrofitUnit: finalBacklog,
		InitFreeSlotUnit:         initFreeSlots,
		OpenedSlotUnit:           openedTotal,
		UsedSlotUnit:             usedTotal,
		IdleLostSlotUnit:         idleLostTotal,
		FinalFreeSlotUnit:        freeSlots,
		UnmetHeatUnit:            unmetTotal,
		PeakHeatLoadUnit:         peakLoad,
		RetrofitWaitTick:         float64(rq.OldWaitAccum) / float64(scenarios.NumTicks),
		NewblockWaitTick:         float64(rq.NewWaitAccum) / float64(scenarios.NumTicks),
		ColdWaitTick:             float64(coldWaitAccum) / float64(scenarios.NumTicks),
		NoShowIdleSlotUnit:       noShowTotal,
		SummerIdleSlotUnit:       summerIdleTotal,
		InsulationGapRatio:       insulGapRatio,
		MedianRecoveryTick:       medianRec,
		PairCouplingScore:        pa.CouplingScore,
		ExpectedPairs:            pa.ExpectedPairs,
		ObservedPairs:            pa.ObservedPairs,
		MissingPairs:             pa.MissingPairs,
		SelfPairs:                pa.SelfPairs,
		HeatLedgerOK:             heatOK,
		RetrofitLedgerOK:         retOK,
		SlotLedgerOK:             slotOK,
	}
}

// RunParallel executes specs across `workers` goroutines with static sharding and ordered output.
func RunParallel(reg *registry.Registry, specs []scenarios.ScenarioSpec, workers int) []ScenarioResult {
	if workers < 1 {
		workers = 1
	}
	n := len(specs)
	out := make([]ScenarioResult, n)
	if workers == 1 || n < workers {
		ws := pairs.NewWorkerScratch()
		for i := 0; i < n; i++ {
			out[i] = RunScenario(reg, ws, specs[i], false, nil)
		}
		return out
	}

	var wg sync.WaitGroup
	wg.Add(workers)
	for w := 0; w < workers; w++ {
		start := (n * w) / workers
		end := (n * (w + 1)) / workers
		go func(s, e int) {
			defer wg.Done()
			ws := pairs.NewWorkerScratch()
			for i := s; i < e; i++ {
				out[i] = RunScenario(reg, ws, specs[i], false, nil)
			}
		}(start, end)
	}
	wg.Wait()
	return out
}
