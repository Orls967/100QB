package eval

import (
	"day024c_hanok_psa/internal/curve"
	"day024c_hanok_psa/internal/grid"
	"day024c_hanok_psa/internal/hullwhite"
	"day024c_hanok_psa/internal/prepay"
	"day024c_hanok_psa/internal/psa"
	"day024c_hanok_psa/internal/rng"
	"fmt"
	"go/ast"
	"go/parser"
	"go/token"
	"math"
	"os"
	"path/filepath"
	"runtime"
	"strings"
	"sync"
)

const (
	// SEFloor is the minimum SE floor below which a stochastic test is flagged hampa (QNT-03/QNT-14).
	SEFloor = 1e-12
	// MaxTStat is the |t_stat| upper threshold above which a stochastic test is flagged hampa.
	MaxTStat = 1e3
	// MaxCohenD is the |cohen_d| upper threshold above which a stochastic test is flagged hampa.
	MaxCohenD = 50.0
	// AnchorStochasticTests is m_A = 50 (A5: 30, A6: 18, A9: 2) for Bonferroni alpha = 0.01.
	AnchorStochasticTests = 50
	// RuntimeLimitSec is the K14 full-run time budget (600 s).
	RuntimeLimitSec = 600.0
	// PeakRSSLimitMB is the K14 peak memory budget (2 GiB = 2048 MiB).
	PeakRSSLimitMB = 2048.0
	// MaxArchiveBytes is the 8 MiB per-archive tracked size cap.
	MaxArchiveBytes = 8 * 1024 * 1024
)

// ZCritA computes the locked Bonferroni two-sided critical z-score for m_A = 50 at alpha = 0.01.
func ZCritA() float64 {
	return rng.InvNormCDF(1.0 - 0.01/(2.0*AnchorStochasticTests))
}

// AnchorResult matches the QNT-13/QNT-19 anchor schema.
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

// HypothesisResult records one of H1..H10 (without se/t_stat/cohen_d per QNT-19).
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

// VacuousFlag records a vacuous/hampa trigger (QNT-14).
type VacuousFlag struct {
	Criterion string `json:"criterion"`
	Trigger   string `json:"trigger"`
}

// CriteriaSummary counts statuses across K01..K14 (UMM-02 / QNT-09).
type CriteriaSummary struct {
	Total          int `json:"total"`
	Tercapai       int `json:"tercapai"`
	Sebagian       int `json:"sebagian"`
	BelumTercapai  int `json:"belum_tercapai"`
	Hampa          int `json:"hampa"`
	BelumDiketahui int `json:"belum_diketahui"`
}

// UniqueSectionSummary stores QNT-06 unique findings and explicit failure conditions (a)-(d).
type UniqueSectionSummary struct {
	LayerACells                   int     `json:"layer_a_cells"`
	LayerASeries                  int     `json:"layer_a_series"`
	LayerBCells                   int     `json:"layer_b_cells"`
	LayerCCells                   int     `json:"layer_c_cells"`
	SizeMultipleVsLargestSim      int     `json:"size_multiple_vs_largest_sim"`
	M1PeakOptionCostBP            float64 `json:"m1_peak_option_cost_bp"`
	M1PeakIncentivePct            float64 `json:"m1_peak_incentive_pct"`
	M2PeakOptionCostBP            float64 `json:"m2_peak_option_cost_bp"`
	M2PeakIncentivePct            float64 `json:"m2_peak_incentive_pct"`
	M1NegConvNearMoneyCount       int     `json:"m1_neg_conv_near_money_count"`
	M1NegConvNearMoneyTotal       int     `json:"m1_neg_conv_near_money_total"`
	M1NegIODurCount               int     `json:"m1_neg_io_dur_count"`
	M2NegIODurCount               int     `json:"m2_neg_io_dur_count"`
	ConceptPairsTotal             int     `json:"concept_pairs_total"`
	ConceptViolOptNotFallOnLDown  int     `json:"concept_viol_opt_not_fall_when_L_falls"`
	ConceptViolOptFallOnLDown     int     `json:"concept_viol_opt_fall_when_L_falls"`
	ConceptViolOptNotFallTol05BP  int     `json:"concept_viol_opt_not_fall_tol_05bp"`
	LayerCSlopeMin                float64 `json:"layer_c_slope_min"`
	LayerCSlopeMax                float64 `json:"layer_c_slope_max"`
	LayerCSlopeMean               float64 `json:"layer_c_slope_mean"`
	FailCondA                     bool    `json:"fail_cond_a_deterministic"`
	FailCondB                     bool    `json:"fail_cond_b_hullwhite"`
	FailCondC                     bool    `json:"fail_cond_c_negconv_or_placebo"`
	FailCondD                     bool    `json:"fail_cond_d_mc_convergence"`
	MainClaimFailed               bool    `json:"main_claim_failed"`
}

// EvaluateCriterion is the single status-mapping function (QNT-11 / QNT-14 / UMM-02).
// Uses exact UMM-02 valid status strings: "tercapai", "sebagian", "belum tercapai", "hampa", "belum diketahui".
func EvaluateCriterion(
	id string,
	measured, threshold float64,
	op string,
	seVal, tStat, cohenD float64,
	checkVacuous bool,
	flags *[]VacuousFlag,
) string {
	if math.IsNaN(measured) || math.IsInf(measured, 0) {
		return "belum diketahui"
	}
	if checkVacuous {
		var reasons []string
		if math.IsNaN(seVal) || seVal < SEFloor {
			reasons = append(reasons, fmt.Sprintf("se=%.3e < se_floor=%.0e", seVal, SEFloor))
		}
		if !math.IsNaN(tStat) && math.Abs(tStat) > MaxTStat {
			reasons = append(reasons, fmt.Sprintf("|t_stat|=%.3e > %.0e", math.Abs(tStat), MaxTStat))
		}
		if !math.IsNaN(cohenD) && math.Abs(cohenD) > MaxCohenD {
			reasons = append(reasons, fmt.Sprintf("|cohen_d|=%.3e > %.0f", math.Abs(cohenD), MaxCohenD))
		}
		if len(reasons) > 0 {
			*flags = append(*flags, VacuousFlag{
				Criterion: id,
				Trigger:   strings.Join(reasons, "; "),
			})
			return "hampa"
		}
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
		return "belum diketahui"
	}
	if ok {
		return "tercapai"
	}
	return "belum tercapai"
}

// CheckVacuousDetector runs all three synthetic vacuous probes (se < floor, |t| > 1e3, |d| > 50) (QNT-14/QNT-18).
func CheckVacuousDetector() (int, bool) {
	passed := 0
	var f1 []VacuousFlag
	if EvaluateCriterion("PROBE_SE", 1.0, 0.5, ">=", 0.0, 0.0, 0.0, true, &f1) == "hampa" && len(f1) == 1 {
		passed++
	}
	var f2 []VacuousFlag
	if EvaluateCriterion("PROBE_T", 1.0, 0.5, ">=", 1e-3, 1500.0, 0.0, true, &f2) == "hampa" && len(f2) == 1 {
		passed++
	}
	var f3 []VacuousFlag
	if EvaluateCriterion("PROBE_D", 1.0, 0.5, ">=", 1e-3, 10.0, 75.0, true, &f3) == "hampa" && len(f3) == 1 {
		passed++
	}
	return passed, passed == 3
}

// MeasureLoopAllocs measures heap allocations inside psa.EvalCell over 1000 cells using a preallocated workspace.
func MeasureLoopAllocs(tbl *psa.Tables) uint64 {
	ws := psa.NewWorkspace()
	// Warm up caches/stack before measuring.
	for i := 0; i < 45; i++ {
		_ = psa.EvalCell(tbl, 10, 360, 15, 0, 50, i, ws)
	}
	var m1, m2 runtime.MemStats
	runtime.ReadMemStats(&m1)
	for c := 0; c < 20; c++ {
		for pi := 0; pi < len(tbl.PSAGrid); pi++ {
			_ = psa.EvalCell(tbl, c%len(tbl.CBP), 360, (c+5)%len(tbl.YBP), 0, 50, pi, ws)
		}
	}
	runtime.ReadMemStats(&m2)
	if m2.Mallocs >= m1.Mallocs {
		return m2.Mallocs - m1.Mallocs
	}
	return 0
}

// FixedPRNGVectors returns the reference first 2 words from SplitMix64(Seed) and Xoshiro256PP(Seed).
func FixedPRNGVectors() (sm0, sm1, xo0, xo1 uint64) {
	sm := rng.NewSplitMix64(grid.Seed)
	sm0 = sm.Next()
	sm1 = sm.Next()
	xo := rng.NewXoshiro256PP(grid.Seed)
	xo0 = xo.Next()
	xo1 = xo.Next()
	return
}

// RunAnchors evaluates A1..A10 deterministically.
func RunAnchors(
	tbl *psa.Tables,
	resA grid.LayerAResult,
	resB grid.LayerBResult,
	mb grid.MiniBundle,
	a5Paths int,
	a6Steps int,
	workers int,
) []AnchorResult {
	if workers < 1 {
		workers = 1
	}
	zCrit := ZCritA()
	anchors := make([]AnchorResult, 0, 10)
	add := func(id string, anchorVal, est, tol float64, method string) {
		absErr := math.Abs(est - anchorVal)
		var flags []VacuousFlag
		st := EvaluateCriterion(id, absErr, tol, "<=", 1.0, 0.0, 0.0, false, &flags)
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

	// A1: Annuity closed form on PSA=0, s=0 (21,600 cells in full).
	add("A1", 0.0, resA.MaxAnnuityErr, 1e-12, "independent_method")

	// A2: Exact par identity y_bp == c_bp - s_bp (108,000 cells in full).
	add("A2", 0.0, resA.MaxParErr, 1e-12, "exact")

	// A3: Principal conservation & min_balance >= -1e-15 across all Layer A cells.
	a3Err := resA.MaxPrinErr
	if resA.GlobalMinBal < -1e-15 {
		excess := -1e-15 - resA.GlobalMinBal
		if excess > a3Err {
			a3Err = excess
		}
	}
	add("A3", 0.0, a3Err, 1e-12, "exact")

	// A4: Yield round-trip via Newton across all Layer A cells.
	a4Err := resA.MaxYieldRTErr
	if resA.NewtonFailCount > 0 && a4Err <= 1e-10 {
		a4Err = 1.0
	}
	add("A4", 0.0, a4Err, 1e-10, "independent_method")

	// A5: Hull–White martingale mean D(T) over a5Paths (200,000 in full) at T in {1,5,10,20,30} across 6 (a, sigma),
	// plus affine P(0, T; x=0) == P(0, T) within 1e-14.
	matMonths := [5]int{12, 60, 120, 240, 360}
	combos := make([][2]float64, 0, 6)
	for _, a := range grid.LayerBA {
		for _, sig := range grid.LayerBSigma {
			combos = append(combos, [2]float64{a, sig})
		}
	}
	maxZ5 := 0.0
	maxAffErr := 0.0
	for ci, pair := range combos {
		a, sig := pair[0], pair[1]
		sp := hullwhite.NewStepParams(a, sig, hullwhite.DT)
		var intPhi [5]float64
		var p0 [5]float64
		for mi, m := range matMonths {
			T := float64(m) * hullwhite.DT
			p0[mi] = curve.DiscountP0(T, 0.0)
			intPhi[mi] = curve.NegLogP0(T, 0.0) + 0.5*hullwhite.V(0.0, T, a, sig)
			aff := hullwhite.BondPriceAt(0.0, T, 0.0, a, sig, 0.0)
			if d := math.Abs(aff - p0[mi]); d > maxAffErr {
				maxAffErr = d
			}
		}

		// Parallelize paths across workers, summing in worker-ID order for determinism.
		type partSum struct {
			sum   [5]float64
			sqSum [5]float64
		}
		parts := make([]partSum, workers)
		var wg sync.WaitGroup
		wg.Add(workers)
		for w := 0; w < workers; w++ {
			pStart := w * a5Paths / workers
			pEnd := (w + 1) * a5Paths / workers
			go func(wID, s, e int) {
				defer wg.Done()
				var ps partSum
				for p := s; p < e; p++ {
					pSeed := grid.Seed ^ 0xA5000000 ^ (uint64(ci+1) * 0x9e3779b97f4a7c15) ^ (uint64(p+1) * 0xbf58476d1ce4e5b9)
					r := rng.NewXoshiro256PP(pSeed)
					x, integ := 0.0, 0.0
					mIdx := 0
					for mo := 1; mo <= 360; mo++ {
						z1, z2 := r.NormPair()
						x, integ = sp.Step(x, integ, z1, z2)
						if mo == matMonths[mIdx] {
							df := math.Exp(-intPhi[mIdx] - integ)
							ps.sum[mIdx] += df
							ps.sqSum[mIdx] += df * df
							mIdx++
							if mIdx == 5 {
								break
							}
						}
					}
				}
				parts[wID] = ps
			}(w, pStart, pEnd)
		}
		wg.Wait()

		nf := float64(a5Paths)
		for mi := 0; mi < 5; mi++ {
			sum, sqSum := 0.0, 0.0
			for w := 0; w < workers; w++ {
				sum += parts[w].sum[mi]
				sqSum += parts[w].sqSum[mi]
			}
			mean := sum / nf
			varEmp := (sqSum - nf*mean*mean) / float64(a5Paths-1)
			if varEmp < 0.0 {
				varEmp = 0.0
			}
			se := math.Sqrt(varEmp / nf)
			z := math.Abs(mean-p0[mi]) / se
			if z > maxZ5 {
				maxZ5 = z
			}
		}
	}
	if maxAffErr > 1e-14 {
		maxZ5 = 999.0
	}
	add("A5", 0.0, maxZ5, zCrit, "independent_method")

	// A6: Exact simulation 1-step moments (Var(x), Var(dI), Cov(x, dI)) over a6Steps (10^6 in full) across 6 (a, sigma).
	a6Results := make([]float64, len(combos))
	var wg6 sync.WaitGroup
	w6 := workers
	if w6 > len(combos) {
		w6 = len(combos)
	}
	wg6.Add(w6)
	for w := 0; w < w6; w++ {
		go func(wID int) {
			defer wg6.Done()
			for ci := wID; ci < len(combos); ci += w6 {
				a, sig := combos[ci][0], combos[ci][1]
				sp := hullwhite.NewStepParams(a, sig, hullwhite.DT)
				r := rng.NewXoshiro256PP(grid.Seed ^ 0xA6000000 ^ (uint64(ci+1) * 0x94d049bb133111eb))
				sx, si, sxx, sii, sxi := 0.0, 0.0, 0.0, 0.0, 0.0
				for k := 0; k < a6Steps; k++ {
					z1, z2 := r.NormPair()
					xn, in := sp.Step(0.0, 0.0, z1, z2)
					sx += xn
					si += in
					sxx += xn * xn
					sii += in * in
					sxi += xn * in
				}
				nf := float64(a6Steps)
				mx, mi := sx/nf, si/nf
				vx := (sxx - nf*mx*mx) / float64(a6Steps-1)
				vi := (sii - nf*mi*mi) / float64(a6Steps-1)
				cov := (sxi - nf*mx*mi) / float64(a6Steps-1)

				seVx := sp.VarX * math.Sqrt(2.0/float64(a6Steps-1))
				seVi := sp.VarDI * math.Sqrt(2.0/float64(a6Steps-1))
				seCov := math.Sqrt((sp.VarX*sp.VarDI + sp.CovXDI*sp.CovXDI) / float64(a6Steps-1))

				zx := math.Abs(vx-sp.VarX) / seVx
				zi := math.Abs(vi-sp.VarDI) / seVi
				zc := math.Abs(cov-sp.CovXDI) / seCov
				mz := math.Max(zx, math.Max(zi, zc))
				a6Results[ci] = mz
			}
		}(w)
	}
	wg6.Wait()
	maxZ6 := 0.0
	for _, z := range a6Results {
		if z > maxZ6 {
			maxZ6 = z
		}
	}
	add("A6", 0.0, maxZ6, zCrit, "independent_method")

	// A7: Strip decomposition CF_IO + CF_PO == CF_PT and price_io + price_po == price_pt across all 810 cells.
	a7Err := math.Max(resB.MaxStripCFDiff, resB.MaxStripPrice)
	add("A7", 0.0, a7Err, 1e-12, "exact")

	// A8: OAS round-trip and Z-spread residual across all 810 cells.
	a8Err := math.Max(resB.MaxOASRTErr, resB.MaxZResid)
	if resB.SolverFailCount > 0 && a8Err <= 1e-8 {
		a8Err = 1.0
	}
	add("A8", 0.0, a8Err, 1e-8, "exact")

	// A9: PRNG fixed vector + mean/var z-score + MulNoFMA check.
	sm0, sm1, xo0, xo1 := FixedPRNGVectors()
	smCheck := rng.NewSplitMix64(grid.Seed)
	xoCheck := rng.NewXoshiro256PP(grid.Seed)
	vecOK := smCheck.Next() == sm0 && smCheck.Next() == sm1 && xoCheck.Next() == xo0 && xoCheck.Next() == xo1
	const nA9 = 100000
	r9 := rng.NewXoshiro256PP(grid.Seed ^ 0xA9000000)
	s9, ss9 := 0.0, 0.0
	for i := 0; i < nA9; i++ {
		u := r9.UnitOpen()
		s9 += u
		ss9 += u * u
	}
	m9 := s9 / nA9
	v9 := (ss9 - nA9*m9*m9) / float64(nA9-1)
	zM9 := math.Abs(m9-0.5) / math.Sqrt((1.0/12.0)/nA9)
	zV9 := math.Abs(v9-1.0/12.0) / math.Sqrt((1.0/180.0)/nA9)
	maxZ9 := math.Max(zM9, zV9)
	aFMA := 1.0 + math.Ldexp(1.0, -27)
	bFMA := 1.0 - math.Ldexp(1.0, -27)
	if !vecOK || rng.MulNoFMA(1e16, 1.0, -1e16) != 0.0 || rng.MulNoFMA(aFMA, bFMA, -1.0) != 0.0 {
		maxZ9 = 999.0
	}
	add("A9", 0.0, maxZ9, zCrit, "exact")

	// A10: Order placebo (PLB_ORDER): shuffled series/cell execution order gives identical tree checksum.
	chkRef := grid.RunMiniChecksum(tbl, mb, 2, nil, nil)
	ordA := make([]int, len(mb.SeriesA))
	for i := range ordA {
		ordA[i] = i
	}
	ordB := make([]int, len(mb.SpecsB))
	for i := range ordB {
		ordB[i] = i
	}
	r10 := rng.NewXoshiro256PP(grid.Seed ^ 0xA1000000)
	for i := len(ordA) - 1; i > 0; i-- {
		j := int(r10.Next() % uint64(i+1))
		ordA[i], ordA[j] = ordA[j], ordA[i]
	}
	for i := len(ordB) - 1; i > 0; i-- {
		j := int(r10.Next() % uint64(i+1))
		ordB[i], ordB[j] = ordB[j], ordB[i]
	}
	chkShuf := grid.RunMiniChecksum(tbl, mb, 2, ordA, ordB)
	diff10 := 0.0
	if chkRef != chkShuf {
		diff10 = 1.0
	}
	add("A10", 0.0, diff10, 0.0, "exact")

	return anchors
}

// RunHypotheses evaluates H1..H10 and builds the QNT-06 unique section summary.
func RunHypotheses(
	resA grid.LayerAResult,
	resB grid.LayerBResult,
	resC grid.LayerCResult,
	anchors []AnchorResult,
) ([]HypothesisResult, UniqueSectionSummary) {
	byID := make(map[string]grid.LayerBCellResult, len(resB.Cells))
	for _, r := range resB.Cells {
		byID[r.Spec.ID] = r
	}

	hyps := make([]HypothesisResult, 0, 10)
	addH := func(id, claim, stat string, measured, threshold float64, op string) {
		var flags []VacuousFlag
		st := EvaluateCriterion(id, measured, threshold, op, 1.0, 0.0, 0.0, false, &flags)
		hyps = append(hyps, HypothesisResult{
			ID:        id,
			Claim:     claim,
			Statistic: stat,
			Measured:  measured,
			Threshold: threshold,
			Status:    st,
		})
	}

	// H1, H2, H3 from Layer A.
	addH("H1", "wal and mac_dur non-increasing in PSA across all 108,000 series", "violations", float64(resA.ViolH1), 0.0, "==")
	addH("H2", "premium price non-increasing, discount price non-decreasing in PSA", "violations", float64(resA.ViolH2), 0.0, "==")
	addH("H3", "deterministic mod_dur > 0 and eff_conv > 0 across all 4,860,000 cells", "violations", float64(resA.ViolH3), 0.0, "==")

	// H4: M1 near-the-money incentive in [-0.25%, +1.75%], eff_conv_pt < 0 on >= 75%.
	h4Pass, h4Tot := 0, 0
	// H5: M1 eff_dur_io < 0 on >= 75% of 270 cells.
	h5Pass, h5Tot := 0, 0
	m2NegIO := 0
	// H9 (PLB_M0_NOREFI): M0 |option_cost| <= 3*se_spread, eff_conv_pt > 0, eff_dur_io > 0 on all 270 cells.
	violH9 := 0

	m1PeakOpt, m1PeakInc := -1e9, 0.0
	m2PeakOpt, m2PeakInc := -1e9, 0.0

	for _, r := range resB.Cells {
		switch r.Spec.Model {
		case prepay.M0:
			if math.Abs(r.OptionCost) > 3.0*r.SESpread || !(r.EffConvPT > 0.0) || !(r.EffDurIO > 0.0) {
				violH9++
			}
		case prepay.M1:
			h5Tot++
			if r.EffDurIO < 0.0 {
				h5Pass++
			}
			if r.Incentive >= -0.0025 && r.Incentive <= 0.0175 {
				h4Tot++
				if r.EffConvPT < 0.0 {
					h4Pass++
				}
			}
			if r.OptionCost > m1PeakOpt {
				m1PeakOpt = r.OptionCost
				m1PeakInc = r.Incentive
			}
		case prepay.M2:
			if r.EffDurIO < 0.0 {
				m2NegIO++
			}
			if r.OptionCost > m2PeakOpt {
				m2PeakOpt = r.OptionCost
				m2PeakInc = r.Incentive
			}
		}
	}
	h4Prop := 0.0
	if h4Tot > 0 {
		h4Prop = float64(h4Pass) / float64(h4Tot)
	}
	h5Prop := 0.0
	if h5Tot > 0 {
		h5Prop = float64(h5Pass) / float64(h5Tot)
	}
	addH("H4", "M1 near-money (incentive in [-0.25%, 1.75%]): eff_conv_pt < 0", "proportion", h4Prop, 0.75, ">=")
	addH("H5", "M1: eff_dur_io < 0 across 270 cells", "proportion", h5Prop, 0.75, ">=")

	// Helper to locate Layer B cell by exact grid indices -> ID lookup.
	cellIDAt := func(ci, li, si, ai, mi int) string {
		idx := (((ci*len(grid.LayerBLBP)+li)*len(grid.LayerBSigma)+si)*len(grid.LayerBA)+ai)*len(grid.LayerBModels) + mi
		return fmt.Sprintf("HN_B_%03d", idx)
	}

	// H6: Hump-shaped option cost for each of 60 groups (model in {M1, M2}, c, sigma, a):
	// argmax_L option_cost occurs at incentive in [-0.25%, +1.25%] on >= 90% of groups.
	// Also count concept-table monotonicity violations over all 480 adjacent L pairs.
	h6Pass, h6Tot := 0, 0
	conceptPairs, violNotFall, violFall, violNotFallTol := 0, 0, 0, 0
	for mi := 1; mi <= 2; mi++ { // M1, M2
		for ci := range grid.LayerBCBP {
			for si := range grid.LayerBSigma {
				for ai := range grid.LayerBA {
					bestOpt := -1e9
					bestInc := 0.0
					found := 0
					var prev grid.LayerBCellResult
					hasPrev := false
					for li := range grid.LayerBLBP {
						cell, ok := byID[cellIDAt(ci, li, si, ai, mi)]
						if !ok {
							continue
						}
						found++
						if cell.OptionCost > bestOpt {
							bestOpt = cell.OptionCost
							bestInc = cell.Incentive
						}
						if hasPrev {
							// prev has lower L (li-1), cell has higher L (li).
							// Dropping rate L: from higher L (cell) to lower L (prev).
							conceptPairs++
							if prev.OptionCost < cell.OptionCost {
								violNotFall++
							}
							if prev.OptionCost < cell.OptionCost-5e-5 {
								violNotFallTol++
							}
							if prev.OptionCost > cell.OptionCost {
								violFall++
							}
						}
						prev = cell
						hasPrev = true
					}
					if found > 0 {
						h6Tot++
						if bestInc >= -0.0025 && bestInc <= 0.0125 {
							h6Pass++
						}
					}
				}
			}
		}
	}
	h6Prop := 0.0
	if h6Tot > 0 {
		h6Prop = float64(h6Pass) / float64(h6Tot)
	}
	addH("H6", "M1/M2 option_cost hump peak in incentive [-0.25%, 1.25%] across 60 groups", "proportion", h6Prop, 0.90, ">=")

	// H7: Vega: M1/M2 option_cost non-decreasing from sigma=0.005 -> 0.010 -> 0.015 (tol 0.5 bp = 5e-5) on >= 90% of 180 series.
	h7Pass, h7Tot := 0, 0
	for mi := 1; mi <= 2; mi++ {
		for ci := range grid.LayerBCBP {
			for li := range grid.LayerBLBP {
				for ai := range grid.LayerBA {
					c0, ok0 := byID[cellIDAt(ci, li, 0, ai, mi)]
					c1, ok1 := byID[cellIDAt(ci, li, 1, ai, mi)]
					c2, ok2 := byID[cellIDAt(ci, li, 2, ai, mi)]
					if ok0 && ok1 && ok2 {
						h7Tot++
						if c1.OptionCost >= c0.OptionCost-5e-5 && c2.OptionCost >= c1.OptionCost-5e-5 {
							h7Pass++
						}
					}
				}
			}
		}
	}
	h7Prop := 0.0
	if h7Tot > 0 {
		h7Prop = float64(h7Pass) / float64(h7Tot)
	}
	addH("H7", "M1/M2 option_cost non-decreasing in sigma (tol 0.5 bp) across 180 series", "proportion", h7Prop, 0.90, ">=")

	// H8: Burnout lowers option_cost: option_cost(M2) <= option_cost(M1) + 0.5 bp on >= 90% of 270 pairs.
	h8Pass, h8Tot := 0, 0
	for ci := range grid.LayerBCBP {
		for li := range grid.LayerBLBP {
			for si := range grid.LayerBSigma {
				for ai := range grid.LayerBA {
					c1, ok1 := byID[cellIDAt(ci, li, si, ai, 1)]
					c2, ok2 := byID[cellIDAt(ci, li, si, ai, 2)]
					if ok1 && ok2 {
						h8Tot++
						if c2.OptionCost <= c1.OptionCost+5e-5 {
							h8Pass++
						}
					}
				}
			}
		}
	}
	h8Prop := 0.0
	if h8Tot > 0 {
		h8Prop = float64(h8Pass) / float64(h8Tot)
	}
	addH("H8", "burnout reduces option_cost: M2 <= M1 + 0.5 bp across 270 pairs", "proportion", h8Prop, 0.90, ">=")

	// H9 (PLB_M0_NOREFI): M0 placebo.
	addH("H9", "PLB_M0_NOREFI: |option_cost| <= 3*se_spread, eff_conv_pt > 0, eff_dur_io > 0 across 270 M0 cells", "violations", float64(violH9), 0.0, "==")

	// H10: Layer C MC convergence slope in [-0.70, -0.30] on >= 10 of 12 cells (proportion >= 0.83).
	h10Pass, h10Tot := 0, len(resC.Cells)
	slopeMin, slopeMax, slopeSum := 1e9, -1e9, 0.0
	for _, c := range resC.Cells {
		if c.Slope >= -0.70 && c.Slope <= -0.30 {
			h10Pass++
		}
		if c.Slope < slopeMin {
			slopeMin = c.Slope
		}
		if c.Slope > slopeMax {
			slopeMax = c.Slope
		}
		slopeSum += c.Slope
	}
	h10Prop := 0.0
	slopeMean := 0.0
	if h10Tot > 0 {
		h10Prop = float64(h10Pass) / float64(h10Tot)
		slopeMean = slopeSum / float64(h10Tot)
	}
	addH("H10", "Layer C MC convergence slope in [-0.70, -0.30] on >= 10/12 cells", "proportion", h10Prop, 0.83, ">=")

	// Build QNT-06 failure conditions (a)-(d) directly from evaluated anchors & hypotheses.
	aMap := make(map[string]AnchorResult, len(anchors))
	for _, a := range anchors {
		aMap[a.ID] = a
	}
	hMap := make(map[string]HypothesisResult, len(hyps))
	for _, h := range hyps {
		hMap[h.ID] = h
	}
	failA := aMap["A1"].Status != "tercapai" || aMap["A2"].Status != "tercapai" ||
		aMap["A3"].Status != "tercapai" || aMap["A4"].Status != "tercapai" ||
		hMap["H1"].Status != "tercapai" || hMap["H2"].Status != "tercapai" || hMap["H3"].Status != "tercapai"
	failB := aMap["A5"].Status != "tercapai" || aMap["A6"].Status != "tercapai"
	failC := hMap["H4"].Status != "tercapai" || hMap["H9"].Status != "tercapai"
	failD := hMap["H10"].Status != "tercapai"

	uniq := UniqueSectionSummary{
		LayerACells:                  resA.CellCount,
		LayerASeries:                 resA.SeriesCount,
		LayerBCells:                  len(resB.Cells),
		LayerCCells:                  len(resC.Cells),
		SizeMultipleVsLargestSim:     resA.CellCount / grid.LargestSimScenarios,
		M1PeakOptionCostBP:           m1PeakOpt * 1e4,
		M1PeakIncentivePct:           m1PeakInc * 100.0,
		M2PeakOptionCostBP:           m2PeakOpt * 1e4,
		M2PeakIncentivePct:           m2PeakInc * 100.0,
		M1NegConvNearMoneyCount:      h4Pass,
		M1NegConvNearMoneyTotal:      h4Tot,
		M1NegIODurCount:              h5Pass,
		M2NegIODurCount:              m2NegIO,
		ConceptPairsTotal:            conceptPairs,
		ConceptViolOptNotFallOnLDown: violNotFall,
		ConceptViolOptFallOnLDown:    violFall,
		ConceptViolOptNotFallTol05BP: violNotFallTol,
		LayerCSlopeMin:               slopeMin,
		LayerCSlopeMax:               slopeMax,
		LayerCSlopeMean:              slopeMean,
		FailCondA:                    failA,
		FailCondB:                    failB,
		FailCondC:                    failC,
		FailCondD:                    failD,
		MainClaimFailed:              failA || failB || failC || failD,
	}
	return hyps, uniq
}

// RunAudit captures real runtime audit evidence passed to BuildCriteria (no boolean literals per QNT-18).
type RunAudit struct {
	Mode              string
	SpecSHA           string
	ParityMatch       bool
	ParityHash        string
	VacuousProbes     int
	VacuousOK         bool
	LoopAllocs        uint64
	ArchivesOK        bool
	MaxArchiveBytes   int64
	ElapsedSec        float64
	PeakRSSMB         float64
	TrackedFilesCount int
}

// BuildCriteria evaluates K01..K14 strictly via EvaluateCriterion (QNT-11..QNT-19).
func BuildCriteria(
	resA grid.LayerAResult,
	resB grid.LayerBResult,
	resC grid.LayerCResult,
	anchors []AnchorResult,
	hyps []HypothesisResult,
	uniq UniqueSectionSummary,
	audit RunAudit,
) ([]CriterionResult, CriteriaSummary, []VacuousFlag) {
	flags := make([]VacuousFlag, 0)
	criteria := make([]CriterionResult, 0, 14)

	aMap := make(map[string]AnchorResult, len(anchors))
	for _, a := range anchors {
		aMap[a.ID] = a
	}
	hMap := make(map[string]HypothesisResult, len(hyps))
	for _, h := range hyps {
		hMap[h.ID] = h
	}

	totalNonFinite := resA.NonFiniteCount + resB.NonFiniteCount + resC.NonFiniteCount
	totalBoundsViol := resA.BoundsViolCount + resB.BoundsViolCount

	addK := func(id string, measured, threshold float64, op, mStr, tStr string) {
		st := EvaluateCriterion(id, measured, threshold, op, resB.MinSESpread, 0.0, 0.0, false, &flags)
		criteria = append(criteria, CriterionResult{
			ID:        id,
			Status:    st,
			Measured:  mStr,
			Threshold: tStr,
		})
	}

	// K01: Structure, volume, archives <= 8 MiB, 0 NaN/Inf/bounds violations.
	k01Pass := 0.0
	if audit.Mode == "full" {
		if resA.CellCount == 4860000 && resA.SeriesCount == 108000 &&
			len(resB.Cells) == 810 && len(resC.Cells) == 12 &&
			len(hyps) == 10 && totalNonFinite == 0 && totalBoundsViol == 0 &&
			audit.ArchivesOK && audit.MaxArchiveBytes <= MaxArchiveBytes {
			k01Pass = 1.0
		}
	} else {
		if resA.CellCount > 0 && len(resB.Cells) > 0 && len(resC.Cells) > 0 &&
			len(hyps) == 10 && totalNonFinite == 0 && totalBoundsViol == 0 &&
			audit.ArchivesOK && audit.MaxArchiveBytes <= MaxArchiveBytes {
			k01Pass = 1.0
		}
	}
	addK("K01", k01Pass, 1.0, "==",
		fmt.Sprintf("A=%d(series=%d),B=%d,C=%d,mult=%dx,non_finite=%d,bounds_viol=%d,max_gz=%dB",
			resA.CellCount, resA.SeriesCount, len(resB.Cells), len(resC.Cells),
			uniq.SizeMultipleVsLargestSim, totalNonFinite, totalBoundsViol, audit.MaxArchiveBytes),
		"A=4860000,B=810,C=12,mult=50x,non_finite=0,max_gz<=8MiB")

	// Paired anchor criteria K02..K06 (choose worst/failing anchor as QNT-13 representative so status <=> abs_error <= tolerance).
	pairAnchors := func(id, a1, a2 string) {
		r1, r2 := aMap[a1], aMap[a2]
		rep := r1
		if r1.Status == "tercapai" && r2.Status != "tercapai" {
			rep = r2
		} else if r1.Status == r2.Status {
			norm1 := r1.AbsError
			if r1.Tolerance > 0 {
				norm1 /= r1.Tolerance
			}
			norm2 := r2.AbsError
			if r2.Tolerance > 0 {
				norm2 /= r2.Tolerance
			}
			if norm2 > norm1 {
				rep = r2
			}
		}
		st := EvaluateCriterion(id, rep.AbsError, rep.Tolerance, "<=", 1.0, 0.0, 0.0, false, &flags)
		av, est, ae, tol := rep.AnchorValue, rep.Estimate, rep.AbsError, rep.Tolerance
		criteria = append(criteria, CriterionResult{
			ID:          id,
			Status:      st,
			Measured:    fmt.Sprintf("%s=%.3e,%s=%.3e", a1, r1.AbsError, a2, r2.AbsError),
			Threshold:   fmt.Sprintf("%s<=%.2e,%s<=%.2e", a1, r1.Tolerance, a2, r2.Tolerance),
			Kind:        "anchor",
			AnchorValue: &av,
			Estimate:    &est,
			AbsError:    &ae,
			Tolerance:   &tol,
			Method:      rep.Method,
		})
	}
	pairAnchors("K02", "A1", "A2")
	pairAnchors("K03", "A3", "A4")
	pairAnchors("K04", "A5", "A6")
	pairAnchors("K05", "A7", "A8")
	pairAnchors("K06", "A9", "A10")

	// K07: H1, H2, H3.
	k07Ok := 0.0
	if hMap["H1"].Status == "tercapai" && hMap["H2"].Status == "tercapai" && hMap["H3"].Status == "tercapai" {
		k07Ok = 1.0
	}
	addK("K07", k07Ok, 1.0, "==",
		fmt.Sprintf("H1=%g,H2=%g,H3=%g", hMap["H1"].Measured, hMap["H2"].Measured, hMap["H3"].Measured),
		"H1=0,H2=0,H3=0")

	// K08: H4, H5.
	k08Ok := 0.0
	if hMap["H4"].Status == "tercapai" && hMap["H5"].Status == "tercapai" {
		k08Ok = 1.0
	}
	addK("K08", k08Ok, 1.0, "==",
		fmt.Sprintf("H4=%.4f,H5=%.4f", hMap["H4"].Measured, hMap["H5"].Measured),
		"H4>=0.75,H5>=0.75")

	// K09: H6, H7, H8.
	k09Ok := 0.0
	if hMap["H6"].Status == "tercapai" && hMap["H7"].Status == "tercapai" && hMap["H8"].Status == "tercapai" {
		k09Ok = 1.0
	}
	addK("K09", k09Ok, 1.0, "==",
		fmt.Sprintf("H6=%.4f,H7=%.4f,H8=%.4f", hMap["H6"].Measured, hMap["H7"].Measured, hMap["H8"].Measured),
		"H6>=0.90,H7>=0.90,H8>=0.90")

	// K10: H9 placebo M0.
	addK("K10", hMap["H9"].Measured, 0.0, "==",
		fmt.Sprintf("H9_viol=%g", hMap["H9"].Measured),
		"H9_viol=0")

	// K11: H10 Layer C MC convergence.
	addK("K11", hMap["H10"].Measured, 0.83, ">=",
		fmt.Sprintf("H10=%.4f(slopes=[%.3f,%.3f])", hMap["H10"].Measured, uniq.LayerCSlopeMin, uniq.LayerCSlopeMax),
		"H10>=0.83(>=10/12)")

	// K12: Unique section (QNT-06) + explicit failure conditions (a)-(d).
	k12Fail := 0.0
	if uniq.MainClaimFailed {
		k12Fail = 1.0
	}
	addK("K12", k12Fail, 0.0, "==",
		fmt.Sprintf("fail_a=%v,fail_b=%v,fail_c=%v,fail_d=%v,concept_viol=%d/%d",
			uniq.FailCondA, uniq.FailCondB, uniq.FailCondC, uniq.FailCondD,
			uniq.ConceptViolOptNotFallOnLDown, uniq.ConceptPairsTotal),
		"main_claim_failed=false")

	// K13: Vacuous/hampa detector probes + min_se_spread >= SEFloor.
	k13Val := 0.0
	if audit.VacuousOK && resB.MinSESpread >= SEFloor {
		k13Val = 1.0
	}
	addK("K13", k13Val, 1.0, "==",
		fmt.Sprintf("probes=%d/3,min_se_spread=%.4e,flags=%d", audit.VacuousProbes, resB.MinSESpread, len(flags)),
		"probes=3/3,min_se_spread>=1e-12")

	// K14: Determinism, parity 1/2/4/8, spec_sha256, loop_allocs=0, runtime <= 600s, peak_rss <= 2048 MiB.
	shaPrefix := audit.SpecSHA
	if len(shaPrefix) > 12 {
		shaPrefix = shaPrefix[:12]
	}
	coreOK := audit.ParityMatch && len(audit.SpecSHA) == 64 && totalNonFinite == 0 && audit.LoopAllocs == 0
	budgetOK := audit.ElapsedSec <= RuntimeLimitSec && audit.PeakRSSMB <= PeakRSSLimitMB
	var k14Status string
	if coreOK && budgetOK {
		k14Status = EvaluateCriterion("K14", 1.0, 1.0, "==", resB.MinSESpread, 0.0, 0.0, false, &flags)
	} else if coreOK && !budgetOK {
		k14Status = "sebagian"
	} else {
		k14Status = EvaluateCriterion("K14", 0.0, 1.0, "==", resB.MinSESpread, 0.0, 0.0, false, &flags)
	}
	criteria = append(criteria, CriterionResult{
		ID:     "K14",
		Status: k14Status,
		Measured: fmt.Sprintf("parity_1248=%v(%s),spec_sha256=%s,loop_allocs=%d,elapsed=%.2fs,rss=%.2fMB",
			audit.ParityMatch, audit.ParityHash, shaPrefix, audit.LoopAllocs, audit.ElapsedSec, audit.PeakRSSMB),
		Threshold: "parity=true,spec_locked,loop_allocs=0,elapsed<=600s,rss<=2048MB",
	})

	var sum CriteriaSummary
	sum.Total = len(criteria)
	for _, c := range criteria {
		switch c.Status {
		case "tercapai":
			sum.Tercapai++
		case "sebagian":
			sum.Sebagian++
		case "belum tercapai":
			sum.BelumTercapai++
		case "hampa":
			sum.Hampa++
		default:
			sum.BelumDiketahui++
		}
	}
	return criteria, sum, flags
}

// CountLogicLines counts Go production logic lines (total, catalog, non-catalog) excluding *_test.go (QNT-15).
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
