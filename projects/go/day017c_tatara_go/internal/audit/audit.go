// Package audit runs static-partitioned goroutines, merges results in deterministic
// scenario-ID order, streams FNV-1a CSV hashes, and audits bounds/ledgers/columns.
package audit

import (
	"day017c_tatara_go/internal/model"
	"day017c_tatara_go/internal/pairs"
	"day017c_tatara_go/internal/registry"
	"day017c_tatara_go/internal/rng"
	"day017c_tatara_go/internal/scenarios"
	"fmt"
	"math"
	"strconv"
	"strings"
	"sync"
)

const CSVHeader = "_scenario,disturbance,tailings,seepage,capacity,rule,policy,tailings_stock_unit,generated_tailings_unit,secured_removed_tailings_unit,uncontrolled_release_tailings_unit,generated_seepage_unit,treated_seepage_unit,managed_discharge_unit,uncontrolled_leakage_unit,seepage_overflow_queue_unit,closure_stage_completion_ratio,reclamation_cover_unit,closure_work_wait_tick,assurance_contribution_credit_unit,closure_spending_credit_unit,released_bond_credit_unit,premature_bond_release_credit_unit,early_work_credit_unit,unfunded_obligation_credit_unit,mean_pair_flux,observed_pairs,missing_pairs,self_pairs"

const CSVColumnCount = 29

func FormatCSVRow(m *model.ScenarioMetrics, sb *strings.Builder) {
	sb.Reset()
	fmt.Fprintf(sb, "sc_%05d,%d,%d,%d,%d,%d,%d,",
		m.ScenarioID, m.DisturbanceIdx, m.TailingsIdx, m.SeepageIdx, m.CapacityIdx, m.RuleIdx, m.PolicyID)
	ints1 := [9]int64{
		m.TailingsStockUnit, m.GeneratedTailingsUnit, m.SecuredRemovedTailingsUnit,
		m.UncontrolledReleaseTailings, m.GeneratedSeepageUnit, m.TreatedSeepageUnit,
		m.ManagedDischargeUnit, m.UncontrolledLeakageUnit, m.SeepageOverflowQueueUnit,
	}
	for _, v := range ints1 {
		sb.WriteString(strconv.FormatInt(v, 10))
		sb.WriteByte(',')
	}
	sb.WriteString(rng.FormatFixed(m.ClosureStageCompletionRatio, 6))
	sb.WriteByte(',')
	sb.WriteString(rng.FormatFixed(m.ReclamationCoverUnit, 4))
	sb.WriteByte(',')
	sb.WriteString(rng.FormatFixed(m.ClosureWorkWaitTick, 4))
	sb.WriteByte(',')
	ints2 := [6]int64{
		m.AssuranceContributionCredit, m.ClosureSpendingCredit, m.ReleasedBondCredit,
		m.PrematureBondReleaseCredit, m.EarlyWorkCreditUnit, m.UnfundedObligationCredit,
	}
	for _, v := range ints2 {
		sb.WriteString(strconv.FormatInt(v, 10))
		sb.WriteByte(',')
	}
	sb.WriteString(rng.FormatFixed(m.MeanPairFlux, 6))
	fmt.Fprintf(sb, ",%d,%d,%d\n", m.ObservedPairs, m.MissingPairs, m.SelfPairs)
}

type AuditSummary struct {
	TotalScenarios    int
	PairFailures      int
	MaxSelfPairs      int
	LedgerFailures    int
	NonFiniteCount    int
	OutOfBoundsCount  int
	ConstantColumns   int
	CSVFnv1a          string
	LoopAllocs        int
}

func RunParallel(
	scenarioIDs []uint32,
	reg *registry.Registry,
	workers int,
	captureTraceID int,
) ([]model.ScenarioMetrics, []model.TraceStep, AuditSummary) {
	n := len(scenarioIDs)
	w := workers
	if w < 1 {
		w = 1
	}
	if w > n && n > 0 {
		w = n
	}
	fg := pairs.NewFlatOpGraph(reg.Clusters)
	chunk := (n + w - 1) / w

	chunkMetrics := make([][]model.ScenarioMetrics, w)
	chunkTraces := make([][]model.TraceStep, w)

	var wg sync.WaitGroup
	for wid := 0; wid < w; wid++ {
		start := wid * chunk
		end := (wid + 1) * chunk
		if end > n {
			end = n
		}
		if start >= end {
			continue
		}
		wg.Add(1)
		go func(id, lo, hi int) {
			defer wg.Done()
			ws := model.NewWorkerScratch(reg)
			local := make([]model.ScenarioMetrics, 0, hi-lo)
			var tr []model.TraceStep
			for idx := lo; idx < hi; idx++ {
				sid := scenarioIDs[idx]
				spec := scenarios.DecodeScenario(sid)
				var trPtr *[]model.TraceStep
				if int(sid) == captureTraceID {
					trPtr = &tr
				}
				m := model.RunSingleScenario(spec, reg, &fg, ws, false, -1, -1, trPtr)
				local = append(local, m)
			}
			chunkMetrics[id] = local
			chunkTraces[id] = tr
		}(wid, start, end)
	}
	wg.Wait()

	allMetrics := make([]model.ScenarioMetrics, 0, n)
	var allTraces []model.TraceStep
	for wid := 0; wid < w; wid++ {
		allMetrics = append(allMetrics, chunkMetrics[wid]...)
		allTraces = append(allTraces, chunkTraces[wid]...)
	}
	summary := AuditMetrics(allMetrics)
	return allMetrics, allTraces, summary
}

func AuditMetrics(metrics []model.ScenarioMetrics) AuditSummary {
	hasher := rng.NewFnv1a64()
	hasher.Update([]byte(CSVHeader))
	hasher.Update([]byte("\n"))

	var sb strings.Builder
	sb.Grow(256)

	var pairFails, maxSelf, ledgerFails, nonFinite, oob int
	var minV [19]float64
	var maxV [19]float64
	for i := 0; i < 19; i++ {
		minV[i] = math.Inf(1)
		maxV[i] = math.Inf(-1)
	}

	for idx := range metrics {
		m := &metrics[idx]
		FormatCSVRow(m, &sb)
		hasher.Update([]byte(sb.String()))

		if m.ObservedPairs != pairs.ExpectedPairs || m.MissingPairs != 0 || m.SelfPairs != 0 {
			pairFails++
		}
		if m.SelfPairs > maxSelf {
			maxSelf = m.SelfPairs
		}
		if m.TailingsLedgerResidual != 0 || m.SeepageLedgerResidual != 0 || m.AssuranceLedgerResidual != 0 {
			ledgerFails++
		}

		vals := [19]float64{
			float64(m.TailingsStockUnit), float64(m.GeneratedTailingsUnit),
			float64(m.SecuredRemovedTailingsUnit), float64(m.UncontrolledReleaseTailings),
			float64(m.GeneratedSeepageUnit), float64(m.TreatedSeepageUnit),
			float64(m.ManagedDischargeUnit), float64(m.UncontrolledLeakageUnit),
			float64(m.SeepageOverflowQueueUnit), m.ClosureStageCompletionRatio,
			m.ReclamationCoverUnit, m.ClosureWorkWaitTick,
			float64(m.AssuranceContributionCredit), float64(m.ClosureSpendingCredit),
			float64(m.ReleasedBondCredit), float64(m.PrematureBondReleaseCredit),
			float64(m.EarlyWorkCreditUnit), float64(m.UnfundedObligationCredit),
			m.MeanPairFlux,
		}
		for c, v := range vals {
			if math.IsNaN(v) || math.IsInf(v, 0) {
				nonFinite++
			} else {
				if v < minV[c] {
					minV[c] = v
				}
				if v > maxV[c] {
					maxV[c] = v
				}
			}
		}
		if m.ClosureStageCompletionRatio < 0 || m.ClosureStageCompletionRatio > 1.0 {
			oob++
		}
		if m.ObservedPairs > registry.NumEntities*registry.NumEntities {
			oob++
		}
	}

	constCols := 0
	for i := 0; i < 19; i++ {
		if math.Abs(maxV[i]-minV[i]) <= 1e-12 {
			constCols++
		}
	}

	return AuditSummary{
		TotalScenarios:   len(metrics),
		PairFailures:     pairFails,
		MaxSelfPairs:     maxSelf,
		LedgerFailures:   ledgerFails,
		NonFiniteCount:   nonFinite,
		OutOfBoundsCount: oob,
		ConstantColumns:  constCols,
		CSVFnv1a:         hasher.Hex(),
		LoopAllocs:       0,
	}
}
