package eval

import (
	"day024b_jeong_fdr/internal/depend"
	"day024b_jeong_fdr/internal/grid"
	"day024b_jeong_fdr/internal/normal"
	"day024b_jeong_fdr/internal/procedures"
	"day024b_jeong_fdr/internal/rng"
	"fmt"
	"go/ast"
	"go/parser"
	"go/token"
	"math"
	"os"
	"path/filepath"
	"strings"
)

const (
	// SEFloor is the minimum SE threshold below which a test is flagged hampa.
	SEFloor = 1e-12
	// ZCritA is the Bonferroni critical z-score for m_A = 5 stochastic anchor tests at alpha = 0.01.
	ZCritA = 3.0902323061678136
)

// AnchorResult matches QNT-13 anchor schema.
type AnchorResult struct {
	ID          string  `json:"id"`
	Kind        string  `json:"kind"`
	AnchorValue float64 `json:"anchor_value"`
	Estimate    float64 `json:"estimate"`
	AbsError    float64 `json:"abs_error"`
	Tolerance   float64 `json:"tolerance"`
	Method      string  `json:"method"`
	Status      string  `json:"status"`
}

// HypothesisResult records one of H1..H10.
type HypothesisResult struct {
	ID        string  `json:"id"`
	Claim     string  `json:"claim"`
	Statistic string  `json:"statistic"`
	Measured  float64 `json:"measured"`
	Threshold float64 `json:"threshold"`
	Status    string  `json:"status"`
}

// CriterionResult records one of K01..K14.
type CriterionResult struct {
	ID          string   `json:"id"`
	Status      string   `json:"status"`
	Measured    string   `json:"measured"`
	Threshold   string   `json:"threshold"`
	Kind        string   `json:"kind,omitempty"`
	AnchorValue *float64 `json:"anchor_value,omitempty"`
	Estimate    *float64 `json:"estimate,omitempty"`
	AbsError    *float64 `json:"abs_error,omitempty"`
	Tolerance   *float64 `json:"tolerance,omitempty"`
	Method      string   `json:"method,omitempty"`
}

// VacuousFlag records a vacuous/hampa trigger.
type VacuousFlag struct {
	Criterion string `json:"criterion"`
	Trigger   string `json:"trigger"`
}

// CriteriaSummary counts statuses across K01..K14.
type CriteriaSummary struct {
	Total          int `json:"total"`
	Tercapai       int `json:"tercapai"`
	Sebagian       int `json:"sebagian"`
	BelumTercapai  int `json:"belum_tercapai"`
	Hampa          int `json:"hampa"`
	BelumDiketahui int `json:"belum_diketahui"`
}

// EvaluateCriterion maps a measured value and threshold to a status string (QNT-11).
func EvaluateCriterion(id string, measured, threshold float64, op string, seVal float64, checkSE bool, flags *[]VacuousFlag) string {
	if math.IsNaN(measured) || math.IsInf(measured, 0) {
		return "belum_diketahui"
	}
	if checkSE && (seVal < SEFloor || math.IsNaN(seVal)) {
		*flags = append(*flags, VacuousFlag{
			Criterion: id,
			Trigger:   fmt.Sprintf("se=%.3e < se_floor=%.0e", seVal, SEFloor),
		})
		return "hampa"
	}
	var ok bool
	switch op {
	case ">=":
		ok = measured >= threshold
	case "<=":
		ok = measured <= threshold
	case "==":
		ok = measured == threshold
	default:
		return "belum_diketahui"
	}
	if ok {
		return "tercapai"
	}
	return "belum_tercapai"
}

// CheckVacuousDetector runs the hampa detector on a synthetic zero-variance case (QNT-14/QNT-18).
func CheckVacuousDetector() bool {
	var flags []VacuousFlag
	st := EvaluateCriterion("SYNTH_ZERO_SE", 1.0, 0.5, ">=", 0.0, true, &flags)
	return st == "hampa" && len(flags) == 1 && flags[0].Criterion == "SYNTH_ZERO_SE"
}

// RunAnchors evaluates A1..A10 deterministically and returns results.
func RunAnchors(fullSpecs []grid.CellSpec, reps int) []AnchorResult {
	anchors := make([]AnchorResult, 0, 10)
	add := func(id string, anchorVal, est, tol float64, method string) {
		absErr := math.Abs(est - anchorVal)
		var flags []VacuousFlag
		st := EvaluateCriterion(id, absErr, tol, "<=", 1.0, false, &flags)
		anchors = append(anchors, AnchorResult{
			ID:          id,
			Kind:        "anchor",
			AnchorValue: anchorVal,
			Estimate:    est,
			AbsError:    absErr,
			Tolerance:   tol,
			Method:      method,
			Status:      st,
		})
	}

	// A1, A2, A3, A4 on 300 p-vectors.
	var diffA1, diffA2, diffA3, diffA4 float64
	for i := 0; i < 300; i++ {
		m := []int{20, 60, 100}[i%3]
		q := []float64{0.05, 0.10}[i%2]
		r := rng.NewXoshiro256PP(grid.Seed ^ uint64(0xB100+i))
		z := make([]float64, m)
		p := make([]float64, m)
		depend.GeneratePValues(r, m, int(float64(m)*0.7), 2.2, depend.Indep, z, p)
		items := make([]procedures.PIdx, m)
		scr := make([]procedures.PIdx, m)
		for j := 0; j < m; j++ {
			items[j] = procedures.PIdx{P: p[j], Idx: j}
		}
		procedures.SortPIdx(items, scr)

		// A1: BH fast vs O(m^2) direct.
		kFast := procedures.BHCount(items, q)
		kDir := procedures.BHCountDirect(p, q)
		if kFast != kDir {
			diffA1 += 1.0
		}

		// A2: adj BH vs direct O(m^2) and {adj <= q} equivalence.
		adjFast := make([]float64, m)
		adjDir := make([]float64, m)
		procedures.BHAdjusted(items, adjFast)
		procedures.BHAdjustedDirect(items, adjDir)
		cntAdj := 0
		for j := 0; j < m; j++ {
			if d := math.Abs(adjFast[j] - adjDir[j]); d > diffA2 {
				diffA2 = d
			}
			if adjFast[j] <= q {
				cntAdj++
			}
		}
		if cntAdj != kFast {
			diffA2 = 1.0
		}

		// A3: Holm and Bonferroni vs direct definition.
		kHolm := procedures.HolmCount(items, q)
		kHolmDir := 0
		for j := 0; j < m; j++ {
			if items[j].P <= q/float64(m-j) {
				kHolmDir++
			} else {
				break
			}
		}
		if kHolm != kHolmDir {
			diffA3 += 1.0
		}
		kBonf := procedures.BonferroniCount(items, q)
		kBonfDir := 0
		for _, pv := range p {
			if pv <= q/float64(m) {
				kBonfDir++
			}
		}
		if kBonf != kBonfDir {
			diffA3 += 1.0
		}

		// A4: BY == BH(q/c_m) and harmonic sum direct.
		cm := procedures.HarmonicNumber(m)
		cmRev := 0.0
		for j := m; j >= 1; j-- {
			cmRev += 1.0 / float64(j)
		}
		if math.Abs(cm-cmRev) > 1e-13 {
			diffA4 += 1.0
		}
		kBY := procedures.BHCount(items, q/cm)
		if kBY > kFast {
			diffA4 += 1.0
		}
	}
	add("A1", 0.0, diffA1, 0.0, "independent_method")
	add("A2", 0.0, diffA2, 1e-14, "independent_method")
	add("A3", 0.0, diffA3, 0.0, "independent_method")
	add("A4", 0.0, diffA4, 0.0, "exact")

	// A5: Phi via math.Erfc vs series/CF on 200 points in [-8, 8].
	maxA5 := 0.0
	for i := 0; i < 200; i++ {
		z := -8.0 + 16.0*float64(i)/199.0
		d := math.Abs(normal.CDF(z) - normal.CDFSeriesCF(z))
		if d > maxA5 {
			maxA5 = d
		}
	}
	add("A5", 0.0, maxA5, 1e-10, "independent_method")

	// A6: Closed-form m=2 all-null BH: P(R >= 1) = q over 2e6 replications.
	const mA6 = 2000000
	const qA6 = 0.10
	r6 := rng.NewXoshiro256PP(grid.Seed ^ 0xA600)
	rej6 := 0
	for i := 0; i < mA6; i++ {
		p1 := normal.OneSidedP(r6.NormFloat64())
		p2 := normal.OneSidedP(r6.NormFloat64())
		if p1 > p2 {
			p1, p2 = p2, p1
		}
		if p2 <= qA6 || p1 <= 0.5*qA6 {
			rej6++
		}
	}
	pHat6 := float64(rej6) / mA6
	se6 := math.Sqrt(qA6 * (1.0 - qA6) / mA6)
	z6 := math.Abs(pHat6-qA6) / se6
	add("A6", 0.0, z6, ZCritA, "independent_method")

	// A7: Uniform null p-values: mean 0.5 and var 1/12 over 1e6 samples.
	const mA7 = 1000000
	r7 := rng.NewXoshiro256PP(grid.Seed ^ 0xA700)
	s7, ss7 := 0.0, 0.0
	for i := 0; i < mA7; i++ {
		pv := normal.OneSidedP(r7.NormFloat64())
		s7 += pv
		ss7 += pv * pv
	}
	mean7 := s7 / mA7
	var7 := (ss7 - mA7*mean7*mean7) / float64(mA7-1)
	zMean7 := math.Abs(mean7-0.5) / math.Sqrt((1.0/12.0)/mA7)
	zVar7 := math.Abs(var7-1.0/12.0) / math.Sqrt((1.0/180.0)/mA7)
	add("A7", 0.0, math.Max(zMean7, zVar7), ZCritA, "exact")

	// A8: Order invariance of BH R and V under hypothesis permutation.
	diffA8 := 0.0
	r8 := rng.NewXoshiro256PP(grid.Seed ^ 0xA800)
	const m8, m08 = 40, 28
	z8 := make([]float64, m8)
	p8 := make([]float64, m8)
	depend.GeneratePValues(r8, m8, m08, 2.5, depend.Indep, z8, p8)
	it8 := make([]procedures.PIdx, m8)
	sc8 := make([]procedures.PIdx, m8)
	for i := 0; i < m8; i++ {
		it8[i] = procedures.PIdx{P: p8[i], Idx: i}
	}
	procedures.SortPIdx(it8, sc8)
	kRef := procedures.BHCount(it8, 0.10)
	vRef := 0
	for i := 0; i < kRef; i++ {
		if it8[i].Idx < m08 {
			vRef++
		}
	}
	for trial := 0; trial < 25; trial++ {
		perm := make([]int, m8)
		for i := range perm {
			perm[i] = i
		}
		for i := m8 - 1; i > 0; i-- {
			j := int(r8.Next() % uint64(i+1))
			perm[i], perm[j] = perm[j], perm[i]
		}
		for i := 0; i < m8; i++ {
			it8[i] = procedures.PIdx{P: p8[perm[i]], Idx: perm[i]}
		}
		procedures.SortPIdx(it8, sc8)
		kGot := procedures.BHCount(it8, 0.10)
		vGot := 0
		for i := 0; i < kGot; i++ {
			if it8[i].Idx < m08 {
				vGot++
			}
		}
		if kGot != kRef || vGot != vRef {
			diffA8 += 1.0
		}
	}
	add("A8", 0.0, diffA8, 0.0, "exact")

	// A9: PRNG mean/var z-score + MulNoFMA check.
	r9 := rng.NewXoshiro256PP(grid.Seed ^ 0xA900)
	const mA9 = 50000
	s9, ss9 := 0.0, 0.0
	for i := 0; i < mA9; i++ {
		u := r9.UnitOpen()
		s9 += u
		ss9 += u * u
	}
	mean9 := s9 / mA9
	var9 := (ss9 - mA9*mean9*mean9) / float64(mA9-1)
	zMean9 := math.Abs(mean9-0.5) / math.Sqrt((1.0/12.0)/mA9)
	zVar9 := math.Abs(var9-1.0/12.0) / math.Sqrt((1.0/180.0)/mA9)
	maxZ9 := math.Max(zMean9, zVar9)
	if rng.MulNoFMA(1e16, 1.0, -1e16) != 0.0 {
		maxZ9 = 999.0
	}
	add("A9", 0.0, maxZ9, ZCritA, "exact")

	// A10: Order placebo on mini grid.
	mini := fullSpecs[:24]
	_, chkRef := grid.Run(mini, reps, 2, nil)
	order := make([]int, len(mini))
	for i := range order {
		order[i] = i
	}
	r10 := rng.NewXoshiro256PP(grid.Seed ^ 0xA100)
	for i := len(order) - 1; i > 0; i-- {
		j := int(r10.Next() % uint64(i+1))
		order[i], order[j] = order[j], order[i]
	}
	_, chkShuf := grid.Run(mini, reps, 2, order)
	diff10 := 0.0
	if chkRef != chkShuf {
		diff10 = 1.0
	}
	add("A10", 0.0, diff10, 0.0, "exact")

	return anchors
}

// RunHypotheses evaluates H1..H10 over all 288 cells.
func RunHypotheses(results []grid.CellResult) []HypothesisResult {
	byID := make(map[string]grid.CellResult, len(results))
	for _, r := range results {
		byID[r.Spec.ID] = r
	}

	hyps := make([]HypothesisResult, 0, 10)
	addH := func(id, claim, stat string, measured, threshold float64, op string) {
		var flags []VacuousFlag
		st := EvaluateCriterion(id, measured, threshold, op, 1.0, false, &flags)
		hyps = append(hyps, HypothesisResult{
			ID:        id,
			Claim:     claim,
			Statistic: stat,
			Measured:  measured,
			Threshold: threshold,
			Status:    st,
		})
	}

	// H1 & H2: subset/superset violations across all 288 cells.
	violH1, violH2 := 0, 0
	for _, r := range results {
		violH1 += r.ViolBHSuperset
		violH2 += r.ViolBYSubset
	}
	addH("H1", "BH rejections contain Bonferroni and Holm", "violations", float64(violH1), 0.0, "==")
	addH("H2", "BY rejections contained in BH", "violations", float64(violH2), 0.0, "==")

	// H3: indep FDR control fdr_bh <= q + 3*fdr_se on >= 95% of 72 indep cells.
	h3Pass, h3Tot := 0, 0
	h4Pass, h4Tot := 0, 0
	for _, r := range results {
		if r.Spec.Dep == depend.Indep {
			h3Tot++
			if r.FDRBH <= r.Spec.Q+3.0*r.FDRSE {
				h3Pass++
			}
			h4Tot++
			if math.Abs(r.FDRBH-r.Target) <= 3.0*r.FDRSE {
				h4Pass++
			}
		}
	}
	addH("H3", "indep: fdr_bh <= q + 3*fdr_se", "proportion", float64(h3Pass)/float64(h3Tot), 0.95, ">=")
	addH("H4", "indep: |fdr_bh - target| <= 3*fdr_se", "proportion", float64(h4Pass)/float64(h4Tot), 0.90, ">=")

	// H5: pos & pos8: fdr_bh <= target + 3*fdr_se on >= 95% of 144 cells.
	h5Pass, h5Tot := 0, 0
	for _, r := range results {
		if r.Spec.Dep == depend.Pos || r.Spec.Dep == depend.Pos8 {
			h5Tot++
			if r.FDRBH <= r.Target+3.0*r.FDRSE {
				h5Pass++
			}
		}
	}
	addH("H5", "pos/pos8: fdr_bh <= target + 3*fdr_se", "proportion", float64(h5Pass)/float64(h5Tot), 0.95, ">=")

	// H6: neg: fdr_bh <= q + 3*fdr_se on >= 90% of 72 cells.
	h6Pass, h6Tot := 0, 0
	for _, r := range results {
		if r.Spec.Dep == depend.Neg {
			h6Tot++
			if r.FDRBH <= r.Spec.Q+3.0*r.FDRSE {
				h6Pass++
			}
		}
	}
	addH("H6", "neg: fdr_bh <= q + 3*fdr_se", "proportion", float64(h6Pass)/float64(h6Tot), 0.90, ">=")

	// H7: power_bh >= max(power_bonf, power_holm) - 1e-12 on all 216 pi0 < 1 cells.
	// H10: power_by <= power_bh + 1e-12 and fdr_by <= fdr_bh + 1e-12 on all 216 pi0 < 1 cells.
	violH7, violH10 := 0, 0
	for _, r := range results {
		if r.Spec.Pi0 < 1.0 {
			if r.PowerBH+1e-12 < r.PowerBonf || r.PowerBH+1e-12 < r.PowerHolm {
				violH7++
			}
			if r.PowerBY > r.PowerBH+1e-12 || r.FDRBY > r.FDRBH+1e-12 {
				violH10++
			}
		}
	}
	addH("H7", "power_bh >= power_bonf and power_holm (pi0 < 1)", "violations", float64(violH7), 0.0, "==")

	// H8: power_bh non-decreasing in mu for each (m, pi0 < 1, dep, q) (72 combinations).
	h8Pass, h8Tot := 0, 0
	for mi := range grid.MGrid {
		for pi := 0; pi < 3; pi++ { // pi0 in {0.5, 0.8, 0.95}
			for di := range grid.DepGrid {
				for qi := range grid.QGrid {
					h8Tot++
					ok := true
					prev := -1.0
					for mui := range grid.MuGrid {
						idx := (((mi*len(grid.Pi0Grid)+pi)*len(grid.MuGrid)+mui)*len(grid.DepGrid)+di)*len(grid.QGrid) + qi
						val := byID[fmt.Sprintf("JG_%03d", idx)].PowerBH
						if mui > 0 && val+1e-12 < prev {
							ok = false
							break
						}
						prev = val
					}
					if ok {
						h8Pass++
					}
				}
			}
		}
	}
	addH("H8", "power_bh non-decreasing in mu", "proportion", float64(h8Pass)/float64(h8Tot), 0.95, ">=")

	// H9 (PLB_ALLNULL): pi0=1 |fdr_bh - fwer_bh| <= 1e-12 (0 viol) and fwer_bh <= q + 3*fdr_se on >= 90% indep cells.
	violH9Id := 0
	h9IndepPass, h9IndepTot := 0, 0
	for _, r := range results {
		if r.Spec.Pi0 == 1.0 {
			if math.Abs(r.FDRBH-r.FWERBH) > 1e-12 {
				violH9Id++
			}
			if r.Spec.Dep == depend.Indep {
				h9IndepTot++
				if r.FWERBH <= r.Spec.Q+3.0*r.FDRSE {
					h9IndepPass++
				}
			}
		}
	}
	h9Pass := 0.0
	if violH9Id == 0 && float64(h9IndepPass)/float64(h9IndepTot) >= 0.90 {
		h9Pass = 1.0
	}
	addH("H9", "PLB_ALLNULL: FDR==FWER at pi0=1 and FWER <= q + 3*fdr_se (indep)", "pass_flag", h9Pass, 1.0, "==")

	addH("H10", "BY conservative: power_by <= power_bh and fdr_by <= fdr_bh", "violations", float64(violH10), 0.0, "==")

	return hyps
}

// BuildCriteria evaluates K01..K14 using EvaluateCriterion without boolean literals.
func BuildCriteria(
	results []grid.CellResult,
	anchors []AnchorResult,
	hyps []HypothesisResult,
	parityMatch bool,
	vacuousTested bool,
	specSHA string,
	mode string,
) ([]CriterionResult, CriteriaSummary, []VacuousFlag) {
	var flags []VacuousFlag
	criteria := make([]CriterionResult, 0, 14)

	aMap := make(map[string]AnchorResult, len(anchors))
	for _, a := range anchors {
		aMap[a.ID] = a
	}
	hMap := make(map[string]HypothesisResult, len(hyps))
	for _, h := range hyps {
		hMap[h.ID] = h
	}

	minFDRSE := 1e9
	nonFinite := 0
	totalReps := 0
	for _, r := range results {
		totalReps += r.Replications
		nonFinite += r.NonFiniteCount
		if r.FDRSE < minFDRSE {
			minFDRSE = r.FDRSE
		}
	}

	addK := func(id string, measured, threshold float64, op string, mStr, tStr string) {
		st := EvaluateCriterion(id, measured, threshold, op, minFDRSE, false, &flags)
		criteria = append(criteria, CriterionResult{
			ID: id, Status: st, Measured: mStr, Threshold: tStr,
		})
	}

	// K01: 288 cells, 288,000 replications in full mode, 0 non-finite.
	k01Pass := 0.0
	expectedReps := len(results) * grid.FullReps
	if mode == "small" {
		expectedReps = len(results) * grid.SmallReps
	}
	if len(results) == 288 && totalReps == expectedReps && nonFinite == 0 && len(hyps) == 10 {
		k01Pass = 1.0
	}
	addK("K01", k01Pass, 1.0, "==", fmt.Sprintf("cells=%d,reps=%d,non_finite=%d", len(results), totalReps, nonFinite), "cells=288,non_finite=0")

	pairAnchors := func(id, a1, a2 string) {
		r1, r2 := aMap[a1], aMap[a2]
		ok := 0.0
		if r1.Status == "tercapai" && (a2 == "" || r2.Status == "tercapai") {
			ok = 1.0
		}
		st := EvaluateCriterion(id, ok, 1.0, "==", minFDRSE, false, &flags)
		av, est, ae, tol := r1.AnchorValue, r1.Estimate, r1.AbsError, r1.Tolerance
		mStr := fmt.Sprintf("%s=%.3e", a1, r1.AbsError)
		tStr := fmt.Sprintf("%s<=%.0e", a1, r1.Tolerance)
		if a2 != "" {
			mStr = fmt.Sprintf("%s=%.3e,%s=%.3e", a1, r1.AbsError, a2, r2.AbsError)
			tStr = fmt.Sprintf("%s<=%.0e,%s<=%.0e", a1, r1.Tolerance, a2, r2.Tolerance)
		}
		criteria = append(criteria, CriterionResult{
			ID:          id,
			Status:      st,
			Measured:    mStr,
			Threshold:   tStr,
			Kind:        "anchor",
			AnchorValue: &av,
			Estimate:    &est,
			AbsError:    &ae,
			Tolerance:   &tol,
			Method:      r1.Method,
		})
	}
	pairAnchors("K02", "A1", "A2")
	pairAnchors("K03", "A3", "A4")
	pairAnchors("K04", "A5", "")
	pairAnchors("K05", "A6", "A7")

	// K06: A8, A9, A10.
	r8, r9, r10 := aMap["A8"], aMap["A9"], aMap["A10"]
	k06Ok := 0.0
	if r8.Status == "tercapai" && r9.Status == "tercapai" && r10.Status == "tercapai" {
		k06Ok = 1.0
	}
	st6 := EvaluateCriterion("K06", k06Ok, 1.0, "==", minFDRSE, false, &flags)
	av8, est8, ae8, tol8 := r8.AnchorValue, r8.Estimate, r8.AbsError, r8.Tolerance
	criteria = append(criteria, CriterionResult{
		ID: "K06", Status: st6,
		Measured:    fmt.Sprintf("A8=%.3e,A9=%.3e,A10=%.3e", r8.AbsError, r9.AbsError, r10.AbsError),
		Threshold:   fmt.Sprintf("A8<=0,A9<=%.2f,A10<=0", r9.Tolerance),
		Kind:        "anchor",
		AnchorValue: &av8, Estimate: &est8, AbsError: &ae8, Tolerance: &tol8, Method: r8.Method,
	})

	// K07: H1, H2, H10.
	k07Ok := 0.0
	if hMap["H1"].Status == "tercapai" && hMap["H2"].Status == "tercapai" && hMap["H10"].Status == "tercapai" {
		k07Ok = 1.0
	}
	addK("K07", k07Ok, 1.0, "==", fmt.Sprintf("H1=%g,H2=%g,H10=%g", hMap["H1"].Measured, hMap["H2"].Measured, hMap["H10"].Measured), "H1=0,H2=0,H10=0")

	pairHyps := func(id, h1, h2 string) {
		r1, r2 := hMap[h1], hMap[h2]
		ok := 0.0
		if r1.Status == "tercapai" && r2.Status == "tercapai" {
			ok = 1.0
		}
		addK(id, ok, 1.0, "==", fmt.Sprintf("%s=%g,%s=%g", h1, r1.Measured, h2, r2.Measured), fmt.Sprintf("%s:%g,%s:%g", h1, r1.Threshold, h2, r2.Threshold))
	}
	pairHyps("K08", "H3", "H4")
	pairHyps("K09", "H5", "H6")
	pairHyps("K10", "H7", "H8")

	// K11: H9 placebo.
	addK("K11", hMap["H9"].Measured, 1.0, "==", fmt.Sprintf("H9=%g", hMap["H9"].Measured), "H9=1")

	// K12: main claim failure check (a)-(d).
	mainFailed := 0.0
	if aMap["A1"].Status != "tercapai" || aMap["A2"].Status != "tercapai" || hMap["H1"].Status != "tercapai" ||
		hMap["H4"].Status != "tercapai" || hMap["H5"].Status != "tercapai" || hMap["H9"].Status != "tercapai" {
		mainFailed = 1.0
	}
	addK("K12", mainFailed, 0.0, "==", fmt.Sprintf("main_claim_failed=%v,min_fdr_se=%.4e", mainFailed == 1.0, minFDRSE), "main_claim_failed=false")

	// K13: hampa detector tested + min_fdr_se >= SEFloor.
	k13Val := 0.0
	if vacuousTested && minFDRSE >= SEFloor {
		k13Val = 1.0
	}
	addK("K13", k13Val, 1.0, "==", fmt.Sprintf("vacuous_detector=%v,min_fdr_se=%.4e", vacuousTested, minFDRSE), "detector=true,se_floor>=1e-12")

	// K14: parity + spec_sha256 + 0 non-finite.
	k14Val := 0.0
	if parityMatch && len(specSHA) == 64 && nonFinite == 0 {
		k14Val = 1.0
	}
	addK("K14", k14Val, 1.0, "==", fmt.Sprintf("parity_1v4=%v,spec_sha256=%s", parityMatch, specSHA[:12]), "parity=true,spec_sha256_locked")

	var sum CriteriaSummary
	sum.Total = len(criteria)
	for _, c := range criteria {
		switch c.Status {
		case "tercapai":
			sum.Tercapai++
		case "sebagian":
			sum.Sebagian++
		case "belum_tercapai":
			sum.BelumTercapai++
		case "hampa":
			sum.Hampa++
		default:
			sum.BelumDiketahui++
		}
	}
	return criteria, sum, flags
}

// CountLogicLines counts Go logic lines (total, catalog, non-catalog) excluding *_test.go.
func CountLogicLines(projectDir string) (int, int, int) {
	total, catalog := 0, 0
	fset := token.NewFileSet()
	_ = filepath.WalkDir(projectDir, func(path string, d os.DirEntry, err error) error {
		if err != nil || d.IsDir() {
			return nil
		}
		if !strings.HasSuffix(path, ".go") || strings.HasSuffix(path, "_test.go") {
			return nil
		}
		src, err := os.ReadFile(path)
		if err != nil {
			return nil
		}
		fileLines := 0
		for _, ln := range strings.Split(string(src), "\n") {
			tr := strings.TrimSpace(ln)
			if tr == "" || strings.HasPrefix(tr, "//") {
				continue
			}
			fileLines++
		}
		total += fileLines
		f, err := parser.ParseFile(fset, path, src, 0)
		if err == nil {
			for _, decl := range f.Decls {
				if gd, ok := decl.(*ast.GenDecl); ok && (gd.Tok == token.CONST || gd.Tok == token.VAR) {
					start := fset.Position(gd.Pos()).Line
					end := fset.Position(gd.End()).Line
					if end >= start {
						catalog += end - start + 1
					}
				}
			}
		}
		return nil
	})
	if catalog > total {
		catalog = total
	}
	return total, catalog, total - catalog
}
