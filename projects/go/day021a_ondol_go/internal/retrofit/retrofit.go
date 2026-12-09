package retrofit

import (
	"math"

	"github.com/Orls967/100QB/go/day021a_ondol_go/internal/heating"
	"github.com/Orls967/100QB/go/day021a_ondol_go/internal/registry"
	"github.com/Orls967/100QB/go/day021a_ondol_go/internal/scenarios"
)

// RetrofitQueueState tracks OldBlocks vs NewBlocks retrofit backlog and wait ticks.
type RetrofitQueueState struct {
	OldBacklog   int64
	NewBacklog   int64
	OldWaitAccum int64
	NewWaitAccum int64
}

// RetrofitStepInput carries inputs for one tick of ScheduleBuildingRetrofit.
type RetrofitStepInput struct {
	Tick            int
	Disruption      uint8
	Capacity        uint8
	Rule            uint8
	Policy          uint8
	PlaceboZeroPath bool
	AvailCrewSlots  int64
	PoissonReq      int
	GammaDurScale   float64
	IsWinter        bool
}

// RetrofitStepOutput reports exact integer retrofit ledger increments and slot usage.
type RetrofitStepOutput struct {
	RequestedRetrofit int64
	CompletedRetrofit int64
	DeferredRetrofit  int64
	SlotsUsedRetrofit int64
	NewBlockWaitInc   int64
	TotalWaitInc      int64
}

// ScheduleBuildingRetrofit processes retrofit audits and insulation installations for one tick.
func ScheduleBuildingRetrofit(in RetrofitStepInput, q *RetrofitQueueState, cs *heating.ClusterState) RetrofitStepOutput {
	_, _, baseDepot, _ := heating.CapacityParams(in.Capacity)
	depotStock := baseDepot

	// D4_InsulationShortage slows material supply during winter 0 [10..120)
	if in.Disruption == 4 && in.Tick >= 10 && in.Tick < 120 {
		depotStock = (depotStock * 55) / 100
	}

	req := int64(in.PoissonReq)
	if req < 1 {
		req = 1
	}
	// Split incoming requests between OldBlocks (60%) and NewBlocks (40%)
	oldReq := (req * 6) / 10
	newReq := req - oldReq
	q.OldBacklog += oldReq
	q.NewBacklog += newReq

	// Available slots for retrofit (capped by depot stock and gamma duration factor)
	maxByDur := int64(math.Round(float64(in.AvailCrewSlots) / math.Max(0.75, in.GammaDurScale)))
	if maxByDur > in.AvailCrewSlots {
		maxByDur = in.AvailCrewSlots
	}
	if maxByDur < 0 {
		maxByDur = 0
	}

	workCap := maxByDur
	if depotStock < workCap {
		workCap = depotStock
	}

	// Policy mechanisms for retrofit scheduling (unless placebo zero-label path)
	oldSharePct := 52
	deferRatePct := 4
	if !in.PlaceboZeroPath {
		switch in.Policy {
		case 2: // POL_2_OldBlockSchedule: centralized old-block schedule starves new-block queue
			oldSharePct = 86
			workCap = (workCap * 138) / 100
		case 5: // POL_5_PrebookRetrofit: pre-booking accelerates queue throughput
			workCap = (workCap * 124) / 100
		case 6: // POL_6_WorstOldPriority: prioritizes worst-insulated OldBlocks
			oldSharePct = 80
		case 7: // POL_7_HeatingSubsidy: unlocks additional retrofit uptake
			workCap = (workCap * 110) / 100
		case 8: // POL_8_PackagePOL2POL3: shared budget scaled 0.78x
			oldSharePct = 78
			workCap = (workCap * 118) / 100
		}
	}

	// Allocation rule adjustments
	if in.Rule == 4 { // RULE_4_OldBlockPriority
		oldSharePct += 10
		if oldSharePct > 90 {
			oldSharePct = 90
		}
	} else if in.Rule == 2 { // RULE_2_WorstInsulationFirst
		oldSharePct += 6
		if oldSharePct > 88 {
			oldSharePct = 88
		}
	}

	if workCap > in.AvailCrewSlots {
		workCap = in.AvailCrewSlots
	}

	oldTarget := (workCap * int64(oldSharePct)) / 100
	newTarget := workCap - oldTarget

	oldDone := oldTarget
	if oldDone > q.OldBacklog {
		oldDone = q.OldBacklog
	}
	remCap := workCap - oldDone
	newDone := newTarget + remCap
	if newDone > q.NewBacklog {
		newDone = q.NewBacklog
	}
	// If newDone left capacity and oldBacklog still has items, fill unless POL_2/POL_6 reserved
	if oldDone+newDone < workCap && q.OldBacklog > oldDone {
		extra := workCap - (oldDone + newDone)
		if extra > q.OldBacklog-oldDone {
			extra = q.OldBacklog - oldDone
		}
		oldDone += extra
	}

	q.OldBacklog -= oldDone
	q.NewBacklog -= newDone
	completed := oldDone + newDone

	// Explicit seasonal/shortage deferrals (removed from active backlog, tracked in deferred_retrofit_unit)
	var deferred int64
	if in.IsWinter || (in.Disruption == 4 && in.Tick >= 10 && in.Tick < 120) {
		defOld := (q.OldBacklog * int64(deferRatePct)) / 100
		defNew := (q.NewBacklog * int64(deferRatePct)) / 100
		q.OldBacklog -= defOld
		q.NewBacklog -= defNew
		deferred = defOld + defNew
	}

	// Completed retrofits reduce building heat-loss coefficient on subsequent ticks!
	if completed > 0 {
		oldDrop := float64(oldDone) * 0.00018
		newDrop := float64(newDone) * 0.00012
		for c := 0; c < registry.NumClusters; c++ {
			cs.OldInsulationGap[c] = math.Max(0.18, cs.OldInsulationGap[c]-oldDrop)
			cs.NewInsulationGap[c] = math.Max(0.12, cs.NewInsulationGap[c]-newDrop)
		}
	}

	// Wait time increments proportional to remaining queue backlog
	totalBacklog := q.OldBacklog + q.NewBacklog
	waitInc := totalBacklog / 12
	newWaitInc := q.NewBacklog / 5
	if !in.PlaceboZeroPath && in.Policy == 5 {
		waitInc = (waitInc * 76) / 100 // POL_5 pre-booking cuts wait time
	}
	if !in.PlaceboZeroPath && (in.Policy == 2 || in.Policy == 6) {
		newWaitInc = (newWaitInc * 135) / 100 // POL_2 / POL_6 extends new-block wait
	}
	if in.Tick >= scenarios.NumTicks {
		waitInc = 0
		newWaitInc = 0
	}

	q.OldWaitAccum += waitInc
	q.NewWaitAccum += newWaitInc

	return RetrofitStepOutput{
		RequestedRetrofit: req,
		CompletedRetrofit: completed,
		DeferredRetrofit:  deferred,
		SlotsUsedRetrofit: completed,
		NewBlockWaitInc:   newWaitInc,
		TotalWaitInc:      waitInc,
	}
}
