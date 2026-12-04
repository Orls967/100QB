package stats

import (
	"math"
	"sort"

	"github.com/Orls967/100QB/go/day016c_dugnad_go/internal/dispatch"
	"github.com/Orls967/100QB/go/day016c_dugnad_go/internal/pairs"
	"github.com/Orls967/100QB/go/day016c_dugnad_go/internal/registry"
	"github.com/Orls967/100QB/go/day016c_dugnad_go/internal/scenarios"
)

const (
	CRNReplications = 30
	SEFloor         = 1e-6
)

// PolicyCRNEntry summarizes one policy across R=30 CRN replications vs POL_0_Control.
type PolicyCRNEntry struct {
	Policy            string  `json:"policy"`
	MeanCompletion    float64 `json:"mean_completion_ratio"`
	MeanQueued        float64 `json:"mean_queued_ratio"`
	MeanFatigueUnav   float64 `json:"mean_fatigue_unavail_ratio"`
	MeanActivation    float64 `json:"mean_activation_tick"`
	MeanInterCluster  float64 `json:"mean_intercluster_share"`
	CI95              float64 `json:"ci95"`
	DiffVsCtrl        float64 `json:"diff_vs_ctrl"`
	SE                float64 `json:"se"`
	TStat             float64 `json:"t_stat"`
	EffectSize        float64 `json:"effect_size"`
	Ge3SE             bool    `json:"ge_3se"`
	IsHampa           bool    `json:"is_hampa"`
}

// HypothesisResult records a single pre-locked hypothesis or interaction/placebo test.
type HypothesisResult struct {
	ID          string  `json:"id"`
	Description string  `json:"description"`
	Metric      string  `json:"metric"`
	Diff        float64 `json:"diff"`
	SE          float64 `json:"se"`
	TStat       float64 `json:"t_stat"`
	EffectSize  float64 `json:"effect_size"`
	Passed      bool    `json:"passed"`
	IsHampa     bool    `json:"is_hampa"`
	Detail      string  `json:"detail"`
}

// CRNSummary holds all policy contrasts, hypotheses, interaction test, and placebo result.
type CRNSummary struct {
	Policies    [9]PolicyCRNEntry
	Hypotheses  []HypothesisResult
	Interaction HypothesisResult
	Placebo     HypothesisResult
	LiveLevers  int
}

func pairedStats(diffs []float64) (mean, se, tStat, d, ci95 float64, hampa bool) {
	n := float64(len(diffs))
	var sum float64
	for _, v := range diffs {
		sum += v
	}
	mean = sum / n
	var ss float64
	for _, v := range diffs {
		dv := v - mean
		ss += dv * dv
	}
	sd := math.Sqrt(ss / (n - 1.0))
	se = sd / math.Sqrt(n)
	if se < SEFloor {
		se = SEFloor
	}
	tStat = mean / se
	if sd < SEFloor {
		d = mean / SEFloor
	} else {
		d = mean / sd
	}
	ci95 = 1.96 * se
	if math.Abs(tStat) > 1e3 || math.Abs(d) > 50.0 {
		hampa = true
	}
	return mean, se, tStat, d, ci95, hampa
}

// EvaluateCRN runs R=30 independent CRN replications across all 9 policies + placebo.
func EvaluateCRN(reg *registry.Registry) CRNSummary {
	var sum CRNSummary
	// Per-policy, per-replication metric arrays
	var comp [9][CRNReplications]float64
	var queued [9][CRNReplications]float64
	var fatUnav [9][CRNReplications]float64
	var actTick [9][CRNReplications]float64
	var interSh [9][CRNReplications]float64

	var placComp [CRNReplications]float64

	ws := &pairs.Workspace{}
	for r := 0; r < CRNReplications; r++ {
		disIdx := uint8(r % 10)
		if r%3 == 0 {
			disIdx = 3 // CrossClusterBurst weighted for burst testing
		}
		fatIdx := uint8((r*3 + 2) % 9)
		arrIdx := uint8((r*2 + 2) % 5)
		capIdx := uint8(r % 4)
		ruleIdx := uint8(r % 6)
		seedOff := uint64(r+1) * 0x517CC1B727220A95

		for p := uint8(0); p < 9; p++ {
			scID := (((((uint32(disIdx)*9+uint32(fatIdx))*5+uint32(arrIdx))*4+uint32(capIdx))*6+uint32(ruleIdx))*9 + uint32(p))
			res := scenarios.RunOne(ws, reg, scenarios.ScenarioParams{
				ScID:       scID,
				DisIdx:     disIdx,
				FatIdx:     fatIdx,
				ArrIdx:     arrIdx,
				CapIdx:     capIdx,
				RuleIdx:    ruleIdx,
				PolIdx:     p,
				SeedOffset: seedOff,
			}, -1)
			comp[p][r] = res.CompletionRatio
			queued[p][r] = res.QueuedRatio
			fatUnav[p][r] = res.FatigueUnavailRat
			actTick[p][r] = res.ActivationMedTick
			interSh[p][r] = res.InterClusterShare
		}

		// Placebo: identical PRNG stream & consumption order as POL_0, only label permuted
		sc0 := (((((uint32(disIdx)*9+uint32(fatIdx))*5+uint32(arrIdx))*4+uint32(capIdx))*6+uint32(ruleIdx))*9 + 0)
		pRes := scenarios.RunOne(ws, reg, scenarios.ScenarioParams{
			ScID:       sc0,
			DisIdx:     disIdx,
			FatIdx:     fatIdx,
			ArrIdx:     arrIdx,
			CapIdx:     capIdx,
			RuleIdx:    ruleIdx,
			PolIdx:     uint8((r + 1) % 9),
			SeedOffset: seedOff,
			IsPlacebo:  true,
		}, -1)
		placComp[r] = pRes.CompletionRatio
	}

	var diffsComp [CRNReplications]float64
	var diffsQ3 [CRNReplications]float64
	var diffsFat2 [CRNReplications]float64
	var diffsAct2 [CRNReplications]float64
	var diffsAct1 [CRNReplications]float64
	var diffsFat1 [CRNReplications]float64
	var diffsInt8 [CRNReplications]float64
	var diffsPlac [CRNReplications]float64

	for p := 0; p < 9; p++ {
		var sC, sQ, sF, sA, sI float64
		for r := 0; r < CRNReplications; r++ {
			sC += comp[p][r]
			sQ += queued[p][r]
			sF += fatUnav[p][r]
			sA += actTick[p][r]
			sI += interSh[p][r]
			diffsComp[r] = comp[p][r] - comp[0][r]
		}
		n := float64(CRNReplications)
		meanDiff, se, tStat, d, ci95, hampa := pairedStats(diffsComp[:])
		if p == 0 {
			// Control CI95 over replications
			_, se0, _, _, ci0, _ := pairedStats(comp[0][:])
			meanDiff, se, tStat, d, ci95, hampa = 0, se0, 0, 0, ci0, false
		}
		ge3 := p > 0 && math.Abs(tStat) >= 3.0 && !hampa
		if ge3 {
			sum.LiveLevers++
		}
		sum.Policies[p] = PolicyCRNEntry{
			Policy:           dispatch.Policies[p].Code,
			MeanCompletion:   sC / n,
			MeanQueued:       sQ / n,
			MeanFatigueUnav:  sF / n,
			MeanActivation:   sA / n,
			MeanInterCluster: sI / n,
			CI95:             ci95,
			DiffVsCtrl:       meanDiff,
			SE:               se,
			TStat:            tStat,
			EffectSize:       d,
			Ge3SE:            ge3,
			IsHampa:          hampa,
		}
	}

	for r := 0; r < CRNReplications; r++ {
		diffsQ3[r] = queued[3][r] - queued[0][r]
		diffsFat2[r] = fatUnav[2][r] - fatUnav[0][r]
		diffsAct2[r] = actTick[2][r] - actTick[0][r]
		diffsAct1[r] = actTick[1][r] - actTick[0][r]
		diffsFat1[r] = fatUnav[1][r] - fatUnav[0][r]
		// Interaction: (POL_8 - POL_0) - ((POL_2 - POL_0) + (POL_3 - POL_0))
		diffsInt8[r] = (comp[8][r] - comp[0][r]) - ((comp[2][r] - comp[0][r]) + (comp[3][r] - comp[0][r]))
		diffsPlac[r] = placComp[r] - comp[0][r]
	}

	mQ3, seQ3, tQ3, dQ3, _, hQ3 := pairedStats(diffsQ3[:])
	mF2, seF2, tF2, dF2, _, hF2 := pairedStats(diffsFat2[:])
	mA2, _, tA2, _, _, hA2 := pairedStats(diffsAct2[:])
	mA1, seA1, tA1, dA1, _, hA1 := pairedStats(diffsAct1[:])
	mF1, _, tF1, _, _, hF1 := pairedStats(diffsFat1[:])
	mI8, seI8, tI8, dI8, _, hI8 := pairedStats(diffsInt8[:])
	mPl, sePl, tPl, dPl, _, hPl := pairedStats(diffsPlac[:])

	sum.Hypotheses = []HypothesisResult{
		{
			ID:          "H1_POL3_BurstBacklog",
			Description: "POL_3 lowers queued_ratio vs POL_0 during concurrent bursts",
			Metric:      "queued_ratio",
			Diff:        mQ3,
			SE:          seQ3,
			TStat:       tQ3,
			EffectSize:  dQ3,
			Passed:      mQ3 <= -0.0002 && tQ3 <= -3.0 && !hQ3,
			IsHampa:     hQ3,
			Detail:      "falsifier: diff > -0.0002 or t > -3.0",
		},
		{
			ID:          "H2_POL2_FatigueTradeoff",
			Description: "POL_2 lowers fatigue_unavail_ratio but raises activation_median_tick (non-monotonic)",
			Metric:      "fatigue_unavail_ratio / activation_median_tick",
			Diff:        mF2,
			SE:          seF2,
			TStat:       tF2,
			EffectSize:  dF2,
			Passed:      mF2 <= -0.010 && tF2 <= -3.0 && mA2 >= 0.25 && tA2 >= 3.0 && !hF2 && !hA2,
			IsHampa:     hF2 || hA2,
			Detail:      "tradeoff activation_median_tick diff/t evaluated jointly",
		},
		{
			ID:          "H3_POL1_LocalTradeoff",
			Description: "POL_1 lowers activation_median_tick but raises fatigue_unavail_ratio",
			Metric:      "activation_median_tick / fatigue_unavail_ratio",
			Diff:        mA1,
			SE:          seA1,
			TStat:       tA1,
			EffectSize:  dA1,
			Passed:      mA1 <= -1.50 && tA1 <= -3.0 && mF1 >= 0.0015 && tF1 >= 3.0 && !hA1 && !hF1,
			IsHampa:     hA1 || hF1,
			Detail:      "tradeoff fatigue_unavail_ratio diff/t evaluated jointly",
		},
	}

	intDetail := "inconclusive"
	if math.Abs(tI8) >= 2.0 {
		if mI8 > 0 {
			intDetail = "synergy"
		} else {
			intDetail = "subadditive_offset"
		}
	}
	sum.Interaction = HypothesisResult{
		ID:          "INT_POL8_vs_POL2_POL3",
		Description: "POL_8 - POL_0 vs additive (POL_2 - POL_0) + (POL_3 - POL_0) on completion_ratio",
		Metric:      "completion_ratio",
		Diff:        mI8,
		SE:          seI8,
		TStat:       tI8,
		EffectSize:  dI8,
		Passed:      !hI8,
		IsHampa:     hI8,
		Detail:      intDetail,
	}

	sum.Placebo = HypothesisResult{
		ID:          "NEG_CTRL_Placebo",
		Description: "Placebo with identical PRNG stream & consumption order as POL_0",
		Metric:      "completion_ratio",
		Diff:        mPl,
		SE:          sePl,
		TStat:       tPl,
		EffectSize:  dPl,
		Passed:      mPl == 0.0 && tPl == 0.0,
		IsHampa:     hPl,
		Detail:      "bit-identical to POL_0",
	}
	return sum
}

// MedianAndMAD computes median and median absolute deviation of a float64 slice.
func MedianAndMAD(vals []float64) (med, mad float64) {
	if len(vals) == 0 {
		return 0, 0
	}
	cp := make([]float64, len(vals))
	copy(cp, vals)
	sort.Float64s(cp)
	n := len(cp)
	if n%2 == 1 {
		med = cp[n/2]
	} else {
		med = 0.5 * (cp[n/2-1] + cp[n/2])
	}
	devs := make([]float64, n)
	for i, v := range cp {
		devs[i] = math.Abs(v - med)
	}
	sort.Float64s(devs)
	if n%2 == 1 {
		mad = devs[n/2]
	} else {
		mad = 0.5 * (devs[n/2-1] + devs[n/2])
	}
	return med, mad
}
