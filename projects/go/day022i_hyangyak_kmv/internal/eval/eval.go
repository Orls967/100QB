package eval

import (
	"bufio"
	"crypto/sha256"
	"encoding/hex"
	"fmt"
	"hyangyak/internal/fixedpoint"
	"hyangyak/internal/grid"
	"hyangyak/internal/merton"
	"hyangyak/internal/rng"
	"hyangyak/internal/special"
	"io"
	"math"
	"os"
	"path/filepath"
	"sort"
	"strings"
)

const (
	LockedSpecSHA256 = "a156e2087c4f93010c598c50c6f297751cdaf7f7217955ada4ffd137e43a15f2"
	SEFloor          = 1e-12
	MaxAbsT          = 1e3
	MaxAbsD          = 50.0
)

type AnchorEntry struct {
	ID                  string  `json:"id"`
	Description         string  `json:"description"`
	AnchorValue         float64 `json:"anchor_value"`
	Estimate            float64 `json:"estimate"`
	AbsError            float64 `json:"abs_error"`
	Tolerance           float64 `json:"tolerance"`
	Method              string  `json:"method"`
	Status              string  `json:"status"`
	ConvergenceFailures int     `json:"convergence_failures,omitempty"`
}

type SlowSetDiag struct {
	SetID         string  `json:"set_id"`
	L             float64 `json:"L"`
	SigV          float64 `json:"sigV"`
	T             float64 `json:"T"`
	R             float64 `json:"r"`
	D1            float64 `json:"d1"`
	GPrime        float64 `json:"g_prime"`
	ItersNeeded   int     `json:"iters_needed"`
	Converged100k bool    `json:"converged_100k"`
	ErrAt1000     float64 `json:"err_at_1000"`
	ErrAt100k     float64 `json:"err_at_100k"`
	Newton2DErr   float64 `json:"newton2d_err"`
}

type DiagnosticsReport struct {
	SpecMaxIterLimit     int           `json:"spec_max_iter_limit"`
	DiagMaxIterLimit     int           `json:"diag_max_iter_limit"`
	TotalNonConverged    int           `json:"total_non_converged_at_1000"`
	ConvergedWithin100k  int           `json:"converged_within_100k"`
	MinItersNeeded       int           `json:"min_iters_needed"`
	MedianItersNeeded    float64       `json:"median_iters_needed"`
	MaxItersNeeded       int           `json:"max_iters_needed"`
	MaxGPrime            float64       `json:"max_g_prime"`
	MaxErr100k           float64       `json:"max_err_100k"`
	MaxNewton2DErr       float64       `json:"max_newton2d_err"`
	SlowSets             []SlowSetDiag `json:"slow_sets"`
}

// BuildSlowDiagnostics re-runs all noiseless sets that did not converge in SPEC's 1000-iter cap
// with a 100,000-iteration budget and records exact |g'| and iterations needed.
func BuildSlowDiagnostics(results []grid.SetResult) DiagnosticsReport {
	const diagLimit = 100000
	slow := make([]SlowSetDiag, 0, 128)
	iters := make([]int, 0, 128)
	conv100k := 0
	maxGP := 0.0
	maxErr100k := 0.0
	maxN2D := 0.0
	for _, r := range results {
		if r.ExactConverged {
			continue
		}
		res100k := fixedpoint.SolveWithMaxIter(r.ETrue, r.SigETrue, r.Spec.L, r.Spec.R, r.Spec.T, diagLimit)
		vs := r.Spec.SigV * math.Sqrt(r.Spec.T)
		d1 := (math.Log(1.0/r.Spec.L) + (r.Spec.R+0.5*r.Spec.SigV*r.Spec.SigV)*r.Spec.T) / vs
		gp := r.ContractionRateTheory
		err1000 := math.Max(math.Abs(r.VEst-1.0), math.Abs(r.SigVEst-r.Spec.SigV))
		err100k := math.Max(math.Abs(res100k.V-1.0), math.Abs(res100k.SigV-r.Spec.SigV))
		if res100k.Converged {
			conv100k++
		}
		if gp > maxGP {
			maxGP = gp
		}
		if err100k > maxErr100k {
			maxErr100k = err100k
		}
		if r.Newton2DErr > maxN2D {
			maxN2D = r.Newton2DErr
		}
		iters = append(iters, res100k.Iters)
		slow = append(slow, SlowSetDiag{
			SetID:         r.Spec.ID,
			L:             r.Spec.L,
			SigV:          r.Spec.SigV,
			T:             r.Spec.T,
			R:             r.Spec.R,
			D1:            d1,
			GPrime:        gp,
			ItersNeeded:   res100k.Iters,
			Converged100k: res100k.Converged,
			ErrAt1000:     err1000,
			ErrAt100k:     err100k,
			Newton2DErr:   r.Newton2DErr,
		})
	}
	minIt, maxIt := 0, 0
	medIt := 0.0
	if len(iters) > 0 {
		sort.Ints(iters)
		minIt = iters[0]
		maxIt = iters[len(iters)-1]
		mid := len(iters) / 2
		if len(iters)%2 == 1 {
			medIt = float64(iters[mid])
		} else {
			medIt = 0.5 * float64(iters[mid-1]+iters[mid])
		}
	}
	return DiagnosticsReport{
		SpecMaxIterLimit:    1000,
		DiagMaxIterLimit:    diagLimit,
		TotalNonConverged:   len(slow),
		ConvergedWithin100k: conv100k,
		MinItersNeeded:      minIt,
		MedianItersNeeded:   medIt,
		MaxItersNeeded:      maxIt,
		MaxGPrime:           maxGP,
		MaxErr100k:          maxErr100k,
		MaxNewton2DErr:      maxN2D,
		SlowSets:            slow,
	}
}

type HypothesisEntry struct {
	ID       string `json:"id"`
	Claim    string `json:"claim"`
	StatType string `json:"stat_type"`
	Measured any    `json:"measured"`
	Status   string `json:"status"`
}

type CriterionEntry struct {
	ID          string   `json:"id"`
	Status      string   `json:"status"`
	Measured    any      `json:"measured"`
	Threshold   any      `json:"threshold"`
	Kind        string   `json:"kind,omitempty"`
	AnchorValue *float64 `json:"anchor_value,omitempty"`
	Estimate    *float64 `json:"estimate,omitempty"`
	AbsError    *float64 `json:"abs_error,omitempty"`
	Tolerance   *float64 `json:"tolerance,omitempty"`
	Method      string   `json:"method,omitempty"`
}

type VacuousFlag struct {
	Criterion string `json:"criterion"`
	Trigger   string `json:"trigger"`
}

type RuntimeInfo struct {
	ElapsedSec float64 `json:"elapsed_sec"`
	PeakRSSMB  float64 `json:"peak_rss_mb"`
	GoVersion  string  `json:"go_version"`
	Arch       string  `json:"arch"`
	Workers    int     `json:"workers"`
}

type ResultsReport struct {
	Project              string            `json:"project"`
	Seed                 uint64            `json:"seed"`
	Workers              int               `json:"workers"`
	TestsCount           int               `json:"tests_count"`
	RunCompletedNoErrors bool              `json:"run_completed_without_errors"`
	SpecSHA256           string            `json:"spec_sha256"`
	GridChecksumFNV1a    string            `json:"grid_checksum_fnv1a"`
	Anchors              []AnchorEntry     `json:"anchors"`
	Hypotheses           []HypothesisEntry `json:"hypotheses"`
	CriteriaSummary      map[string]int    `json:"criteria_summary"`
	Criteria             []CriterionEntry  `json:"criteria"`
	Runtime              RuntimeInfo       `json:"runtime"`
	VacuousFlags         []VacuousFlag     `json:"vacuous_flags"`
	LogicLinesTotal      int               `json:"logic_lines_total"`
	LogicLinesCatalog    int               `json:"logic_lines_catalog"`
	LogicLinesNonCatalog int               `json:"logic_lines_non_catalog"`
	TheoryItemsTotal     int               `json:"theory_items_total"`
	TheoryItemsUnique    int               `json:"theory_items_unique"`
	DataSource           string            `json:"data_source"`
	UniqueAnalysis       map[string]any    `json:"unique_analysis"`
}

// CheckVacuous evaluates QNT-14 vacuousness triggers.
func CheckVacuous(se, tStat, cohenD float64) (bool, string) {
	if math.IsNaN(se) || math.IsNaN(tStat) || math.IsNaN(cohenD) {
		return true, "nan_statistic"
	}
	if se < SEFloor {
		return true, fmt.Sprintf("se_below_floor(%.3e<%.0e)", se, SEFloor)
	}
	if math.Abs(tStat) > MaxAbsT {
		return true, fmt.Sprintf("abs_t_exceeds_max(%.3e>%.0f)", math.Abs(tStat), MaxAbsT)
	}
	if math.Abs(cohenD) > MaxAbsD {
		return true, fmt.Sprintf("abs_d_exceeds_max(%.3e>%.0f)", math.Abs(cohenD), MaxAbsD)
	}
	return false, ""
}

// EvaluateCriterion maps measured results to standard status strings.
func EvaluateCriterion(vacuous, partial, passed bool) string {
	if vacuous {
		return "hampa"
	}
	if partial && passed {
		return "sebagian"
	}
	if passed {
		return "tercapai"
	}
	return "belum tercapai"
}

func ComputeSpecSHA256() string {
	for _, p := range []string{"SPEC.md", "../../SPEC.md"} {
		f, err := os.Open(p)
		if err != nil {
			continue
		}
		h := sha256.New()
		_, err = io.Copy(h, f)
		f.Close()
		if err == nil {
			return hex.EncodeToString(h.Sum(nil))
		}
	}
	return "missing"
}

func CountLogicLines() (total, catalog, nonCatalog int) {
	for _, root := range []string{"cmd", "internal"} {
		_ = filepath.Walk(root, func(path string, info os.FileInfo, err error) error {
			if err != nil || info.IsDir() || !strings.HasSuffix(path, ".go") || strings.HasSuffix(path, "_test.go") {
				return nil
			}
			f, err := os.Open(path)
			if err != nil {
				return nil
			}
			defer f.Close()
			sc := bufio.NewScanner(f)
			isCat := strings.Contains(path, "grid.go")
			for sc.Scan() {
				line := strings.TrimSpace(sc.Text())
				if line == "" || strings.HasPrefix(line, "//") {
					continue
				}
				total++
				if isCat {
					catalog++
				} else {
					nonCatalog++
				}
			}
			return nil
		})
	}
	return total, catalog, nonCatalog
}

func wilsonUpper(k, n int, z float64) float64 {
	if n <= 0 {
		return 1.0
	}
	p := float64(k) / float64(n)
	nf := float64(n)
	z2 := z * z
	denom := 1.0 + z2/nf
	center := (p + z2/(2.0*nf)) / denom
	half := (z * math.Sqrt((p*(1.0-p)+z2/(4.0*nf))/nf)) / denom
	hi := center + half
	if hi > 1 {
		hi = 1
	}
	return hi
}

func runAnchors(results []grid.SetResult, seed uint64) []AnchorEntry {
	// A1: N(x) vs Taylor/CF on [-8, 8]
	maxA1 := 0.0
	for i := -80; i <= 80; i++ {
		x := float64(i) * 0.1
		d := math.Abs(special.NormCDF(x) - special.NormCDFTaylorCF(x))
		if d > maxA1 {
			maxA1 = d
		}
	}

	// A2: Merton E vs 4000-pt Gauss-Legendre on 100 sets
	maxA2 := 0.0
	for i := 0; i < 100; i++ {
		r := results[i*430]
		eq := special.MertonLognormalQuad4000(1.0, r.Spec.SigV, r.Spec.L, r.Spec.R, r.Spec.T)
		d := math.Abs(eq - r.ETrue)
		if d > maxA2 {
			maxA2 = d
		}
	}

	// A3, A4, A5, A7 across 43,200 sets
	maxA3, maxA4, maxA5, maxA7 := 0.0, 0.0, 0.0, 0.0
	a4Fails := 0
	for _, r := range results {
		if r.DeltaFDErr > maxA3 {
			maxA3 = r.DeltaFDErr
		}
		if !r.Newton2DConverged {
			a4Fails++
		}
		if r.Newton2DErr > maxA4 {
			maxA4 = r.Newton2DErr
		}
		if !r.ExactConverged {
			a4Fails++
		}
		eRec := math.Max(math.Abs(r.VEst-1.0), math.Abs(r.SigVEst-r.Spec.SigV))
		if eRec > maxA4 {
			maxA4 = eRec
		}
		if r.ExactConverged && r.IterExact >= 8 && r.ContractionRateObs > 0 {
			d := math.Abs(r.ContractionRateObs - r.ContractionRateTheory)
			if d > maxA5 {
				maxA5 = d
			}
		}
		if r.NoArbErr > maxA7 {
			maxA7 = r.NoArbErr
		}
	}

	// A6: Limit D -> 0 (D = 1e-8)
	eLim, sigELim, _, _, _ := merton.Forward(1.0, 0.25, 1e-8, 0.03, 1.0)
	fpLim := fixedpoint.Solve(eLim, sigELim, 1e-8, 0.03, 1.0)
	maxA6 := math.Max(math.Abs(fpLim.SigV-sigELim), math.Abs(fpLim.V-eLim))

	// A8: Normal sampler mean & var (m_A = 8)
	zCritA := rng.InvNormCDF(1.0 - 0.05/16.0)
	prngA8 := rng.New(seed ^ 0xA8A8A8A8)
	const nNorm = 10000
	var s1, s2 float64
	for i := 0; i < nNorm; i++ {
		z1, z2 := prngA8.NormPair()
		s1 += z1 + z2
		s2 += z1*z1 + z2*z2
	}
	totN := float64(2 * nNorm)
	mN := s1 / totN
	vN := (s2 - s1*s1/totN) / (totN - 1.0)
	zM := math.Abs(mN) / math.Sqrt(1.0/totN)
	zV := math.Abs(vN-1.0) / math.Sqrt(2.0/(totN-1.0))
	maxZ8 := math.Max(zM, zV)

	// A9: PRNG fixed vector & MulNoFMA
	p1 := rng.New(123456789)
	p2 := rng.New(123456789)
	a9Err := 0.0
	if p1.NextU64() != p2.NextU64() || math.Abs(rng.MulNoFMA(1+1e-8, 1-1e-8, -1)-(-1e-16)) > 1e-15 {
		a9Err = 1.0
	}

	// A10: CRN bit-exact placebo on REF set
	ref := []grid.ParamSet{results[13*1440+4*60].Spec}
	c1 := grid.RunGrid(ref, 40, 1, seed, false)
	c2 := grid.RunGrid(ref, 40, 2, seed, false)
	a10Err := 0.0
	if grid.ComputeGridChecksum(c1) != grid.ComputeGridChecksum(c2) {
		a10Err = 1.0
	}

	mk := func(id, desc string, anchor, est, tol float64, method string, convFails int) AnchorEntry {
		absErr := math.Abs(est - anchor)
		st := "belum tercapai"
		if convFails == 0 && absErr <= tol {
			st = "tercapai"
		}
		return AnchorEntry{
			ID:                  id,
			Description:         desc,
			AnchorValue:         anchor,
			Estimate:            est,
			AbsError:            absErr,
			Tolerance:           tol,
			Method:              method,
			Status:              st,
			ConvergenceFailures: convFails,
		}
	}

	return []AnchorEntry{
		mk("A1", "N(x) vs Taylor/continued-fraction on [-8,8]", 0, maxA1, 1e-12, "independent_method", 0),
		mk("A2", "Merton E vs 4000-pt Gauss-Legendre on 100 sets", 0, maxA2, 1e-9, "independent_method", 0),
		mk("A3", "Delta N(d1) vs central FD across 43,200 sets", 0, maxA3, 1e-6, "analytic", 0),
		mk("A4", "Noiseless recovery: fixed-point vs Newton 2D vs true", 0, maxA4, 1e-8, "independent_method", a4Fails),
		mk("A5", "Observed vs analytic contraction rate |g'| (iter>=8)", 0, maxA5, 5e-3, "analytic", 0),
		mk("A6", "Limit D->0 (1e-8): sigV_hat=sigE and V_hat=E", 0, maxA6, 1e-6, "analytic", 0),
		mk("A7", "No-arbitrage bounds & sigV_hat <= sigE", 0, maxA7, 1e-12, "exact", 0),
		mk("A8", "Normal sampler mean & variance max |z|", 0, maxZ8, zCritA, "exact", 0),
		mk("A9", "PRNG SplitMix64/xoshiro256++ & MulNoFMA", 0, a9Err, 0, "exact", 0),
		mk("A10", "CRN bit-exact two-path placebo", 0, a10Err, 0, "exact", 0),
	}
}

// EvaluateAll computes anchors, hypotheses, unique analysis, vacuous checks, and K01-K14.
func EvaluateAll(results []grid.SetResult, gzBytes int64, gzTracked bool, checksum string, elapsedSec, peakRSSMB float64, goVer, arch string, workers int) ResultsReport {
	anchors := runAnchors(results, grid.LockedSeed)
	aMap := make(map[string]AnchorEntry, len(anchors))
	for _, a := range anchors {
		aMap[a.ID] = a
	}

	zCrit := rng.InvNormCDF(1.0 - 0.05/20.0)
	vacFlags := make([]VacuousFlag, 0)

	// Index grid by (l, s, t, r) -> L*1440 + S*60 + T*5 + R
	at := func(li, si, ti, ri int) grid.SetResult {
		return results[li*1440+si*60+ti*5+ri]
	}

	// H1, H5, H6, H9, H10
	h1Fail := 0
	h5Pass := 0
	h6Pass, h6Total := 0, 0
	h10Viol := 0
	totalSolves := 0
	nanTotal := 0
	var nuFailCounts [5]int
	var nuSolveCounts [5]int
	var sumSlope float64
	var slopeValid int

	for _, r := range results {
		totalSolves += r.TotalSolves
		nanTotal += r.UnexpectedNaNCount
		if !r.ExactConverged || math.Abs(r.SigVEst-r.Spec.SigV) > 1e-8 {
			h1Fail++
		}
		if !math.IsNaN(r.DDSlope) {
			sumSlope += r.DDSlope
			slopeValid++
			if r.DDSlope >= 0.85 && r.DDSlope <= 1.15 {
				h5Pass++
			}
		}
		for ni := 1; ni <= 5; ni++ {
			nr := r.NuRows[ni]
			nuFailCounts[ni-1] += nr.FailCount
			nuSolveCounts[ni-1] += nr.Reps
			conv := nr.Reps - nr.FailCount
			if conv > 1 && nr.DDErrSD > 0 {
				h6Total++
				se := nr.DDErrSD / math.Sqrt(float64(conv))
				if math.Abs(nr.DDErrMean) <= zCrit*se {
					h6Pass++
				}
			}
		}
		if r.ScaleInvErr > 1e-9 {
			h10Viol++
		}
	}

	// H2, H7, H8: across 1440 (S, T, R) groups over L=0..29
	h2Pass := 0
	h7Viol := 0
	h8Viol := 0
	for si := 0; si < 24; si++ {
		for ti := 0; ti < 12; ti++ {
			for ri := 0; ri < 5; ri++ {
				mono := true
				for li := 0; li < 30; li++ {
					cur := at(li, si, ti, ri)
					if cur.SigVEst > cur.SigETrue+1e-12 {
						h8Viol++
					}
					if li > 0 {
						prev := at(li-1, si, ti, ri)
						if cur.IterExact < prev.IterExact {
							mono = false
						}
						if cur.DDTrue >= prev.DDTrue {
							h7Viol++
						}
						if (cur.SigETrue / cur.SigVEst) <= (prev.SigETrue / prev.SigVEst) {
							h8Viol++
						}
					}
				}
				if mono {
					h2Pass++
				}
			}
		}
	}

	// H3: across 1800 (L, T, R) groups over S=0..23
	h3Pass := 0
	for li := 0; li < 30; li++ {
		for ti := 0; ti < 12; ti++ {
			for ri := 0; ri < 5; ri++ {
				mono := true
				for si := 1; si < 24; si++ {
					if at(li, si, ti, ri).IterExact > at(li, si-1, ti, ri).IterExact {
						mono = false
						break
					}
				}
				if mono {
					h3Pass++
				}
			}
		}
	}

	// H4: across 3600 (L, S, R) groups over T=0..11
	h4Pass := 0
	for li := 0; li < 30; li++ {
		for si := 0; si < 24; si++ {
			for ri := 0; ri < 5; ri++ {
				mono := true
				for ti := 1; ti < 12; ti++ {
					if at(li, si, ti, ri).IterExact > at(li, si, ti-1, ri).IterExact {
						mono = false
						break
					}
				}
				if mono {
					h4Pass++
				}
			}
		}
	}

	// H9: Wilson upper bound <= 1e-4 at every nu
	h9MaxWilson := 0.0
	h9TotalFails := 0
	for ni := 0; ni < 5; ni++ {
		h9TotalFails += nuFailCounts[ni]
		wu := wilsonUpper(nuFailCounts[ni], nuSolveCounts[ni], zCrit)
		if wu > h9MaxWilson {
			h9MaxWilson = wu
		}
	}

	h2Prop := float64(h2Pass) / 1440.0
	h3Prop := float64(h3Pass) / 1800.0
	h4Prop := float64(h4Pass) / 3600.0
	h5Prop := float64(h5Pass) / 43200.0
	h6Prop := float64(h6Pass) / float64(h6Total)

	stProp := func(v, th float64) string {
		if v >= th {
			return "tercapai"
		}
		return "belum tercapai"
	}

	hypotheses := []HypothesisEntry{
		{ID: "H1", Claim: "All 43,200 noiseless solves converge <=1000 iters & |err|<=1e-8", StatType: "exact_count", Measured: h1Fail, Status: EvaluateCriterion(false, false, h1Fail == 0)},
		{ID: "H2", Claim: ">=99% of 1,440 (sigV,T,r) groups iter_exact nondecreasing in L", StatType: "proportion", Measured: h2Prop, Status: stProp(h2Prop, 0.99)},
		{ID: "H3", Claim: ">=99% of 1,800 (L,T,r) groups iter_exact nonincreasing in sigV", StatType: "proportion", Measured: h3Prop, Status: stProp(h3Prop, 0.99)},
		{ID: "H4", Claim: ">=99% of 3,600 (L,sigV,r) groups iter_exact nonincreasing in T", StatType: "proportion", Measured: h4Prop, Status: stProp(h4Prop, 0.99)},
		{ID: "H5", Claim: ">=90% sets log-log dd_err_sd vs nu slope in [0.85, 1.15]", StatType: "proportion", Measured: h5Prop, Status: stProp(h5Prop, 0.90)},
		{ID: "H6", Claim: ">=97% of 216,000 (set,nu) |dd_err_mean| <= z_crit*SE", StatType: "proportion", Measured: h6Prop, Status: stProp(h6Prop, 0.97)},
		{ID: "H7", Claim: "dd_true strictly decreasing in L across all 1,440 groups", StatType: "exact_count", Measured: h7Viol, Status: EvaluateCriterion(false, false, h7Viol == 0)},
		{ID: "H8", Claim: "sigV_hat <= sigE & sigE/sigV_hat increasing in L", StatType: "exact_count", Measured: h8Viol, Status: EvaluateCriterion(false, false, h8Viol == 0)},
		{ID: "H9", Claim: "Noisy failure rate Wilson upper <= 1e-4 at each nu", StatType: "proportion", Measured: map[string]any{"max_wilson_upper": h9MaxWilson, "total_noisy_fails": h9TotalFails}, Status: EvaluateCriterion(false, false, h9MaxWilson <= 1e-4)},
		{ID: "H10", Claim: "Scale invariance kappa in {7.3, 0.2} rel_err <= 1e-9", StatType: "exact_count", Measured: h10Viol, Status: EvaluateCriterion(false, false, h10Viol == 0)},
	}

	failRules := map[string]bool{
		"a_noiseless_or_newton2d_failed": h1Fail > 0 || aMap["A4"].Status != "tercapai",
		"b_merton_or_delta_failed":       aMap["A2"].Status != "tercapai" || aMap["A3"].Status != "tercapai",
		"c_contraction_rate_failed":      aMap["A5"].Status != "tercapai",
		"d_scale_invariance_violated":    h10Viol > 0,
	}
	mainFailed := failRules["a_noiseless_or_newton2d_failed"] || failRules["b_merton_or_delta_failed"] ||
		failRules["c_contraction_rate_failed"] || failRules["d_scale_invariance_violated"]

	// Real worker parity 1 vs 4 on mini grid (QNT-18)
	mini := grid.BuildMiniSpecs()
	m1 := grid.RunGrid(mini, 20, 1, grid.LockedSeed, false)
	m4 := grid.RunGrid(mini, 20, 4, grid.LockedSeed, false)
	parityMatch := grid.ComputeGridChecksum(m1) == grid.ComputeGridChecksum(m4)

	// Real 3-probe vacuous detector (QNT-14, QNT-18)
	v1, _ := CheckVacuous(1e-15, 2.0, 0.5)
	v2, _ := CheckVacuous(0.01, 1500.0, 0.5)
	v3, _ := CheckVacuous(0.01, 2.0, 60.0)
	vacDetectorOK := v1 && v2 && v3

	specSHA := ComputeSpecSHA256()
	locTot, locCat, locNonCat := CountLogicLines()

	mkAnchorCrit := func(id string, a AnchorEntry, extraPass bool, measured, thresh any) CriterionEntry {
		st := EvaluateCriterion(false, false, a.Status == "tercapai" && extraPass)
		av, est, ae, tol := a.AnchorValue, a.Estimate, a.AbsError, a.Tolerance
		return CriterionEntry{
			ID:          id,
			Status:      st,
			Measured:    measured,
			Threshold:   thresh,
			Kind:        "anchor",
			AnchorValue: &av,
			Estimate:    &est,
			AbsError:    &ae,
			Tolerance:   &tol,
			Method:      a.Method,
		}
	}

	pickFailAnchor := func(ids ...string) AnchorEntry {
		for _, id := range ids {
			if aMap[id].Status != "tercapai" {
				return aMap[id]
			}
		}
		return aMap[ids[len(ids)-1]]
	}

	k02A := pickFailAnchor("A1", "A2", "A3")
	k03A := pickFailAnchor("A4", "A5")
	k04A := pickFailAnchor("A6", "A7")
	k05A := pickFailAnchor("A8", "A9", "A10")

	criteria := []CriterionEntry{
		{ID: "K01", Status: EvaluateCriterion(false, false, len(results) == 43200 && totalSolves >= 26747280 && nanTotal == 0), Measured: map[string]any{"sets": len(results), "solves": totalSolves, "nan": nanTotal}, Threshold: "43200 sets, >=26747280 solves, 0 nan"},
		mkAnchorCrit("K02", k02A, aMap["A1"].Status == "tercapai" && aMap["A2"].Status == "tercapai" && aMap["A3"].Status == "tercapai", map[string]any{"A1": aMap["A1"].AbsError, "A2": aMap["A2"].AbsError, "A3": aMap["A3"].AbsError}, "A1<=1e-12, A2<=1e-9, A3<=1e-6"),
		mkAnchorCrit("K03", k03A, aMap["A4"].Status == "tercapai" && aMap["A5"].Status == "tercapai", map[string]any{"A4": aMap["A4"].AbsError, "A5": aMap["A5"].AbsError}, "A4<=1e-8, A5<=5e-3"),
		mkAnchorCrit("K04", k04A, aMap["A6"].Status == "tercapai" && aMap["A7"].Status == "tercapai", map[string]any{"A6": aMap["A6"].AbsError, "A7": aMap["A7"].AbsError}, "A6<=1e-6, A7<=1e-12"),
		mkAnchorCrit("K05", k05A, aMap["A8"].Status == "tercapai" && aMap["A9"].Status == "tercapai" && aMap["A10"].Status == "tercapai", map[string]any{"A8_max_z": aMap["A8"].AbsError, "A9": aMap["A9"].AbsError, "A10": aMap["A10"].AbsError}, "A8<=z_crit_A, A9==0, A10==0"),
		{ID: "K06", Status: EvaluateCriterion(false, false, h1Fail == 0), Measured: h1Fail, Threshold: "0 fails"},
		{ID: "K07", Status: EvaluateCriterion(false, false, h2Prop >= 0.99 && h3Prop >= 0.99 && h4Prop >= 0.99), Measured: map[string]any{"H2": h2Prop, "H3": h3Prop, "H4": h4Prop}, Threshold: "all >= 0.99"},
		{ID: "K08", Status: EvaluateCriterion(false, false, h5Prop >= 0.90), Measured: h5Prop, Threshold: ">= 0.90"},
		{ID: "K09", Status: EvaluateCriterion(false, false, h6Prop >= 0.97), Measured: h6Prop, Threshold: ">= 0.97"},
		{ID: "K10", Status: EvaluateCriterion(false, false, h7Viol == 0 && h8Viol == 0), Measured: map[string]any{"H7_viol": h7Viol, "H8_viol": h8Viol}, Threshold: "0 violations"},
		{ID: "K11", Status: EvaluateCriterion(false, false, h9MaxWilson <= 1e-4 && h10Viol == 0 && aMap["A10"].Status == "tercapai"), Measured: map[string]any{"H9_wilson": h9MaxWilson, "H10_viol": h10Viol}, Threshold: "H9<=1e-4 & H10==0"},
		{ID: "K12", Status: EvaluateCriterion(false, false, !mainFailed && len(results) == 43200), Measured: map[string]any{"main_claim_failed": mainFailed, "sets": len(results)}, Threshold: "43200 sets & 0 failure conditions"},
		{ID: "K13", Status: EvaluateCriterion(false, false, vacDetectorOK), Measured: map[string]any{"detector_3_probes": vacDetectorOK, "vacuous_count": len(vacFlags)}, Threshold: "3-probe detector true"},
		{ID: "K14", Status: EvaluateCriterion(false, false, parityMatch && specSHA == LockedSpecSHA256 && totalSolves == 26827200), Measured: map[string]any{"worker_1_vs_4_parity": parityMatch, "spec_sha_match": specSHA == LockedSpecSHA256}, Threshold: "parity & spec_sha256 match"},
	}

	summary := map[string]int{
		"total":           len(criteria),
		"tercapai":        0,
		"sebagian":        0,
		"belum_tercapai":  0,
		"hampa":           0,
		"belum_diketahui": 0,
	}
	for _, c := range criteria {
		summary[strings.ReplaceAll(c.Status, " ", "_")]++
	}

	return ResultsReport{
		Project:              "Hyangyak (day022i, Q35)",
		Seed:                 grid.LockedSeed,
		Workers:              workers,
		TestsCount:           1,
		RunCompletedNoErrors: nanTotal == 0,
		SpecSHA256:           specSHA,
		GridChecksumFNV1a:    checksum,
		Anchors:              anchors,
		Hypotheses:           hypotheses,
		CriteriaSummary:      summary,
		Criteria:             criteria,
		Runtime: RuntimeInfo{
			ElapsedSec: elapsedSec,
			PeakRSSMB:  peakRSSMB,
			GoVersion:  goVer,
			Arch:       arch,
			Workers:    workers,
		},
		VacuousFlags:         vacFlags,
		LogicLinesTotal:      locTot,
		LogicLinesCatalog:    locCat,
		LogicLinesNonCatalog: locNonCat,
		TheoryItemsTotal:     20,
		TheoryItemsUnique:    20,
		DataSource:           "synthetic",
		UniqueAnalysis: map[string]any{
			"sets_total":           len(results),
			"total_solves":         totalSolves,
			"mean_dd_slope":        sumSlope / float64(slopeValid),
			"total_noisy_fails":    h9TotalFails,
			"max_wilson_fail_frac": h9MaxWilson,
			"grid_csv_gz_bytes":    gzBytes,
			"grid_csv_gz_tracked":  gzTracked,
			"failure_conditions":   failRules,
			"main_claim_failed":    mainFailed,
		},
	}
}
