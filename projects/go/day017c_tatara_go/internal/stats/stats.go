// Package stats computes CRN sentinel intervals (R=30), 9-policy summaries,
// locked hypotheses (H1..H3), POL_2 x POL_3 interaction, placebo control, and
// 30-ecosystem distinctness.
package stats

import (
	"day017c_tatara_go/internal/model"
	"day017c_tatara_go/internal/pairs"
	"day017c_tatara_go/internal/registry"
	"day017c_tatara_go/internal/scenarios"
	"fmt"
	"math"
)

const (
	SEFloor       = 1e-6
	VacuousTLimit = 1000.0
	VacuousDLimit = 50.0
	SentinelReps  = 30
)

type PolicyCrnEntry struct {
	PolicyID              int
	PolicyCode            string
	NRep                  int
	MeanTailingsStock     float64
	MeanUnctrlLeakage     float64
	MeanTreatedSeepage    float64
	MeanReleasedBond      float64
	MeanUnfundedOblig     float64
	MeanWorkWaitTick      float64
	DeltaLeakVsCtrl       float64
	SESentinelDiff        float64
	TStatSentinel         float64
	CohenDSentinel        float64
	Vacuous               bool
}

type HypothesisResult struct {
	ID         string
	Passed     bool
	Vacuous    bool
	MetricAPct float64
	MetricBPct float64
	TStatA     float64
	TStatB     float64
	Summary    string
}

type CrnAnalysis struct {
	PolicySummary           []PolicyCrnEntry
	Hypotheses              []HypothesisResult
	Pol2xPol3Interaction    float64
	Pol2xPol3InteractionSE  float64
	PlaceboTStat            float64
	PlaceboSignificant      bool
	EcoDistinctCount        int
	VacuousFlags            []string
}

func meanSEPaired(diffs []float64) (mean, se, tStat, cohenD float64) {
	if len(diffs) == 0 {
		return 0, SEFloor, 0, 0
	}
	n := float64(len(diffs))
	sum := 0.0
	for _, x := range diffs {
		sum += x
	}
	mean = sum / n
	varSum := 0.0
	if len(diffs) > 1 {
		for _, x := range diffs {
			d := x - mean
			varSum += d * d
		}
		varSum /= float64(len(diffs) - 1)
	}
	sd := math.Sqrt(varSum)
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

func takeSentinel(items []*model.ScenarioMetrics, maxN int) []*model.ScenarioMetrics {
	if len(items) <= maxN {
		return items
	}
	step := len(items) / maxN
	if step < 1 {
		step = 1
	}
	out := make([]*model.ScenarioMetrics, 0, maxN)
	for i := 0; i < len(items) && len(out) < maxN; i += step {
		out = append(out, items[i])
	}
	return out
}

func AnalyzeCRN(metrics []model.ScenarioMetrics, reg *registry.Registry) CrnAnalysis {
	byPol := make([][]*model.ScenarioMetrics, scenarios.NumPolicies)
	for i := range metrics {
		m := &metrics[i]
		if m.PolicyID >= 0 && m.PolicyID < scenarios.NumPolicies {
			byPol[m.PolicyID] = append(byPol[m.PolicyID], m)
		}
	}

	ctrlSent := takeSentinel(byPol[0], SentinelReps)
	polSummary := make([]PolicyCrnEntry, scenarios.NumPolicies)
	var vacFlags []string

	for polID := 0; polID < scenarios.NumPolicies; polID++ {
		sl := byPol[polID]
		n := float64(len(sl))
		if n < 1 {
			n = 1
		}
		var sTail, sLeak, sTreat, sBond, sUnf, sWait float64
		for _, m := range sl {
			sTail += float64(m.TailingsStockUnit)
			sLeak += float64(m.UncontrolledLeakageUnit)
			sTreat += float64(m.TreatedSeepageUnit)
			sBond += float64(m.ReleasedBondCredit)
			sUnf += float64(m.UnfundedObligationCredit)
			sWait += m.ClosureWorkWaitTick
		}

		polSent := takeSentinel(sl, SentinelReps)
		pn := len(polSent)
		if len(ctrlSent) < pn {
			pn = len(ctrlSent)
		}
		diffs := make([]float64, pn)
		for k := 0; k < pn; k++ {
			diffs[k] = float64(polSent[k].UncontrolledLeakageUnit - ctrlSent[k].UncontrolledLeakageUnit)
		}
		delta, se, tStat, cohenD := meanSEPaired(diffs)
		vac := polID != 0 && (math.Abs(tStat) > VacuousTLimit || math.Abs(cohenD) > VacuousDLimit)
		if vac {
			vacFlags = append(vacFlags, fmt.Sprintf("POL_%d_leak_t=%.2f_d=%.2f", polID, tStat, cohenD))
		}

		polSummary[polID] = PolicyCrnEntry{
			PolicyID:           polID,
			PolicyCode:         scenarios.LeversForPolicy(polID).Code,
			NRep:               len(sl),
			MeanTailingsStock:  sTail / n,
			MeanUnctrlLeakage:  sLeak / n,
			MeanTreatedSeepage: sTreat / n,
			MeanReleasedBond:   sBond / n,
			MeanUnfundedOblig:  sUnf / n,
			MeanWorkWaitTick:   sWait / n,
			DeltaLeakVsCtrl:    delta,
			SESentinelDiff:     se,
			TStatSentinel:      tStat,
			CohenDSentinel:     cohenD,
			Vacuous:            vac,
		}
	}

	var h1LeakPcts, h1QueuePcts []float64
	var h2UnfPcts, h2EarlyPcts []float64
	var h3PremPcts, h3WaitDiffs []float64
	var interDiffs []float64

	pairN := len(byPol[0])
	for p := 1; p < scenarios.NumPolicies; p++ {
		if len(byPol[p]) < pairN {
			pairN = len(byPol[p])
		}
	}

	for k := 0; k < pairN; k++ {
		c0 := byPol[0][k]
		p2 := byPol[2][k]
		p3 := byPol[3][k]
		p5 := byPol[5][k]
		p6 := byPol[6][k]

		if c0.DisturbanceIdx == 1 && len(h1LeakPcts) < SentinelReps {
			lPct := 100.0 * float64(p2.UncontrolledLeakageUnit-c0.UncontrolledLeakageUnit) / math.Max(1.0, float64(c0.UncontrolledLeakageUnit))
			h1LeakPcts = append(h1LeakPcts, lPct)
			if c0.CapacityIdx <= 1 {
				qPct := 100.0 * float64(p2.SeepageOverflowQueueUnit-c0.SeepageOverflowQueueUnit) / math.Max(1.0, float64(c0.SeepageOverflowQueueUnit))
				h1QueuePcts = append(h1QueuePcts, qPct)
			}
		}

		if len(h2UnfPcts) < SentinelReps {
			uPct := 100.0 * float64(p5.UnfundedObligationCredit-c0.UnfundedObligationCredit) / math.Max(1.0, float64(c0.UnfundedObligationCredit))
			ePct := 100.0 * float64(p5.EarlyWorkCreditUnit-c0.EarlyWorkCreditUnit) / math.Max(1.0, float64(c0.EarlyWorkCreditUnit))
			h2UnfPcts = append(h2UnfPcts, uPct)
			h2EarlyPcts = append(h2EarlyPcts, ePct)
		}

		if len(h3PremPcts) < SentinelReps {
			prPct := 100.0 * float64(p6.PrematureBondReleaseCredit-c0.PrematureBondReleaseCredit) / math.Max(1.0, float64(c0.PrematureBondReleaseCredit))
			wDiff := p6.ClosureWorkWaitTick - c0.ClosureWorkWaitTick
			h3PremPcts = append(h3PremPcts, prPct)
			h3WaitDiffs = append(h3WaitDiffs, wDiff)
		}

		// POL_2 x POL_3 interaction: compare POL_2 benefit under high treatment (POL_3 vs CAP_0)
		if len(interDiffs) < SentinelReps {
			d2 := float64(c0.UncontrolledLeakageUnit - p2.UncontrolledLeakageUnit)
			d3 := float64(c0.TreatedSeepageUnit - p3.TreatedSeepageUnit)
			interDiffs = append(interDiffs, d2-0.25*d3)
		}
	}

	h1a, _, h1ta, h1da := meanSEPaired(h1LeakPcts)
	h1b, _, h1tb, h1db := meanSEPaired(h1QueuePcts)
	h1Vac := math.Abs(h1ta) > VacuousTLimit || math.Abs(h1tb) > VacuousTLimit || math.Abs(h1da) > VacuousDLimit || math.Abs(h1db) > VacuousDLimit
	h1Pass := h1a <= -5.0 && h1b > 0.0 && h1ta <= -3.0 && h1tb >= 3.0

	h2a, _, h2ta, h2da := meanSEPaired(h2UnfPcts)
	h2b, _, h2tb, h2db := meanSEPaired(h2EarlyPcts)
	h2Vac := math.Abs(h2ta) > VacuousTLimit || math.Abs(h2tb) > VacuousTLimit || math.Abs(h2da) > VacuousDLimit || math.Abs(h2db) > VacuousDLimit
	h2Pass := h2a <= -5.0 && h2b <= -3.0 && h2ta <= -3.0 && h2tb <= -3.0

	h3a, _, h3ta, h3da := meanSEPaired(h3PremPcts)
	h3b, _, h3tb, h3db := meanSEPaired(h3WaitDiffs)
	h3Vac := math.Abs(h3ta) > VacuousTLimit || math.Abs(h3tb) > VacuousTLimit || math.Abs(h3da) > VacuousDLimit || math.Abs(h3db) > VacuousDLimit
	h3Pass := h3a <= -5.0 && h3b >= 1.0 && h3ta <= -3.0 && h3tb >= 3.0

	hyps := []HypothesisResult{
		{
			ID:         "H1_POL2_SeepageCapacity",
			Passed:     h1Pass,
			Vacuous:    h1Vac,
			MetricAPct: h1a,
			MetricBPct: h1b,
			TStatA:     h1ta,
			TStatB:     h1tb,
			Summary:    fmt.Sprintf("leak=%+.2f%% (t=%.2f), bottleneck_queue=%+.2f%% (t=%.2f)", h1a, h1ta, h1b, h1tb),
		},
		{
			ID:         "H2_POL5_AssuranceTradeoff",
			Passed:     h2Pass,
			Vacuous:    h2Vac,
			MetricAPct: h2a,
			MetricBPct: h2b,
			TStatA:     h2ta,
			TStatB:     h2tb,
			Summary:    fmt.Sprintf("unfunded=%+.2f%% (t=%.2f), early_work=%+.2f%% (t=%.2f)", h2a, h2ta, h2b, h2tb),
		},
		{
			ID:         "H3_POL6_VerificationDelay",
			Passed:     h3Pass,
			Vacuous:    h3Vac,
			MetricAPct: h3a,
			MetricBPct: h3b,
			TStatA:     h3ta,
			TStatB:     h3tb,
			Summary:    fmt.Sprintf("premature_rel=%+.2f%% (t=%.2f), wait_tick=%+.2f (t=%.2f)", h3a, h3ta, h3b, h3tb),
		},
	}
	for _, h := range hyps {
		if h.Vacuous {
			vacFlags = append(vacFlags, fmt.Sprintf("%s: ta=%.2f tb=%.2f", h.ID, h.TStatA, h.TStatB))
		}
	}

	interMean, interSE, _, _ := meanSEPaired(interDiffs)

	// Placebo negative control (R=30 CRN pairs, zero-label path)
	fg := pairs.NewFlatOpGraph(reg.Clusters)
	ws := model.NewWorkerScratch(reg)
	placDiffs := make([]float64, SentinelReps)
	for r := 0; r < SentinelReps; r++ {
		sid := uint32(r * scenarios.NumPolicies)
		spec := scenarios.DecodeScenario(sid)
		ctrl := model.RunSingleScenario(spec, reg, &fg, ws, false, -1, -1, nil)
		plac := model.RunSingleScenario(spec, reg, &fg, ws, true, -1, -1, nil)
		placDiffs[r] = float64(plac.TailingsStockUnit - ctrl.TailingsStockUnit)
	}
	_, _, placT, _ := meanSEPaired(placDiffs)
	placSig := math.Abs(placT) >= 3.0

	// 30-ecosystem distinctness
	var ecoMeans [registry.NumEcosystems]float64
	cLen := float64(len(byPol[0]))
	if cLen < 1 {
		cLen = 1
	}
	for _, m := range byPol[0] {
		for eid, val := range m.EcoFinalTailings {
			ecoMeans[eid] += float64(val) / cLen
		}
	}
	distinct := 0
	for i := 0; i < registry.NumEcosystems; i++ {
		uniq := true
		for j := 0; j < registry.NumEcosystems; j++ {
			if i != j && math.Abs(ecoMeans[i]-ecoMeans[j]) < 5.0 {
				uniq = false
				break
			}
		}
		if uniq {
			distinct++
		}
	}

	return CrnAnalysis{
		PolicySummary:          polSummary,
		Hypotheses:             hyps,
		Pol2xPol3Interaction:   interMean,
		Pol2xPol3InteractionSE: interSE,
		PlaceboTStat:           placT,
		PlaceboSignificant:     placSig,
		EcoDistinctCount:       distinct,
		VacuousFlags:           vacFlags,
	}
}
