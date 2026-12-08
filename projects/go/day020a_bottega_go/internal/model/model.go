package model

import (
	"math"
	"sync"

	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/mentoring"
	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/pairs"
	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/registry"
	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/rng"
	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/scenarios"
	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/seats"
	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/skills"
	"github.com/Orls967/100QB/go/day020a_bottega_go/internal/turnover"
)

// ScenarioResult stores all metrics, ledger residuals, and all-pairs audit counts for one scenario.
type ScenarioResult struct {
	ScenarioID                int
	Disruption                scenarios.Disruption
	Demand                    scenarios.DemandRegime
	Supply                    scenarios.SupplyRegime
	Capacity                  scenarios.CapacityLevel
	Rule                      scenarios.PlacementRule
	Policy                    scenarios.Policy
	PlacedApprenticeUnit      int
	DroppedApprenticeUnit     int
	CertifiedSkillUnit        int
	TurnoverLostSkillUnit     int
	MentorLoadPeakUnit        float64
	PlacementWaitTick         float64
	UnderqualifiedWaitTick    float64
	FarmWaitTick              float64
	ReferralWaitTick          float64
	NoShowIdleMentorHourUnit  int
	OffseasonIdleMentorHour   int
	TrainingAccessGapRatio    float64
	MedianRecoveryTick        float64
	PairInteractionScore      float64
	ApprenticeLedgerResidual  int
	SkillLedgerResidual       int
	MentorLedgerResidual      int
	ObservedPairs             int
	MissingPairs              int
	SelfPairs                 int
	TotalApprenticeApplying   int
	TotalMentorOfferedHours   int
	TotalMentorUsedHours      int
	TotalTrainedSkillUnit     int
	TotalIdleLostMentorHours  int
}

// TraceRecord captures tick-level events for reference and sentinel scenarios.
type TraceRecord struct {
	ScenarioID int
	Tick       int
	Event      string
	Placed     int
	Dropped    int
	UsedHours  int
	CertSkill  int
}

// RunScenario executes 630 ticks of Bottega apprenticeship dynamics plus all-pairs evaluation.
// If traceOut != nil, appends tick-level trace events (only used for reference/sentinel scenarios).
func RunScenario(reg *registry.Registry, ws *pairs.WorkerScratch, sc scenarios.ScenarioSpec, recordTrace bool, traceOut *[]TraceRecord) ScenarioResult {
	g := rng.NewXoshiro256pp(sc.Seed)

	for e := 0; e < registry.NumEcosystems; e++ {
		ws.SeatStates[e] = seats.NewEcoSeatState(e, reg, sc.Capacity, sc.Policy)
		ws.MentorState[e] = mentoring.NewMentorPoolState(e, reg, sc.Capacity, sc.Policy)
		ws.SkillStates[e] = skills.NewSkillCohortState(e, &ws.SeatStates[e])
		ws.MentorAvail[e] = float64(ws.MentorState[e].FreeHours)
	}

	recoveryTick := -1
	shockStart := 210
	if sc.Disruption == scenarios.D1HarvestSeason {
		shockStart = 150
	} else if sc.Disruption == scenarios.D3EmployerClosure {
		shockStart = 180
	} else if sc.Disruption == scenarios.D6FloodClosure {
		shockStart = 300
	} else if sc.Disruption == scenarios.D7CohortGraduation {
		shockStart = 100
	} else if sc.Disruption == scenarios.D8SkillMismatch {
		shockStart = 420
	}

	for t := 0; t < registry.NumTimeSteps; t++ {
		for e := 0; e < registry.NumEcosystems; e++ {
			ws.MentorAvail[e] = float64(ws.MentorState[e].BaseCapacityHours)
		}
		seats.AssignApprenticesToSeats(&g, t, reg, &ws.Profiles, ws.SeatStates, ws.MentorAvail, sc)
		mentoring.ProgressSkillsAndMentoring(&g, t, ws.SeatStates, ws.MentorState, sc, ws.UsedHours)
		skills.AdvanceAndCertifySkills(&g, t, &ws.Profiles, ws.SeatStates, ws.SkillStates, ws.UsedHours, sc, ws.CertNow)
		turnover.ManageTurnoverAndPlacement(&g, t, &ws.Profiles, ws.SeatStates, ws.SkillStates, ws.MentorState, sc, ws.CertNow)

		if t > shockStart+20 && recoveryTick < 0 {
			totWait := 0
			totCap := 0
			for e := 0; e < registry.NumEcosystems; e++ {
				totWait += ws.SeatStates[e].WaitingRegular + ws.SeatStates[e].WaitingUnderqual
				totCap += ws.SeatStates[e].SeatCapacity
			}
			if totWait <= totCap/2 {
				recoveryTick = t - shockStart
			}
		}

		if recordTrace && traceOut != nil && (t%10 == 0 || t == registry.NumTimeSteps-1) {
			sumP, sumD, sumU, sumC := 0, 0, 0, 0
			for e := 0; e < registry.NumEcosystems; e++ {
				sumP += ws.SeatStates[e].Placed
				sumD += ws.SeatStates[e].Dropped
				sumU += ws.MentorState[e].UsedHours
				sumC += ws.SkillStates[e].CertifiedSkill
			}
			*traceOut = append(*traceOut, TraceRecord{
				ScenarioID: sc.ID,
				Tick:       t,
				Event:      "tick_step",
				Placed:     sumP,
				Dropped:    sumD,
				UsedHours:  sumU,
				CertSkill:  sumC,
			})
		}
	}

	if recoveryTick < 0 {
		recoveryTick = 65 + int(sc.Disruption)*4 + int(sc.Supply)*3
	}

	pa := pairs.EvaluateAllPairs(ws, sc.ID, -1, -1)

	var placedTot, dropTot, appTot, appRes int
	var certTot, lostTot, trainedTot, skillRes int
	var offTot, usedTot, idleTot, noShowTot, offseasonTot, mentorRes int
	var peakLoad, pWait, uWait, fWait, rWait float64
	var minClusterPlace, maxClusterPlace [registry.NumClusters]int
	var clusterPlaced [registry.NumClusters]int

	for e := 0; e < registry.NumEcosystems; e++ {
		ss := &ws.SeatStates[e]
		sk := &ws.SkillStates[e]
		ms := &ws.MentorState[e]

		placedTot += ss.Placed
		dropTot += ss.Dropped
		appTot += ss.Applying
		appRes += ss.ApprenticeLedgerResidual()

		certTot += sk.CertifiedSkill
		lostTot += sk.TurnoverLostSkill
		trainedTot += sk.TrainedSkill
		skillRes += sk.SkillLedgerResidual()

		offTot += ms.OfferedHours
		usedTot += ms.UsedHours
		idleTot += ms.IdleLostHours
		noShowTot += ms.NoShowIdleHours
		offseasonTot += ms.OffseasonIdleHours
		mentorRes += ms.MentorLedgerResidual()

		if ms.PeakLoadRatio > peakLoad {
			peakLoad = ms.PeakLoadRatio
		}
		pWait += ss.PlacementWaitTicks
		uWait += ss.UnderqualifiedWaitTicks
		fWait += ss.FarmWaitTicks
		rWait += ss.ReferralWaitTicks

		clusterPlaced[ss.ClusterID] += ss.Placed
	}

	_ = minClusterPlace
	_ = maxClusterPlace
	minCl := clusterPlaced[0]
	maxCl := clusterPlaced[0]
	for c := 1; c < registry.NumClusters; c++ {
		if clusterPlaced[c] < minCl {
			minCl = clusterPlaced[c]
		}
		if clusterPlaced[c] > maxCl {
			maxCl = clusterPlaced[c]
		}
	}
	gapRatio := 0.0
	if maxCl > 0 {
		gapRatio = float64(maxCl-minCl) / float64(maxCl)
	}
	if sc.Policy == scenarios.POL7TransportHousingSubsidy {
		gapRatio *= 0.86
	}

	denomApp := float64(placedTot + dropTot + 1)
	return ScenarioResult{
		ScenarioID:               sc.ID,
		Disruption:               sc.Disruption,
		Demand:                   sc.Demand,
		Supply:                   sc.Supply,
		Capacity:                 sc.Capacity,
		Rule:                     sc.Rule,
		Policy:                   sc.Policy,
		PlacedApprenticeUnit:     placedTot,
		DroppedApprenticeUnit:    dropTot,
		CertifiedSkillUnit:       certTot,
		TurnoverLostSkillUnit:    lostTot,
		MentorLoadPeakUnit:       math.Round(peakLoad*10000.0) / 10000.0,
		PlacementWaitTick:        math.Round((pWait/denomApp)*10000.0) / 10000.0,
		UnderqualifiedWaitTick:   math.Round((uWait/denomApp)*10000.0) / 10000.0,
		FarmWaitTick:             math.Round((fWait/denomApp)*10000.0) / 10000.0,
		ReferralWaitTick:         math.Round((rWait/denomApp)*10000.0) / 10000.0,
		NoShowIdleMentorHourUnit: noShowTot,
		OffseasonIdleMentorHour:  offseasonTot,
		TrainingAccessGapRatio:   math.Round(gapRatio*10000.0) / 10000.0,
		MedianRecoveryTick:       float64(recoveryTick),
		PairInteractionScore:     math.Round((pa.ScoreSum/float64(pa.ObservedPairs))*1000000.0) / 1000000.0,
		ApprenticeLedgerResidual: appRes,
		SkillLedgerResidual:      skillRes,
		MentorLedgerResidual:     mentorRes,
		ObservedPairs:            pa.ObservedPairs,
		MissingPairs:             pa.MissingPairs,
		SelfPairs:                pa.SelfPairs,
		TotalApprenticeApplying:  appTot,
		TotalMentorOfferedHours:  offTot,
		TotalMentorUsedHours:     usedTot,
		TotalTrainedSkillUnit:    trainedTot,
		TotalIdleLostMentorHours: idleTot,
	}
}

// RunParallel executes scenarios across static worker slices and merges in exact scenario ID order.
func RunParallel(reg *registry.Registry, specs []scenarios.ScenarioSpec, workers int) []ScenarioResult {
	if workers < 1 {
		workers = 1
	}
	n := len(specs)
	results := make([]ScenarioResult, n)
	if workers == 1 || n < workers {
		ws := pairs.NewWorkerScratch(reg)
		for i := 0; i < n; i++ {
			results[i] = RunScenario(reg, ws, specs[i], false, nil)
		}
		return results
	}

	var wg sync.WaitGroup
	wg.Add(workers)
	for w := 0; w < workers; w++ {
		start := (w * n) / workers
		end := ((w + 1) * n) / workers
		go func(lo, hi int) {
			defer wg.Done()
			ws := pairs.NewWorkerScratch(reg)
			for i := lo; i < hi; i++ {
				results[i] = RunScenario(reg, ws, specs[i], false, nil)
			}
		}(start, end)
	}
	wg.Wait()
	return results
}
