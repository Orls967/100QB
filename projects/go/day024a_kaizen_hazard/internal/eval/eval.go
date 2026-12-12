package eval

import (
	"day024a_kaizen_hazard/internal/censor"
	"day024a_kaizen_hazard/internal/grid"
	"day024a_kaizen_hazard/internal/kaplan"
	"day024a_kaizen_hazard/internal/mle"
	"day024a_kaizen_hazard/internal/nelsonaalen"
	"day024a_kaizen_hazard/internal/rng"
	"day024a_kaizen_hazard/internal/weibull"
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
	// ZCritA is the Bonferroni critical z-score for m_A = 10 stochastic anchor tests at alpha = 0.01.
	ZCritA = 3.2905267314919255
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

// CheckVacuousDetector runs the hampa detector on a synthetic zero-variance dataset (QNT-14/QNT-18).
func CheckVacuousDetector() bool {
	var flags []VacuousFlag
	st := EvaluateCriterion("SYNTH_ZERO_SE", 1.0, 0.5, ">=", 0.0, true, &flags)
	return st == "hampa" && len(flags) == 1 && flags[0].Criterion == "SYNTH_ZERO_SE"
}

// RunAnchors evaluates A1..A10 deterministically and returns results.
func RunAnchors(fullChecksum string, fullSpecs []grid.CellSpec, reps int) []AnchorResult {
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

	// A1 & A2: KM and NA vs O(n^2) direct on 200 small datasets (n <= 12).
	maxKMErr, maxNAErr := 0.0, 0.0
	obsBuf := make([]censor.Obs, 12)
	scratchBuf := make([]censor.Obs, 12)
	rawBuf := make([]censor.Obs, 12)
	for i := 0; i < 200; i++ {
		n := 4 + (i % 9)
		c := []float64{0.0, 0.2, 0.5, 0.8}[i%4]
		k := []float64{0.7, 1.0, 1.5}[i%3]
		t0 := []float64{0.35, 0.7, 1.4}[i%3]
		r := rng.NewXoshiro256PP(grid.Seed ^ uint64(0xA100+i))
		censor.GenerateDataset(r, n, k, c, rawBuf[:n])
		copy(obsBuf[:n], rawBuf[:n])
		censor.SortDeterministic(obsBuf[:n], scratchBuf[:n])
		kmFast := kaplan.Estimate(obsBuf[:n], t0).KM
		kmDir := kaplan.EstimateDirect(rawBuf[:n], t0)
		naFast := nelsonaalen.Estimate(obsBuf[:n], t0)
		naDir := nelsonaalen.EstimateDirect(rawBuf[:n], t0)
		if d := math.Abs(kmFast - kmDir); d > maxKMErr {
			maxKMErr = d
		}
		if d := math.Abs(naFast - naDir); d > maxNAErr {
			maxNAErr = d
		}
	}
	add("A1", 0.0, maxKMErr, 1e-14, "independent_method")
	add("A2", 0.0, maxNAErr, 1e-14, "independent_method")

	// A3: Uncensored (c=0) identity on 100 datasets.
	maxA3 := 0.0
	obs50 := make([]censor.Obs, 50)
	scr50 := make([]censor.Obs, 50)
	for i := 0; i < 100; i++ {
		n := 20 + (i%4)*10
		t0 := []float64{0.35, 0.7, 1.4}[i%3]
		r := rng.NewXoshiro256PP(grid.Seed ^ uint64(0xA300+i))
		censor.GenerateDataset(r, n, 1.0, 0.0, obs50[:n])
		censor.SortDeterministic(obs50[:n], scr50[:n])
		res := kaplan.Estimate(obs50[:n], t0)
		cnt := 0
		for _, o := range obs50[:n] {
			if o.T <= t0 {
				cnt++
			}
		}
		sExact := 1.0 - float64(cnt)/float64(n)
		vExact := sExact * (1.0 - sExact) / float64(n)
		if d := math.Abs(res.KM - sExact); d > maxA3 {
			maxA3 = d
		}
		if d := math.Abs(res.VarGW - vExact); d > maxA3 {
			maxA3 = d
		}
	}
	add("A3", 0.0, maxA3, 1e-12, "exact")

	// A4 & A5: Exp MLE vs Newton and Weibull MLE vs Golden on 60 datasets.
	maxA4, maxA5 := 0.0, 0.0
	for i := 0; i < 60; i++ {
		n := 50 + (i%3)*50
		c := []float64{0.0, 0.2, 0.5}[i%3]
		k := []float64{0.7, 1.0, 1.5}[i%3]
		r := rng.NewXoshiro256PP(grid.Seed ^ uint64(0xA400+i))
		buf := make([]censor.Obs, n)
		censor.GenerateDataset(r, n, k, c, buf)

		lamCF, ok1 := mle.ExpMLE(buf)
		lamNW, ok2 := mle.ExpMLENewton(buf)
		if ok1 && ok2 {
			if d := math.Abs(lamCF - lamNW); d > maxA4 {
				maxA4 = d
			}
		}
		wN := mle.WeibullMLE(buf)
		kG, _, okG := mle.WeibullProfileGolden(buf)
		if wN.Converged && okG {
			if d := math.Abs(wN.K - kG); d > maxA5 {
				maxA5 = d
			}
			if wN.ScoreAbs > 1e-8 && wN.ScoreAbs > maxA5 {
				maxA5 = wN.ScoreAbs
			}
		}
	}
	add("A4", 0.0, maxA4, 1e-10, "independent_method")
	add("A5", 0.0, maxA5, 1e-6, "independent_method")

	// A6: Uncensored exp MLE mean over 20,000 replications vs n/(n-1) for n=20, 50.
	maxZ6 := 0.0
	for _, n := range []int{20, 50} {
		const M = 20000
		sum, sumSq := 0.0, 0.0
		buf := make([]censor.Obs, n)
		for rep := 0; rep < M; rep++ {
			r := rng.NewXoshiro256PP(grid.Seed ^ uint64(0xA60000+n*100000+rep))
			censor.GenerateDataset(r, n, 1.0, 0.0, buf)
			lam, _ := mle.ExpMLE(buf)
			sum += lam
			sumSq += lam * lam
		}
		mean := sum / M
		sd := math.Sqrt((sumSq - M*mean*mean) / float64(M-1))
		se := sd / math.Sqrt(M)
		target := float64(n) / float64(n-1)
		z := math.Abs(mean-target) / se
		if z > maxZ6 {
			maxZ6 = z
		}
	}
	add("A6", 0.0, maxZ6, ZCritA, "independent_method")

	// A7: Weibull generator mean T over 20,000 samples vs Gamma(1+1/k) and censoring prob vs c.
	maxZ7 := 0.0
	for ki, k := range grid.KGrid {
		const M = 20000
		r := rng.NewXoshiro256PP(grid.Seed ^ uint64(0xA700+ki))
		sum, sumSq := 0.0, 0.0
		for i := 0; i < M; i++ {
			t := weibull.Sample(r, k)
			sum += t
			sumSq += t * t
		}
		mean := sum / M
		sd := math.Sqrt((sumSq - M*mean*mean) / float64(M-1))
		se := sd / math.Sqrt(M)
		z := math.Abs(mean-weibull.Mean(k)) / se
		if z > maxZ7 {
			maxZ7 = z
		}
	}
	for ci, c := range []float64{0.2, 0.5, 0.8} {
		const M = 20000
		r := rng.NewXoshiro256PP(grid.Seed ^ uint64(0xA710+ci))
		buf := make([]censor.Obs, M)
		censor.GenerateDataset(r, M, 1.0, c, buf)
		censCnt := 0
		for _, o := range buf {
			if o.Delta == 0 {
				censCnt++
			}
		}
		pHat := float64(censCnt) / M
		se := math.Sqrt(c * (1.0 - c) / M)
		z := math.Abs(pHat-c) / se
		if z > maxZ7 {
			maxZ7 = z
		}
	}
	add("A7", 0.0, maxZ7, ZCritA, "independent_method")

	// A8: Order invariance under permutation with deterministic tie-breaking.
	maxA8 := 0.0
	baseObs := []censor.Obs{
		{T: 0.2, Delta: 1}, {T: 0.4, Delta: 0}, {T: 0.4, Delta: 1},
		{T: 0.6, Delta: 1}, {T: 0.8, Delta: 0}, {T: 1.0, Delta: 1},
	}
	s1 := make([]censor.Obs, len(baseObs))
	scr := make([]censor.Obs, len(baseObs))
	copy(s1, baseObs)
	censor.SortDeterministic(s1, scr)
	refKM := kaplan.Estimate(s1, 0.7)
	refNA := nelsonaalen.Estimate(s1, 0.7)
	rPerm := rng.NewXoshiro256PP(grid.Seed ^ 0xA800)
	for trial := 0; trial < 20; trial++ {
		perm := make([]censor.Obs, len(baseObs))
		copy(perm, baseObs)
		for i := len(perm) - 1; i > 0; i-- {
			j := int(rPerm.Next() % uint64(i+1))
			perm[i], perm[j] = perm[j], perm[i]
		}
		censor.SortDeterministic(perm, scr)
		gotKM := kaplan.Estimate(perm, 0.7)
		gotNA := nelsonaalen.Estimate(perm, 0.7)
		if d := math.Abs(gotKM.KM - refKM.KM); d > maxA8 {
			maxA8 = d
		}
		if d := math.Abs(gotKM.VarGW - refKM.VarGW); d > maxA8 {
			maxA8 = d
		}
		if d := math.Abs(gotNA - refNA); d > maxA8 {
			maxA8 = d
		}
	}
	add("A8", 0.0, maxA8, 0.0, "exact")

	// A9: PRNG mean/var z-score + MulNoFMA check.
	r9 := rng.NewXoshiro256PP(grid.Seed ^ 0xA900)
	const M9 = 20000
	s9, ss9 := 0.0, 0.0
	for i := 0; i < M9; i++ {
		u := r9.UnitOpen()
		s9 += u
		ss9 += u * u
	}
	mean9 := s9 / M9
	var9 := (ss9 - M9*mean9*mean9) / float64(M9-1)
	zMean9 := math.Abs(mean9-0.5) / math.Sqrt((1.0/12.0)/M9)
	zVar9 := math.Abs(var9-1.0/12.0) / math.Sqrt((1.0/180.0)/M9)
	maxZ9 := math.Max(zMean9, zVar9)
	if rng.MulNoFMA(1e16, 1.0, -1e16) != 0.0 {
		maxZ9 = 999.0
	}
	add("A9", 0.0, maxZ9, ZCritA, "exact")

	// A10: Order placebo on mini grid (shuffled cell execution order -> identical ID-sorted checksum).
	miniSpecs := fullSpecs
	if len(miniSpecs) > 24 {
		miniSpecs = fullSpecs[:24]
	}
	_, chkRef := grid.Run(miniSpecs, reps, 2, nil)
	order := make([]int, len(miniSpecs))
	for i := range order {
		order[i] = i
	}
	r10 := rng.NewXoshiro256PP(grid.Seed ^ 0xA100)
	for i := len(order) - 1; i > 0; i-- {
		j := int(r10.Next() % uint64(i+1))
		order[i], order[j] = order[j], order[i]
	}
	_, chkShuf := grid.Run(miniSpecs, reps, 2, order)
	diff10 := 0.0
	if chkRef != chkShuf {
		diff10 = 1.0
	}
	add("A10", 0.0, diff10, 0.0, "exact")

	return anchors
}

// RunHypotheses evaluates H1..H10 over all 180 cells.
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

	// H1 & H2: violations across all 72,000 datasets.
	violH1, violH2 := 0, 0
	for _, r := range results {
		violH1 += r.ViolNAKM
		violH2 += r.ViolKMMonotone
	}
	addH("H1", "exp(-NA) >= KM - 1e-12 across all datasets", "violations", float64(violH1), 0.0, "==")
	addH("H2", "KM in [0,1] and non-increasing in t", "violations", float64(violH2), 0.0, "==")

	// H3: k=1, n in {20, 50} (24 cells): lambda_bias > 0 on >= 90%.
	h3Pass, h3Tot := 0, 0
	for _, r := range results {
		if r.Spec.K == 1.0 && (r.Spec.N == 20 || r.Spec.N == 50) {
			h3Tot++
			if r.LambdaBias > 0 {
				h3Pass++
			}
		}
	}
	addH("H3", "lambda_bias > 0 for k=1, n in {20,50}", "proportion", float64(h3Pass)/float64(h3Tot), 0.90, ">=")

	// H4: 0.9 <= se_ratio <= 1.1 for c <= 0.5 and n >= 50.
	h4Pass, h4Tot := 0, 0
	for _, r := range results {
		if r.Spec.C <= 0.5 && r.Spec.N >= 50 {
			h4Tot++
			if r.SERatio >= 0.9 && r.SERatio <= 1.1 {
				h4Pass++
			}
		}
	}
	addH("H4", "0.9 <= se_ratio <= 1.1 for c <= 0.5, n >= 50", "proportion", float64(h4Pass)/float64(h4Tot), 0.80, ">=")

	// H5: 0.92 <= cover95 <= 0.98 for c <= 0.5 and n >= 100.
	h5Pass, h5Tot := 0, 0
	for _, r := range results {
		if r.Spec.C <= 0.5 && r.Spec.N >= 100 {
			h5Tot++
			if r.Cover95 >= 0.92 && r.Cover95 <= 0.98 {
				h5Pass++
			}
		}
	}
	addH("H5", "0.92 <= cover95 <= 0.98 for c <= 0.5, n >= 100", "proportion", float64(h5Pass)/float64(h5Tot), 0.75, ">=")

	// H6: for each (n, k, t0) (45 triplets), se_mean non-decreasing in c.
	h6Pass, h6Tot := 0, 0
	for ni := range grid.NGrid {
		for ki := range grid.KGrid {
			for ti := range grid.T0Grid {
				h6Tot++
				ok := true
				prev := -1.0
				for ci := range grid.CGrid {
					idx := ((ni*len(grid.CGrid)+ci)*len(grid.KGrid)+ki)*len(grid.T0Grid) + ti
					val := byID[fmt.Sprintf("KZ_%03d", idx)].SEMean
					if ci > 0 && val+1e-12 < prev {
						ok = false
						break
					}
					prev = val
				}
				if ok {
					h6Pass++
				}
			}
		}
	}
	addH("H6", "se_mean non-decreasing in c", "proportion", float64(h6Pass)/float64(h6Tot), 0.95, ">=")

	// H7: for each (c, k, t0) (36 triplets), na_km_gap_mean non-increasing in n.
	h7Pass, h7Tot := 0, 0
	for ci := range grid.CGrid {
		for ki := range grid.KGrid {
			for ti := range grid.T0Grid {
				h7Tot++
				ok := true
				prev := 1e9
				for ni := range grid.NGrid {
					idx := ((ni*len(grid.CGrid)+ci)*len(grid.KGrid)+ki)*len(grid.T0Grid) + ti
					val := byID[fmt.Sprintf("KZ_%03d", idx)].NAKMGapMean
					if ni > 0 && val > prev+1e-12 {
						ok = false
						break
					}
					prev = val
				}
				if ok {
					h7Pass++
				}
			}
		}
	}
	addH("H7", "na_km_gap_mean non-increasing in n", "proportion", float64(h7Pass)/float64(h7Tot), 0.95, ">=")

	// H8: for k=1.5, each (c, t0) (12 pairs), |k_hat_mean - 1.5| at n=400 < at n=20.
	h8Pass, h8Tot := 0, 0
	ki15 := 2 // KGrid[2] == 1.5
	for ci := range grid.CGrid {
		for ti := range grid.T0Grid {
			h8Tot++
			idx20 := ((0*len(grid.CGrid)+ci)*len(grid.KGrid)+ki15)*len(grid.T0Grid) + ti
			idx400 := ((4*len(grid.CGrid)+ci)*len(grid.KGrid)+ki15)*len(grid.T0Grid) + ti
			e20 := math.Abs(byID[fmt.Sprintf("KZ_%03d", idx20)].KHatMean - 1.5)
			e400 := math.Abs(byID[fmt.Sprintf("KZ_%03d", idx400)].KHatMean - 1.5)
			if e400 < e20 {
				h8Pass++
			}
		}
	}
	addH("H8", "|k_hat_mean - 1.5| smaller at n=400 than n=20", "proportion", float64(h8Pass)/float64(h8Tot), 0.90, ">=")

	// H9 (PLB_NOCENSOR): c=0 KM(t0) == 1 - F_n(t0).
	violH9 := 0
	for _, r := range results {
		if r.Spec.C == 0 {
			violH9 += r.ViolNoCensor
		}
	}
	addH("H9", "PLB_NOCENSOR: KM(t0) == 1 - F_n(t0) at c=0", "violations", float64(violH9), 0.0, "==")

	// H10: c=0.8, n=20 (9 cells): cover95 < 0.85 on >= 75%.
	h10Pass, h10Tot := 0, 0
	for _, r := range results {
		if r.Spec.C == 0.8 && r.Spec.N == 20 {
			h10Tot++
			if r.Cover95 < 0.85 {
				h10Pass++
			}
		}
	}
	addH("H10", "cover95 < 0.85 at c=0.8, n=20", "proportion", float64(h10Pass)/float64(h10Tot), 0.75, ">=")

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

	// Find minimum km_sd across grid cells for SEFloor check.
	minKMSD := 1e9
	nonFinite := 0
	totalReps := 0
	for _, r := range results {
		totalReps += r.Replications
		nonFinite += r.NonFiniteCount
		if r.KMSD < minKMSD {
			minKMSD = r.KMSD
		}
	}

	addK := func(id string, measured, threshold float64, op string, mStr, tStr string) {
		st := EvaluateCriterion(id, measured, threshold, op, minKMSD, false, &flags)
		criteria = append(criteria, CriterionResult{
			ID: id, Status: st, Measured: mStr, Threshold: tStr,
		})
	}

	// K01: 180 cells, 72000 datasets (in full), 0 non-finite.
	k01Pass := 0.0
	expectedReps := len(results) * grid.FullReps
	if mode == "small" {
		expectedReps = len(results) * grid.SmallReps
	}
	if len(results) == 180 && totalReps == expectedReps && nonFinite == 0 && len(hyps) == 10 {
		k01Pass = 1.0
	}
	addK("K01", k01Pass, 1.0, "==", fmt.Sprintf("cells=%d,datasets=%d,non_finite=%d", len(results), totalReps, nonFinite), "cells=180,non_finite=0")

	pairAnchors := func(id, a1, a2 string) {
		r1, r2 := aMap[a1], aMap[a2]
		ok := 0.0
		if r1.Status == "tercapai" && r2.Status == "tercapai" {
			ok = 1.0
		}
		st := EvaluateCriterion(id, ok, 1.0, "==", minKMSD, false, &flags)
		av, est, ae, tol := r1.AnchorValue, r1.Estimate, r1.AbsError, r1.Tolerance
		criteria = append(criteria, CriterionResult{
			ID:          id,
			Status:      st,
			Measured:    fmt.Sprintf("%s=%.3e,%s=%.3e", a1, r1.AbsError, a2, r2.AbsError),
			Threshold:   fmt.Sprintf("%s<=%.0e,%s<=%.0e", a1, r1.Tolerance, a2, r2.Tolerance),
			Kind:        "anchor",
			AnchorValue: &av,
			Estimate:    &est,
			AbsError:    &ae,
			Tolerance:   &tol,
			Method:      r1.Method,
		})
	}
	pairAnchors("K02", "A1", "A2")
	pairAnchors("K03", "A3", "A8")
	pairAnchors("K04", "A4", "A5")
	pairAnchors("K05", "A6", "A7")
	pairAnchors("K06", "A9", "A10")

	pairHyps := func(id, h1, h2 string) {
		r1, r2 := hMap[h1], hMap[h2]
		ok := 0.0
		if r1.Status == "tercapai" && r2.Status == "tercapai" {
			ok = 1.0
		}
		addK(id, ok, 1.0, "==", fmt.Sprintf("%s=%g,%s=%g", h1, r1.Measured, h2, r2.Measured), fmt.Sprintf("%s:%g,%s:%g", h1, r1.Threshold, h2, r2.Threshold))
	}
	pairHyps("K07", "H1", "H2")
	pairHyps("K08", "H3", "H8")
	pairHyps("K09", "H4", "H5")
	pairHyps("K10", "H6", "H7")
	pairHyps("K11", "H9", "H10")

	// K12: main claim failure check (a)-(d) from measured values.
	mainFailed := 0.0
	if aMap["A1"].Status != "tercapai" || aMap["A2"].Status != "tercapai" || hMap["H1"].Status != "tercapai" ||
		aMap["A3"].Status != "tercapai" || hMap["H9"].Status != "tercapai" ||
		hMap["H4"].Status != "tercapai" || hMap["H5"].Status != "tercapai" ||
		hMap["H10"].Status != "tercapai" {
		mainFailed = 1.0
	}
	addK("K12", mainFailed, 0.0, "==", fmt.Sprintf("main_claim_failed=%v,min_km_sd=%.4f", mainFailed == 1.0, minKMSD), "main_claim_failed=false")

	// K13: hampa detector tested + min_km_sd >= SEFloor.
	k13Val := 0.0
	if vacuousTested && minKMSD >= SEFloor {
		k13Val = 1.0
	}
	addK("K13", k13Val, 1.0, "==", fmt.Sprintf("vacuous_detector=%v,min_km_sd=%.4e", vacuousTested, minKMSD), "detector=true,se_floor>=1e-12")

	// K14: worker parity + spec_sha256 present + 0 non-finite.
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
		// Count static table/const/var lines via AST as catalog.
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
