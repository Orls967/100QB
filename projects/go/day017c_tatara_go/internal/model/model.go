// Package model runs the 630-tick mine closure, tailings, seepage, and assurance
// simulation with three independent integer ledgers and zero hot-loop allocations.
package model

import (
	"day017c_tatara_go/internal/assurance"
	"day017c_tatara_go/internal/closure"
	"day017c_tatara_go/internal/pairs"
	"day017c_tatara_go/internal/registry"
	"day017c_tatara_go/internal/rng"
	"day017c_tatara_go/internal/scenarios"
	"day017c_tatara_go/internal/seepage"
	"day017c_tatara_go/internal/tailings"
	"math"
)

type WorkerScratch struct {
	Tailings       [registry.NumEntities]int64
	Seepage        [registry.NumEntities]int64
	Assurance      [registry.NumEntities]int64
	Stage          [registry.NumEntities]int
	Progress       [registry.NumEntities]float64
	LagQueues      [registry.NumEntities][seepage.DrainageLagTicks]int64
	ClusterTailGen [registry.NumClusters]float64
	ClusterSeepGen [registry.NumClusters]float64
	EcoFinalTail   [registry.NumEcosystems]int64
	PairState      pairs.PairEntityArrays
	Bitmap         pairs.PairBitmap
}

func NewWorkerScratch(reg *registry.Registry) *WorkerScratch {
	ws := &WorkerScratch{}
	for i, e := range reg.Entities {
		ws.PairState.Cluster[i] = uint8(e.ClusterID)
	}
	return ws
}

type ScenarioMetrics struct {
	ScenarioID                     uint32
	DisturbanceIdx                 int
	TailingsIdx                    int
	SeepageIdx                     int
	CapacityIdx                    int
	RuleIdx                        int
	PolicyID                       int
	TailingsStockUnit              int64
	GeneratedTailingsUnit          int64
	SecuredRemovedTailingsUnit     int64
	UncontrolledReleaseTailings    int64
	GeneratedSeepageUnit           int64
	TreatedSeepageUnit             int64
	ManagedDischargeUnit           int64
	UncontrolledLeakageUnit        int64
	FinalSeepageStockUnit          int64
	SeepageOverflowQueueUnit       int64
	ClosureStageCompletionRatio    float64
	ReclamationCoverUnit           float64
	ClosureWorkWaitTick            float64
	AssuranceContributionCredit    int64
	ClosureSpendingCredit          int64
	ReleasedBondCredit             int64
	PrematureBondReleaseCredit     int64
	EarlyWorkCreditUnit            int64
	FinalAssuranceCredit           int64
	UnfundedObligationCredit       int64
	MeanPairFlux                   float64
	ObservedPairs                  int
	MissingPairs                   int
	SelfPairs                      int
	TailingsLedgerResidual         int64
	SeepageLedgerResidual          int64
	AssuranceLedgerResidual        int64
	EcoFinalTailings               [registry.NumEcosystems]int64
}

type TraceStep struct {
	ScenarioID   uint32
	Tick         int
	TotalTail    int64
	TotalSeep    int64
	TotalAssure  int64
	MeanStage    float64
	UnctrlLeak   int64
}

func RunSingleScenario(
	spec scenarios.ScenarioSpec,
	reg *registry.Registry,
	fg *pairs.FlatOpGraph,
	ws *WorkerScratch,
	placeboZeroLabel bool,
	holeI, holeJ int,
	captureTrace *[]TraceStep,
) ScenarioMetrics {
	effPol := spec.PolicyID
	if placeboZeroLabel {
		effPol = 0
	}
	levers := scenarios.LeversForPolicy(effPol)
	prng := rng.NewXoshiro256Pp(spec.CRNSeed)

	var initTail, initSeep, initAssure int64
	for i, e := range reg.Entities {
		ws.Tailings[i] = e.InitialTailingsUnit
		ws.Seepage[i] = e.InitialSeepageUnit
		ws.Assurance[i] = e.InitialAssuranceUnit
		ws.Stage[i] = 0
		ws.Progress[i] = 0.0
		for k := 0; k < seepage.DrainageLagTicks; k++ {
			ws.LagQueues[i][k] = 0
		}
		initTail += e.InitialTailingsUnit
		initSeep += e.InitialSeepageUnit
		initAssure += e.InitialAssuranceUnit
	}

	var totGenTail, totSecRem, totUnctrlRel int64
	var totGenSeep, totTreated, totManaged, totUnctrlLeak, totOverflow int64
	var totContrib, totSpend, totReleased, totPremature, totEarlyWork, totUnfunded int64
	var sumCover, sumWaitTick float64

	for tick := 0; tick < scenarios.TotalTicks; tick++ {
		cycle := tick / scenarios.TicksPerCycle
		containM, seepM, treatM, closureM, assureM := scenarios.RuleWeights(spec.RuleIdx, cycle)

		for cid := 0; cid < registry.NumClusters; cid++ {
			ws.ClusterTailGen[cid] = tailings.SampleClusterTailingsGen(&prng, spec.TailingsIdx, spec.DisturbanceIdx, tick, cid)
			ws.ClusterSeepGen[cid] = seepage.SampleClusterSeepagePulse(&prng, spec.SeepageIdx, spec.DisturbanceIdx, tick, cid)
		}

		treatOutage := spec.DisturbanceIdx == 2 && tick >= 210 && tick < 250 ||
			(spec.DisturbanceIdx == 9 && tick >= 240 && tick < 280)
		capDelay := spec.DisturbanceIdx == 3 && cycle == 1
		revegFail := spec.DisturbanceIdx == 4 && cycle == 2
		storLoss := spec.DisturbanceIdx == 6 && tick >= 180 && tick < 260
		shortfall := (spec.DisturbanceIdx == 7 && cycle == 1) ||
			(spec.DisturbanceIdx == 9 && tick >= 240 && tick < 300)
		inspOutage := spec.DisturbanceIdx == 8 && tick >= 300 && tick < 330

		var stepLeak int64
		var stepTail, stepSeep, stepAssure int64
		var stepStageSum float64

		for i := 0; i < registry.NumEntities; i++ {
			e := &reg.Entities[i]
			eco := &reg.Ecosystems[e.EcosystemID]
			cid := e.ClusterID

			genT := int64(math.Round(ws.ClusterTailGen[cid] * (0.25 + eco.TailingsGenRate)))
			if genT < 0 {
				genT = 0
			}
			tOut := tailings.RouteTailings(tailings.RouteParams{
				StockUnit:         ws.Tailings[i],
				GeneratedUnit:     genT,
				ClosureStage:      ws.Stage[i],
				CapFactor:         spec.CapacityFactor,
				PriorityAccel:     levers.PriorityClosureAccel,
				ScheduledReclaim:  levers.ScheduledReclaimRemoval,
				ContainMult:       containM,
				StorageLossActive: storLoss,
			})
			ws.Tailings[i] = ws.Tailings[i] + genT - tOut.SecuredRemoved - tOut.UncontrolledRel
			totGenTail += genT
			totSecRem += tOut.SecuredRemoved
			totUnctrlRel += tOut.UncontrolledRel

			genS := int64(math.Round(ws.ClusterSeepGen[cid] * (0.30 + eco.SeepageGenRate)))
			if genS < 0 {
				genS = 0
			}
			// Include previously matured lag queue in seepage stock accounting before step
			slot := tick % seepage.DrainageLagTicks
			maturedBefore := ws.LagQueues[i][slot]
			sOut := seepage.RouteTailingsAndSeepage(seepage.SeepageParams{
				SeepageStock:          ws.Seepage[i],
				GeneratedSeepage:      genS,
				CapFactor:             spec.CapacityFactor,
				TreatmentWeight:       eco.TreatmentCapWeight,
				CollectionBoost:       levers.SeepageCollectionBoost,
				TreatmentRedundancy:   levers.TreatmentRedundancyBoost,
				CapBeforeReveg:        levers.CapBeforeRevegOrder,
				ClosureStage:          ws.Stage[i],
				TreatmentOutageActive: treatOutage,
				SeepMult:              seepM,
				TreatMult:             treatM,
				SharedBudgetCap:       levers.SharedBudgetCap,
				Tick:                  tick,
			}, &ws.LagQueues[i])
			maturedAfter := ws.LagQueues[i][slot]
			ws.Seepage[i] = ws.Seepage[i] + genS + maturedBefore - sOut.TreatedSeepage - sOut.ManagedDischarge - sOut.UncontrolledLeakage - maturedAfter
			totGenSeep += genS
			totTreated += sOut.TreatedSeepage
			totManaged += sOut.ManagedDischarge
			totUnctrlLeak += sOut.UncontrolledLeakage
			totOverflow += sOut.OverflowQueue
			stepLeak += sOut.UncontrolledLeakage

			cOut := closure.AdvanceClosureAndReclamation(closure.ClosureParams{
				Stage:                  ws.Stage[i],
				StageProgress:          ws.Progress[i],
				TailingsStock:          ws.Tailings[i],
				InitialTailings:        e.InitialTailingsUnit,
				IsHighPriority:         e.IsHighPriorityClosure,
				PriorityAccel:          levers.PriorityClosureAccel,
				CapBeforeReveg:         levers.CapBeforeRevegOrder,
				FrequentVerifyDelay:    levers.FrequentVerificationDelay,
				EarlyWorkCreditPenalty: levers.EarlyWorkCreditPenalty,
				ClosureWorkWeight:      eco.ClosureWorkWeight,
				CapFactor:              spec.CapacityFactor,
				ClosureMult:            closureM,
				CappingDelayActive:     capDelay,
				RevegFailureActive:     revegFail,
				InspectionOutageActive: inspOutage,
			})
			ws.Stage[i] = cOut.NewStage
			ws.Progress[i] = cOut.NewProgress
			sumWaitTick += cOut.WaitTickAdded
			if tick == scenarios.TotalTicks-1 {
				sumCover += cOut.ReclaimCoverUnit
			}

			aOut := assurance.ReleaseAssuranceByVerifiedMilestone(assurance.AssuranceParams{
				BalanceCredit:          ws.Assurance[i],
				ObligationCredit:       e.ObligationCreditUnit,
				ClosureStage:           ws.Stage[i],
				MilestoneVerified:      cOut.MilestonePassed,
				PriorityAccel:          levers.PriorityClosureAccel,
				TreatmentRedundancy:    levers.TreatmentRedundancyBoost,
				UpfrontBoost:           levers.UpfrontAssuranceBoost,
				EarlyWorkCreditPenalty: levers.EarlyWorkCreditPenalty,
				FrequentVerifyDelay:    levers.FrequentVerificationDelay,
				AssureMult:             assureM,
				SharedBudgetCap:        levers.SharedBudgetCap,
				ShortfallActive:        shortfall,
				InspectionOutageActive: inspOutage,
				Tick:                   tick,
			})
			ws.Assurance[i] = ws.Assurance[i] + aOut.ContributionsCredit - aOut.ClosureSpending - aOut.ReleasedBond
			totContrib += aOut.ContributionsCredit
			totSpend += aOut.ClosureSpending
			totReleased += aOut.ReleasedBond
			totPremature += aOut.PrematureRelease
			totEarlyWork += aOut.EarlyWorkCredit
			if tick == scenarios.TotalTicks-1 {
				totUnfunded += aOut.UnfundedObligation
			}

			stepTail += ws.Tailings[i]
			stepSeep += ws.Seepage[i]
			stepAssure += ws.Assurance[i]
			stepStageSum += float64(ws.Stage[i]) + ws.Progress[i]
		}

		if captureTrace != nil && (tick%10 == 0 || tick == scenarios.TotalTicks-1) {
			*captureTrace = append(*captureTrace, TraceStep{
				ScenarioID:  spec.ID,
				Tick:        tick,
				TotalTail:   stepTail,
				TotalSeep:   stepSeep,
				TotalAssure: stepAssure,
				MeanStage:   stepStageSum / float64(registry.NumEntities),
				UnctrlLeak:  stepLeak,
			})
		}
	}

	for eid := range ws.EcoFinalTail {
		ws.EcoFinalTail[eid] = 0
	}
	var finalTail, finalSeepStock, finalAssure, stageSum int64
	for i := 0; i < registry.NumEntities; i++ {
		e := reg.Entities[i]
		finalTail += ws.Tailings[i]
		var queuedSum int64
		for k := 0; k < seepage.DrainageLagTicks; k++ {
			queuedSum += ws.LagQueues[i][k]
		}
		finalSeepStock += ws.Seepage[i] + queuedSum
		finalAssure += ws.Assurance[i]
		stageSum += int64(ws.Stage[i])
		ws.EcoFinalTail[e.EcosystemID] += ws.Tailings[i]

		ws.PairState.TailRatio[i] = float64(ws.Tailings[i]) / float64(e.InitialTailingsUnit)
		ws.PairState.StageRatio[i] = (float64(ws.Stage[i]) + ws.Progress[i]) / 4.0
		ws.PairState.SeepRatio[i] = float64(ws.Seepage[i]) / float64(e.InitialSeepageUnit)
	}

	tailRes := (initTail + totGenTail) - (totSecRem + totUnctrlRel + finalTail)
	seepRes := (initSeep + totGenSeep) - (totTreated + totManaged + totUnctrlLeak + finalSeepStock)
	assureRes := (initAssure + totContrib) - (totSpend + totReleased + finalAssure)

	pairSeed := spec.ID / uint32(scenarios.NumPolicies)
	pRes := pairs.EvaluateAllPairs(pairSeed, &ws.PairState, fg, &ws.Bitmap, holeI, holeJ)

	compRatio := float64(stageSum) / float64(registry.NumEntities*4)
	meanWait := sumWaitTick / float64(registry.NumEntities)

	return ScenarioMetrics{
		ScenarioID:                  spec.ID,
		DisturbanceIdx:              spec.DisturbanceIdx,
		TailingsIdx:                 spec.TailingsIdx,
		SeepageIdx:                  spec.SeepageIdx,
		CapacityIdx:                 spec.CapacityIdx,
		RuleIdx:                     spec.RuleIdx,
		PolicyID:                    spec.PolicyID,
		TailingsStockUnit:           finalTail,
		GeneratedTailingsUnit:       totGenTail,
		SecuredRemovedTailingsUnit:  totSecRem,
		UncontrolledReleaseTailings: totUnctrlRel,
		GeneratedSeepageUnit:        totGenSeep,
		TreatedSeepageUnit:          totTreated,
		ManagedDischargeUnit:        totManaged,
		UncontrolledLeakageUnit:     totUnctrlLeak,
		FinalSeepageStockUnit:       finalSeepStock,
		SeepageOverflowQueueUnit:    totOverflow,
		ClosureStageCompletionRatio: compRatio,
		ReclamationCoverUnit:        sumCover,
		ClosureWorkWaitTick:         meanWait,
		AssuranceContributionCredit: totContrib,
		ClosureSpendingCredit:       totSpend,
		ReleasedBondCredit:          totReleased,
		PrematureBondReleaseCredit:  totPremature,
		EarlyWorkCreditUnit:         totEarlyWork,
		FinalAssuranceCredit:        finalAssure,
		UnfundedObligationCredit:    totUnfunded,
		MeanPairFlux:                pRes.MeanPairFlux,
		ObservedPairs:               pRes.ObservedPairs,
		MissingPairs:                pRes.MissingPairs,
		SelfPairs:                   pRes.SelfPairs,
		TailingsLedgerResidual:      tailRes,
		SeepageLedgerResidual:       seepRes,
		AssuranceLedgerResidual:     assureRes,
		EcoFinalTailings:            ws.EcoFinalTail,
	}
}
