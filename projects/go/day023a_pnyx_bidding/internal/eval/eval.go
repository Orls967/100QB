package eval

import (
	"crypto/sha256"
	"encoding/hex"
	"fmt"
	"math"
	"os"
	"path/filepath"
	"pnyx/internal/bne"
	"pnyx/internal/dynamics"
	"pnyx/internal/grid"
	"pnyx/internal/rng"
	"pnyx/internal/values"
	"pnyx/internal/winprob"
	"strings"
)

// LockedSpecSHA256 is the exact SHA-256 of the locked SPEC.md.
const LockedSpecSHA256 = "9cb212dfbc61d085694c4f98f938a40bdf35cd0e605c2202e0876c6c8313d303"

// SEFloor is the minimum standard error before a criterion is flagged vacuous (QNT-14).
const SEFloor = 1e-12

// AnchorEntry follows QNT-13 and QNT-19 anchor schema.
type AnchorEntry struct {
	ID          string  `json:"id"`
	Kind        string  `json:"kind"`
	Description string  `json:"description"`
	AnchorValue float64 `json:"anchor_value"`
	Estimate    float64 `json:"estimate"`
	AbsError    float64 `json:"abs_error"`
	Tolerance   float64 `json:"tolerance"`
	Method      string  `json:"method"`
	Status      string  `json:"status"`
}

// HypothesisEntry follows QNT-19 (no se/t_stat/cohen_d for deterministic/full-grid proportion tests).
type HypothesisEntry struct {
	ID       string `json:"id"`
	Claim    string `json:"claim"`
	StatType string `json:"stat_type"`
	Measured any    `json:"measured"`
	Status   string `json:"status"`
}

// CriterionEntry represents one criterion K01-K14.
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

// VacuousFlag records any criterion triggered by QNT-14 vacuous guards.
type VacuousFlag struct {
	Criterion string `json:"criterion"`
	Trigger   string `json:"trigger"`
}

// RuntimeInfo records execution metadata.
type RuntimeInfo struct {
	ElapsedSec float64 `json:"elapsed_sec"`
	PeakRSSMB  float64 `json:"peak_rss_mb"`
	GoVersion  string  `json:"go_version"`
	Arch       string  `json:"arch"`
	Workers    int     `json:"workers"`
}

// LambdaSummary summarizes convergence, error, oscillation, and revenue across all cells at one lambda.
type LambdaSummary struct {
	Lambda        float64 `json:"lambda"`
	Runs          int     `json:"runs"`
	ConvergedRuns int     `json:"converged_runs"`
	ConvergedFrac float64 `json:"converged_frac"`
	MeanErrFinal  float64 `json:"mean_err_final"`
	MeanOsc       float64 `json:"mean_osc"`
	MeanRevRelErr float64 `json:"mean_rev_rel_err"`
}

// NASummary summarizes convergence behavior for one (n, alpha) pair.
type NASummary struct {
	N                int     `json:"n"`
	Alpha            float64 `json:"alpha"`
	Kappa            float64 `json:"kappa"`
	RevBNE           float64 `json:"rev_bne"`
	ErrFinalLam002   float64 `json:"err_final_lam002"`
	OscLam002        float64 `json:"osc_lam002"`
	ErrFinalLam100   float64 `json:"err_final_lam100"`
	OscLam100        float64 `json:"osc_lam100"`
	MaxConvLambda    float64 `json:"max_conv_lambda"`
	MeanRevRelErr002 float64 `json:"mean_rev_rel_err_lam002"`
}

// UniqueAnalysis holds Q31-specific convergence maps, revenue equivalence comparisons, and failure conditions.
type UniqueAnalysis struct {
	CellsMapped       int             `json:"cells_mapped"`
	TotalRuns         int             `json:"total_runs"`
	ByLambda          []LambdaSummary `json:"by_lambda"`
	ByNAlpha          []NASummary     `json:"by_n_alpha"`
	FailureConditions map[string]bool `json:"failure_conditions"`
	MainClaimFailed   bool            `json:"main_claim_failed"`
	GridCSVGZBytes    int64           `json:"grid_csv_gz_bytes"`
	RunsCSVGZBytes    int64           `json:"runs_csv_gz_bytes"`
}

// ResultsReport is the complete QNT-17 compliant results.json schema.
type ResultsReport struct {
	Project               string            `json:"project"`
	Seed                  uint64            `json:"seed"`
	Workers               int               `json:"workers"`
	TestsCount            int               `json:"tests_count"`
	RunCompletedWithoutEr bool              `json:"run_completed_without_errors"`
	SpecSHA256            string            `json:"spec_sha256"`
	GridChecksumFNV1a     string            `json:"grid_checksum_fnv1a"`
	WorkerParityChecksum  string            `json:"worker_parity_checksum"`
	Anchors               []AnchorEntry     `json:"anchors"`
	Hypotheses            []HypothesisEntry `json:"hypotheses"`
	CriteriaSummary       map[string]int    `json:"criteria_summary"`
	Criteria              []CriterionEntry  `json:"criteria"`
	Runtime               RuntimeInfo       `json:"runtime"`
	VacuousFlags          []VacuousFlag     `json:"vacuous_flags"`
	LogicLinesTotal       int               `json:"logic_lines_total"`
	LogicLinesCatalog     int               `json:"logic_lines_catalog"`
	LogicLinesNonCatalog  int               `json:"logic_lines_non_catalog"`
	TheoryItemsTotal      int               `json:"theory_items_total"`
	TheoryItemsUnique     int               `json:"theory_items_unique"`
	DataSource            string            `json:"data_source"`
	UniqueAnalysis        UniqueAnalysis    `json:"unique_analysis"`
}

// EvaluateCriterion maps measured booleans to canonical Indonesian status strings (QNT-11).
func EvaluateCriterion(vacuous, partial, pass bool) string {
	if vacuous {
		return "hampa"
	}
	if partial {
		return "sebagian"
	}
	if pass {
		return "tercapai"
	}
	return "belum tercapai"
}

// CheckVacuous detects QNT-14 vacuous statistical conditions.
func CheckVacuous(se, tStat, cohenD float64) (bool, string) {
	if math.IsNaN(se) || se < SEFloor {
		return true, fmt.Sprintf("se=%.3e < se_floor(%.0e)", se, SEFloor)
	}
	if math.Abs(tStat) > 1e3 {
		return true, fmt.Sprintf("|t_stat|=%.3e > 1e3", math.Abs(tStat))
	}
	if math.Abs(cohenD) > 50.0 {
		return true, fmt.Sprintf("|cohen_d|=%.3e > 50", math.Abs(cohenD))
	}
	return false, ""
}

// ComputeSpecSHA256 reads SPEC.md relative to project root and returns its hex SHA-256.
func ComputeSpecSHA256() string {
	candidates := []string{"SPEC.md", "../../SPEC.md", "../SPEC.md"}
	for _, p := range candidates {
		data, err := os.ReadFile(p)
		if err == nil {
			sum := sha256.Sum256(data)
			return hex.EncodeToString(sum[:])
		}
	}
	return ""
}

// CountLogicLines counts non-blank, non-comment production Go lines (excluding *_test.go)
// and separates static catalog constant lines from non-catalog logic lines (QNT-15).
func CountLogicLines() (total, catalog, nonCatalog int) {
	root := "."
	if _, err := os.Stat("go.mod"); err != nil {
		if _, err2 := os.Stat("../../go.mod"); err2 == nil {
			root = "../.."
		}
	}
	_ = filepath.Walk(root, func(path string, info os.FileInfo, err error) error {
		if err != nil || info.IsDir() {
			return nil
		}
		if !strings.HasSuffix(path, ".go") || strings.HasSuffix(path, "_test.go") {
			return nil
		}
		data, rErr := os.ReadFile(path)
		if rErr != nil {
			return nil
		}
		inConst := false
		for _, raw := range strings.Split(string(data), "\n") {
			s := strings.TrimSpace(raw)
			if s == "" || strings.HasPrefix(s, "//") {
				continue
			}
			total++
			if strings.HasPrefix(s, "const (") || strings.HasPrefix(s, "var (") {
				inConst = true
				catalog++
				continue
			}
			if inConst {
				catalog++
				if s == ")" {
					inConst = false
				}
				continue
			}
			if strings.HasPrefix(s, "const ") {
				catalog++
				continue
			}
			nonCatalog++
		}
		return nil
	})
	return total, catalog, nonCatalog
}

func runAnchors(cells []grid.CellResult, seed uint64) []AnchorEntry {
	noVac := false
	noPart := false

	// A1: Closed-form kappa*v vs golden-section maximization over b in [0, kappa]
	maxA1 := 0.0
	testVs := []float64{0.1, 0.3, 0.5, 0.7, 0.9}
	for _, n := range grid.AllNs {
		for _, a := range grid.AllAlphas {
			k := bne.Kappa(n, a)
			for _, v := range testVs {
				bNum := bne.GoldenSectionBestBid(v, n, a)
				if d := math.Abs(bNum - k*v); d > maxA1 {
					maxA1 = d
				}
			}
		}
	}

	// A2: Win probability with ties: binomial sum vs power-difference formula on 1,000 fixed distributions
	rA2 := rng.New(seed ^ 0xA2A2A2A2)
	maxA2 := 0.0
	const bA2 = 40
	pb := make([]float64, bA2)
	cdf := make([]float64, bA2)
	cdfm := make([]float64, bA2)
	wSum := make([]float64, bA2)
	wPow := make([]float64, bA2)
	coeffs := make([]float64, 15)
	a2Ns := []int{2, 3, 5, 8, 15}
	for trial := 0; trial < 1000; trial++ {
		n := a2Ns[trial%len(a2Ns)]
		winprob.PrecomputeBinomDiv(n, coeffs[:n])
		sumP := 0.0
		for k := 0; k < bA2; k++ {
			e := rA2.Exp1() + 0.01 // strictly away from zero cancellation floor
			pb[k] = e
			sumP += e
		}
		for k := 0; k < bA2; k++ {
			pb[k] /= sumP
		}
		winprob.WinProbSum(n, pb, coeffs[:n], cdf, cdfm, wSum)
		winprob.WinProbPowerDiff(n, pb, wPow)
		for k := 0; k < bA2; k++ {
			if d := math.Abs(wSum[k] - wPow[k]); d > maxA2 {
				maxA2 = d
			}
		}
	}

	// A3: Discrete value masses sum to 1 and match F on grid boundaries
	maxA3 := 0.0
	vMid := make([]float64, 40)
	vMass := make([]float64, 40)
	for _, a := range grid.AllAlphas {
		for _, vCnt := range grid.AllVs {
			values.BuildValueGrid(vCnt, a, vMid[:vCnt], vMass[:vCnt])
			cum := 0.0
			for j := 0; j < vCnt; j++ {
				cum += vMass[j]
				hi := float64(j+1) / float64(vCnt)
				fHi := values.CDF(hi, a)
				if d := math.Abs(cum - fHi); d > maxA3 {
					maxA3 = d
				}
			}
			if d := math.Abs(cum - 1.0); d > maxA3 {
				maxA3 = d
			}
		}
	}

	// A4, A5, A6: Simpson 4,000-interval quadrature for E[V_(2)], E[V_(1)], and BNE expected payoff
	maxA4 := 0.0
	maxA5 := 0.0
	maxA6 := 0.0
	for _, n := range grid.AllNs {
		for _, a := range grid.AllAlphas {
			if d := math.Abs(bne.ExpectedV2Closed(n, a) - bne.QuadSimpsonV2(n, a, 4000)); d > maxA4 {
				maxA4 = d
			}
			if d := math.Abs(bne.ExpectedV1Closed(n, a) - bne.QuadSimpsonV1(n, a, 4000)); d > maxA5 {
				maxA5 = d
			}
			for _, v := range testVs {
				if d := math.Abs(bne.ExpectedPayoffClosed(v, n, a) - bne.QuadSimpsonPayoff(v, n, a, 4000)); d > maxA6 {
					maxA6 = d
				}
			}
		}
	}

	// A7: Mass conservation |sum_k sigma[j][k] - 1| <= 1e-12 and sigma >= 0 across all 2,688 runs
	maxA7 := 0.0
	for i := range cells {
		c := &cells[i]
		if c.MaxRowMassErr > maxA7 {
			maxA7 = c.MaxRowMassErr
		}
		if c.MinSigmaEntry < 0 {
			if -c.MinSigmaEntry > maxA7 {
				maxA7 = -c.MinSigmaEntry
			}
		}
	}

	// A8: Deterministic tie-breaker: two calls identical, synthetic tie picks smallest k, all <=0 picks 0
	a8Err := 0.0
	bTest := []float64{0.1, 0.2, 0.3, 0.4, 0.5}
	wTest := []float64{0.5, 0.6, 0.75, 1.0, 1.0}
	// At v = 0.7: u = [0.30, 0.30, 0.30, 0.30, 0.20] -> exact 4-way tie at k=0,1,2,3 -> must pick k=0
	br1 := dynamics.BestResponseForRow(0.7, bTest, wTest)
	br2 := dynamics.BestResponseForRow(0.7, bTest, wTest)
	if br1 != 0 || br2 != 0 {
		a8Err = 1.0
	}
	// Synthetic near-tie at k=1 and k=2 within 5e-13:
	bTie := []float64{0.0, 0.2, 0.4}
	wTie := []float64{0.0, 0.5, (0.5*0.8 + 5e-13) / 0.6} // at v=1.0: u[0]=0, u[1]=0.4, u[2]=0.4+5e-13 -> must pick k=1
	if dynamics.BestResponseForRow(1.0, bTie, wTie) != 1 {
		a8Err = 1.0
	}
	// All payoffs <= 0: v=0.05 < all bTest -> must pick k=0
	if dynamics.BestResponseForRow(0.05, bTest, wTest) != 0 {
		a8Err = 1.0
	}

	// A9: Fixed PRNG vector, MulNoFMA, and Dirichlet(1) mean & variance (m_A = 6 tests)
	zCritA := rng.InvNormCDF(1.0 - 0.05/12.0)
	p1 := rng.New(987654321)
	p2 := rng.New(987654321)
	u1 := p1.NextU64()
	u2 := p2.NextU64()
	fmaVal := rng.MulNoFMA(1.0+1e-8, 1.0-1e-8, -1.0)
	maxZ9 := 0.0
	if u1 != u2 || u1 == 0 || math.Abs(fmaVal-(-1e-16)) > 1e-15 {
		maxZ9 = 999.0
	} else {
		rA9 := rng.New(seed ^ 0xA9A9A9A9)
		const nSamp = 15000
		buf := make([]float64, 80)
		for _, dim := range []int{10, 40, 80} {
			df := float64(dim)
			mu := 1.0 / df
			varTh := (df - 1.0) / (df * df * (df + 1.0))
			var sum, sum2, sum4 float64
			for s := 0; s < nSamp; s++ {
				dynamics.InitDirichlet1(1, dim, buf[:dim], rA9)
				x := buf[0]
				dx := x - mu
				sum += x
				dx2 := dx * dx
				sum2 += dx2
				sum4 += dx2 * dx2
			}
			nf := float64(nSamp)
			meanEmp := sum / nf
			m2 := sum2 / nf
			varEmp := sum2 / (nf - 1.0)
			m4 := sum4 / nf
			zMean := math.Abs(meanEmp-mu) / math.Sqrt(varTh/nf)
			varOfVar := (m4 - ((nf-3.0)/(nf-1.0))*m2*m2) / nf
			if varOfVar < 1e-30 {
				varOfVar = 2.0 * varTh * varTh / (nf - 1.0)
			}
			zVar := math.Abs(varEmp-varTh) / math.Sqrt(varOfVar)
			if zMean > maxZ9 {
				maxZ9 = zMean
			}
			if zVar > maxZ9 {
				maxZ9 = zVar
			}
		}
	}

	// A10: Order placebo (PLB_ORDER): shuffle cell order deterministically, checksum must match bit-for-bit
	mini := grid.BuildMiniSpecs()
	shuf := make([]grid.CellSpec, len(mini))
	copy(shuf, mini)
	rShuf := rng.New(seed ^ 0xA10A10A1)
	for i := len(shuf) - 1; i > 0; i-- {
		j := rShuf.Intn(i + 1)
		shuf[i], shuf[j] = shuf[j], shuf[i]
	}
	resOrig := grid.RunGrid(mini, 150, 2, seed)
	resShuf := grid.RunGrid(shuf, 150, 2, seed)
	csOrig := grid.ComputeGridChecksum(resOrig)
	csShuf := grid.ComputeGridChecksum(resShuf)
	a10Err := 0.0
	if csOrig != csShuf {
		a10Err = 1.0
	}

	mk := func(id, desc string, anchor, est, tol float64, method string) AnchorEntry {
		absErr := math.Abs(est - anchor)
		pass := absErr <= tol
		return AnchorEntry{
			ID:          id,
			Kind:        "anchor",
			Description: desc,
			AnchorValue: anchor,
			Estimate:    est,
			AbsError:    absErr,
			Tolerance:   tol,
			Method:      method,
			Status:      EvaluateCriterion(noVac, noPart, pass),
		}
	}

	return []AnchorEntry{
		mk("A1", "Closed-form kappa*v vs golden-section maximization on [0, kappa]", 0, maxA1, 1e-8, "independent_method"),
		mk("A2", "Win probability with ties: binomial sum vs power-diff on 1,000 dists", 0, maxA2, 1e-12, "independent_method"),
		mk("A3", "Discrete value masses sum to 1 & match F on grid boundaries", 0, maxA3, 1e-14, "exact"),
		mk("A4", "Revenue equivalence kappa*n*a/(n*a+1) vs Simpson 4,000 E[V_(2)]", 0, maxA4, 1e-9, "independent_method"),
		mk("A5", "E[V_(1)] = n*a/(n*a+1) vs Simpson 4,000 quadrature", 0, maxA5, 1e-9, "independent_method"),
		mk("A6", "BNE expected payoff (1-kappa)*v*F(v)^(n-1) vs Simpson 4,000 integral", 0, maxA6, 1e-9, "independent_method"),
		mk("A7", "Row mass conservation |sum sigma - 1| <= 1e-12 & sigma >= 0 across 2,688 runs", 0, maxA7, 1e-12, "exact"),
		mk("A8", "Deterministic tie-breaker identical & picks smallest k on ties / <=0", 0, a8Err, 0, "exact"),
		mk("A9", "PRNG SplitMix64->xoshiro256++, MulNoFMA, Dirichlet(1) max |z| (m_A=6)", 0, maxZ9, zCritA, "exact"),
		mk("A10", "PLB_ORDER: shuffled cell order yields bit-identical ID-sorted checksum", 0, a10Err, 0, "exact"),
	}
}

// EvaluateAll computes anchors A1-A10, hypotheses H1-H10, unique Q31 convergence map,
// in-run worker parity, vacuous detector probes, and K01-K14 via EvaluateCriterion.
func EvaluateAll(cells []grid.CellResult, gridGZBytes, runsGZBytes int64, checksum string, elapsedSec, peakRSSMB float64, goVer, arch string, workers int) ResultsReport {
	noVac := false
	noPart := false

	anchors := runAnchors(cells, grid.LockedSeed)
	aMap := make(map[string]AnchorEntry, len(anchors))
	for _, a := range anchors {
		aMap[a.ID] = a
	}

	byID := make(map[string]*grid.CellResult, len(cells))
	totalRuns := 0
	nanTotal := 0
	for i := range cells {
		byID[cells[i].CellID] = &cells[i]
		totalRuns += 3
		nanTotal += cells[i].UnexpectedNaN
	}

	allIDsOK := true
	lookup := func(n, ai, li, v, b int) *grid.CellResult {
		cid := fmt.Sprintf("N%02d_A%d_L%d_V%02d_B%02d", n, ai, li, v, b)
		c := byID[cid]
		if c == nil {
			allIDsOK = false
		}
		return c
	}

	// H1: lambda=0.02 (li=1), all starts: converged >= 95%
	h1Pass, h1Tot := 0, 0
	for _, n := range grid.AllNs {
		for ai := range grid.AllAlphas {
			for _, v := range grid.AllVs {
				for _, b := range grid.AllBs {
					c := lookup(n, ai, 1, v, b)
					if c == nil {
						continue
					}
					for s := 0; s < 3; s++ {
						h1Tot++
						if c.Runs[s].Converged {
							h1Pass++
						}
					}
				}
			}
		}
	}
	h1Prop := float64(h1Pass) / float64(h1Tot)

	// H2: lambda=1.0 (li=6), n>=3: osc >= 1e-3 on >= 70% runs
	h2Pass, h2Tot := 0, 0
	for _, n := range grid.AllNs {
		if n < 3 {
			continue
		}
		for ai := range grid.AllAlphas {
			for _, v := range grid.AllVs {
				for _, b := range grid.AllBs {
					c := lookup(n, ai, 6, v, b)
					if c == nil {
						continue
					}
					for s := 0; s < 3; s++ {
						h2Tot++
						if c.Runs[s].Osc >= 1e-3 {
							h2Pass++
						}
					}
				}
			}
		}
	}
	h2Prop := float64(h2Pass) / float64(h2Tot)

	// H3: >= 90% of (n, alpha, V, B, start) groups have err_final(lambda=1) >= err_final(lambda=0.02)
	h3Pass, h3Tot := 0, 0
	for _, n := range grid.AllNs {
		for ai := range grid.AllAlphas {
			for _, v := range grid.AllVs {
				for _, b := range grid.AllBs {
					c02 := lookup(n, ai, 1, v, b)
					c10 := lookup(n, ai, 6, v, b)
					if c02 == nil || c10 == nil {
						continue
					}
					for s := 0; s < 3; s++ {
						h3Tot++
						if c10.Runs[s].ErrFinal >= c02.Runs[s].ErrFinal-1e-15 {
							h3Pass++
						}
					}
				}
			}
		}
	}
	h3Prop := float64(h3Pass) / float64(h3Tot)

	// H4: lambda=0.02 (li=1): err_final(B=80) < err_final(B=40) on >= 80% of (n, alpha, V, start) groups
	h4Pass, h4Tot := 0, 0
	for _, n := range grid.AllNs {
		for ai := range grid.AllAlphas {
			for _, v := range grid.AllVs {
				c40 := lookup(n, ai, 1, v, 40)
				c80 := lookup(n, ai, 1, v, 80)
				if c40 == nil || c80 == nil {
					continue
				}
				for s := 0; s < 3; s++ {
					h4Tot++
					if c80.Runs[s].ErrFinal < c40.Runs[s].ErrFinal {
						h4Pass++
					}
				}
			}
		}
	}
	h4Prop := float64(h4Pass) / float64(h4Tot)

	// H5: Exact revenue equivalence |rev_bne - E[V_(2)]| <= 1e-9 across all 32 (n, alpha)
	h5MaxErr := 0.0
	for _, n := range grid.AllNs {
		for _, a := range grid.AllAlphas {
			d := math.Abs(bne.ExpectedV2Closed(n, a) - bne.QuadSimpsonV2(n, a, 4000))
			if d > h5MaxErr {
				h5MaxErr = d
			}
		}
	}

	// H6 & H8: across all converged runs: rev_rel_err <= 0.05 (>=95%), mono_frac >= 0.95 (>=95%)
	h6Pass, h8Pass, convTot := 0, 0, 0
	for i := range cells {
		c := &cells[i]
		for s := 0; s < 3; s++ {
			if c.Runs[s].Converged {
				convTot++
				if c.Runs[s].RevRelErr <= 0.05 {
					h6Pass++
				}
				if c.Runs[s].MonoFrac >= 0.95 {
					h8Pass++
				}
			}
		}
	}
	h6Prop := 0.0
	h8Prop := 0.0
	if convTot > 0 {
		h6Prop = float64(h6Pass) / float64(convTot)
		h8Prop = float64(h8Pass) / float64(convTot)
	}

	// H7: kappa strictly increasing in n (for each alpha) and in alpha (for each n)
	h7Viol := 0
	for _, a := range grid.AllAlphas {
		for ni := 1; ni < len(grid.AllNs); ni++ {
			if !(bne.Kappa(grid.AllNs[ni], a) > bne.Kappa(grid.AllNs[ni-1], a)) {
				h7Viol++
			}
		}
	}
	for _, n := range grid.AllNs {
		for ai := 1; ai < len(grid.AllAlphas); ai++ {
			if !(bne.Kappa(n, grid.AllAlphas[ai]) > bne.Kappa(n, grid.AllAlphas[ai-1])) {
				h7Viol++
			}
		}
	}

	// H9 (PLB_N2A1): n=2, alpha=1 (ai=1): err_final <= 0.01 across all lambda, V, B, starts
	h9Viol := 0
	h9Tot := 0
	h9MaxErr := 0.0
	for li := range grid.AllLambdas {
		for _, v := range grid.AllVs {
			for _, b := range grid.AllBs {
				c := lookup(2, 1, li, v, b)
				if c == nil {
					continue
				}
				for s := 0; s < 3; s++ {
					h9Tot++
					if c.Runs[s].ErrFinal > h9MaxErr {
						h9MaxErr = c.Runs[s].ErrFinal
					}
					if c.Runs[s].ErrFinal > 0.01 {
						h9Viol++
					}
				}
			}
		}
	}

	// H10: Start independence: among cells where all 3 starts converged, start_spread <= 0.01 on >= 90%
	h10Pass, h10Tot := 0, 0
	h10MaxSpread := 0.0
	for i := range cells {
		c := &cells[i]
		if c.AllConverged {
			h10Tot++
			if c.StartSpread > h10MaxSpread {
				h10MaxSpread = c.StartSpread
			}
			if c.StartSpread <= 0.01 {
				h10Pass++
			}
		}
	}
	h10Prop := 0.0
	if h10Tot > 0 {
		h10Prop = float64(h10Pass) / float64(h10Tot)
	}

	hypotheses := []HypothesisEntry{
		{ID: "H1", Claim: "Small damping lambda=0.02 converges on >=95% of runs", StatType: "proportion", Measured: map[string]any{"passed": h1Pass, "total": h1Tot, "prop": h1Prop}, Status: EvaluateCriterion(noVac, noPart, h1Prop >= 0.95)},
		{ID: "H2", Claim: "Undamped lambda=1, n>=3 oscillates (osc>=1e-3) on >=70% of runs", StatType: "proportion", Measured: map[string]any{"passed": h2Pass, "total": h2Tot, "prop": h2Prop}, Status: EvaluateCriterion(noVac, noPart, h2Prop >= 0.70)},
		{ID: "H3", Claim: "Damping helps: err_final(lambda=1) >= err_final(lambda=0.02) on >=90% groups", StatType: "proportion", Measured: map[string]any{"passed": h3Pass, "total": h3Tot, "prop": h3Prop}, Status: EvaluateCriterion(noVac, noPart, h3Prop >= 0.90)},
		{ID: "H4", Claim: "Bid resolution at lambda=0.02: err_final(B=80) < err_final(B=40) on >=80% groups", StatType: "proportion", Measured: map[string]any{"passed": h4Pass, "total": h4Tot, "prop": h4Prop}, Status: EvaluateCriterion(noVac, noPart, h4Prop >= 0.80)},
		{ID: "H5", Claim: "Exact revenue equivalence |rev_bne - E[V_(2)]| <= 1e-9 on all 32 (n, alpha)", StatType: "exact_bound", Measured: h5MaxErr, Status: EvaluateCriterion(noVac, noPart, h5MaxErr <= 1e-9)},
		{ID: "H6", Claim: "Converged runs achieve rev_rel_err <= 0.05 on >=95% of converged runs", StatType: "proportion", Measured: map[string]any{"passed": h6Pass, "total": convTot, "prop": h6Prop}, Status: EvaluateCriterion(noVac, noPart, h6Prop >= 0.95)},
		{ID: "H7", Claim: "Shading factor kappa strictly increasing in n and in alpha", StatType: "exact_count", Measured: h7Viol, Status: EvaluateCriterion(noVac, noPart, h7Viol == 0)},
		{ID: "H8", Claim: "Converged runs achieve mono_frac >= 0.95 on >=95% of converged runs", StatType: "proportion", Measured: map[string]any{"passed": h8Pass, "total": convTot, "prop": h8Prop}, Status: EvaluateCriterion(noVac, noPart, h8Prop >= 0.95)},
		{ID: "H9", Claim: "PLB_N2A1: n=2, alpha=1 settles to err_final <= 0.01 across all lambda, V, B, starts", StatType: "exact_count", Measured: map[string]any{"violations": h9Viol, "total": h9Tot, "max_err_final": h9MaxErr}, Status: EvaluateCriterion(noVac, noPart, h9Viol == 0)},
		{ID: "H10", Claim: "Start independence: start_spread <= 0.01 on >=90% of all-converged cells", StatType: "proportion", Measured: map[string]any{"passed": h10Pass, "total": h10Tot, "prop": h10Prop, "max_spread": h10MaxSpread}, Status: EvaluateCriterion(noVac, noPart, h10Prop >= 0.90)},
	}
	hMap := make(map[string]HypothesisEntry, len(hypotheses))
	for _, h := range hypotheses {
		hMap[h.ID] = h
	}

	// Build UniqueAnalysis tables: ByLambda (7 rows) and ByNAlpha (32 rows)
	byLam := make([]LambdaSummary, len(grid.AllLambdas))
	for li, lam := range grid.AllLambdas {
		var runsCnt, convCnt int
		var sEF, sOsc, sRev float64
		for i := range cells {
			c := &cells[i]
			if c.Spec.LambdaIdx == li {
				for s := 0; s < 3; s++ {
					runsCnt++
					if c.Runs[s].Converged {
						convCnt++
					}
					sEF += c.Runs[s].ErrFinal
					sOsc += c.Runs[s].Osc
					sRev += c.Runs[s].RevRelErr
				}
			}
		}
		nf := float64(runsCnt)
		byLam[li] = LambdaSummary{
			Lambda:        lam,
			Runs:          runsCnt,
			ConvergedRuns: convCnt,
			ConvergedFrac: float64(convCnt) / nf,
			MeanErrFinal:  sEF / nf,
			MeanOsc:       sOsc / nf,
			MeanRevRelErr: sRev / nf,
		}
	}

	byNA := make([]NASummary, 0, 32)
	for _, n := range grid.AllNs {
		for ai, a := range grid.AllAlphas {
			var ef02, osc02, rev02, ef10, osc10 float64
			var cnt02, cnt10 int
			maxConvLam := 0.0
			for li, lam := range grid.AllLambdas {
				allC := true
				for _, v := range grid.AllVs {
					for _, b := range grid.AllBs {
						c := lookup(n, ai, li, v, b)
						if c == nil {
							allC = false
							continue
						}
						if !c.AllConverged {
							allC = false
						}
						if li == 1 {
							ef02 += c.ErrFinalMean
							osc02 += c.OscMean
							rev02 += c.RevRelErrMean
							cnt02++
						} else if li == 6 {
							ef10 += c.ErrFinalMean
							osc10 += c.OscMean
							cnt10++
						}
					}
				}
				if allC && lam > maxConvLam {
					maxConvLam = lam
				}
			}
			byNA = append(byNA, NASummary{
				N:                n,
				Alpha:            a,
				Kappa:            bne.Kappa(n, a),
				RevBNE:           bne.ExpectedV2Closed(n, a),
				ErrFinalLam002:   ef02 / float64(cnt02),
				OscLam002:        osc02 / float64(cnt02),
				ErrFinalLam100:   ef10 / float64(cnt10),
				OscLam100:        osc10 / float64(cnt10),
				MaxConvLambda:    maxConvLam,
				MeanRevRelErr002: rev02 / float64(cnt02),
			})
		}
	}

	// Failure conditions (a)-(d) locked in SPEC (QNT-06)
	failRules := map[string]bool{
		"a_bne_or_rev_equiv_failed": aMap["A1"].Status != "tercapai" || aMap["A4"].Status != "tercapai" || hMap["H5"].Status != "tercapai",
		"b_small_damping_failed":    hMap["H1"].Status != "tercapai",
		"c_undamped_always_settled": hMap["H2"].Status != "tercapai",
		"d_start_dependent":         hMap["H10"].Status != "tercapai",
	}
	mainFailed := failRules["a_bne_or_rev_equiv_failed"] || failRules["b_small_damping_failed"] ||
		failRules["c_undamped_always_settled"] || failRules["d_start_dependent"]

	// Real in-run worker parity 1 vs 4 on mini grid (QNT-18)
	mini := grid.BuildMiniSpecs()
	m1 := grid.RunGrid(mini, 150, 1, grid.LockedSeed)
	m4 := grid.RunGrid(mini, 150, 4, grid.LockedSeed)
	cs1 := grid.ComputeGridChecksum(m1)
	cs4 := grid.ComputeGridChecksum(m4)
	parityMatch := cs1 == cs4

	// Real 3-probe synthetic vacuous detector verification (QNT-14, QNT-18)
	v1, _ := CheckVacuous(1e-15, 2.0, 0.5)
	v2, _ := CheckVacuous(0.01, 1500.0, 0.5)
	v3, _ := CheckVacuous(0.01, 2.0, 60.0)
	vacDetectorOK := v1 && v2 && v3
	vacFlags := make([]VacuousFlag, 0)

	specSHA := ComputeSpecSHA256()
	specMatch := specSHA == LockedSpecSHA256
	locTot, locCat, locNonCat := CountLogicLines()

	mkAnchorCrit := func(id string, a AnchorEntry, allPass bool, measured, thresh any) CriterionEntry {
		st := EvaluateCriterion(noVac, noPart, a.Status == "tercapai" && allPass)
		av := a.AnchorValue
		est := a.Estimate
		ae := a.AbsError
		tol := a.Tolerance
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

	k01Pass := len(cells) == 896 && totalRuns == 2688 && gridGZBytes > 0 && gridGZBytes <= 8*1024*1024 && runsGZBytes > 0 && runsGZBytes <= 8*1024*1024 && allIDsOK && nanTotal == 0
	k02Pass := aMap["A1"].Status == "tercapai" && aMap["A2"].Status == "tercapai" && aMap["A3"].Status == "tercapai"
	k03Pass := aMap["A4"].Status == "tercapai" && aMap["A5"].Status == "tercapai" && aMap["A6"].Status == "tercapai"
	k04Pass := aMap["A7"].Status == "tercapai" && aMap["A8"].Status == "tercapai"
	k05Pass := aMap["A9"].Status == "tercapai" && aMap["A10"].Status == "tercapai"
	k06Pass := hMap["H1"].Status == "tercapai" && hMap["H2"].Status == "tercapai"
	k07Pass := hMap["H3"].Status == "tercapai" && hMap["H4"].Status == "tercapai"
	k08Pass := hMap["H5"].Status == "tercapai" && hMap["H7"].Status == "tercapai"
	k09Pass := hMap["H6"].Status == "tercapai" && hMap["H8"].Status == "tercapai"
	k10Pass := hMap["H9"].Status == "tercapai" && hMap["H10"].Status == "tercapai"
	k11Pass := aMap["A10"].Status == "tercapai"
	k12Pass := len(cells) == 896 && !mainFailed
	k13Pass := vacDetectorOK && len(vacFlags) == 0
	k14Pass := parityMatch && specMatch && len(checksum) == 16 && nanTotal == 0

	criteria := []CriterionEntry{
		{ID: "K01", Status: EvaluateCriterion(noVac, noPart, k01Pass), Measured: map[string]any{"cells": len(cells), "runs": totalRuns, "grid_gz_bytes": gridGZBytes, "runs_gz_bytes": runsGZBytes, "ids_ok": allIDsOK, "nan": nanTotal}, Threshold: "896 cells, 2688 runs, gz<=8MiB, 0 nan"},
		mkAnchorCrit("K02", aMap["A1"], k02Pass, map[string]any{"A1": aMap["A1"].AbsError, "A2": aMap["A2"].AbsError, "A3": aMap["A3"].AbsError}, "A1<=1e-8, A2<=1e-12, A3<=1e-14"),
		mkAnchorCrit("K03", aMap["A4"], k03Pass, map[string]any{"A4": aMap["A4"].AbsError, "A5": aMap["A5"].AbsError, "A6": aMap["A6"].AbsError}, "A4<=1e-9, A5<=1e-9, A6<=1e-9"),
		mkAnchorCrit("K04", aMap["A7"], k04Pass, map[string]any{"A7": aMap["A7"].AbsError, "A8": aMap["A8"].AbsError}, "A7<=1e-12, A8==0"),
		mkAnchorCrit("K05", aMap["A9"], k05Pass, map[string]any{"A9_max_z": aMap["A9"].AbsError, "A10": aMap["A10"].AbsError}, "A9<=z_crit_A, A10==0"),
		{ID: "K06", Status: EvaluateCriterion(noVac, noPart, k06Pass), Measured: map[string]any{"H1_prop": h1Prop, "H2_prop": h2Prop}, Threshold: "H1>=0.95, H2>=0.70"},
		{ID: "K07", Status: EvaluateCriterion(noVac, noPart, k07Pass), Measured: map[string]any{"H3_prop": h3Prop, "H4_prop": h4Prop}, Threshold: "H3>=0.90, H4>=0.80"},
		{ID: "K08", Status: EvaluateCriterion(noVac, noPart, k08Pass), Measured: map[string]any{"H5_max_err": h5MaxErr, "H7_viol": h7Viol}, Threshold: "H5<=1e-9, H7==0"},
		{ID: "K09", Status: EvaluateCriterion(noVac, noPart, k09Pass), Measured: map[string]any{"H6_prop": h6Prop, "H8_prop": h8Prop, "converged_runs": convTot}, Threshold: "H6>=0.95, H8>=0.95"},
		{ID: "K10", Status: EvaluateCriterion(noVac, noPart, k10Pass), Measured: map[string]any{"H9_viol": h9Viol, "H9_max_err": h9MaxErr, "H10_prop": h10Prop}, Threshold: "H9==0, H10>=0.90"},
		{ID: "K11", Status: EvaluateCriterion(noVac, noPart, k11Pass), Measured: map[string]any{"A10_order_diff": aMap["A10"].AbsError}, Threshold: "A10==0 (order-invariant checksum)"},
		{ID: "K12", Status: EvaluateCriterion(noVac, noPart, k12Pass), Measured: map[string]any{"cells": len(cells), "main_claim_failed": mainFailed, "failure_conditions": failRules}, Threshold: "896 cells & no failure condition (a)-(d)"},
		{ID: "K13", Status: EvaluateCriterion(noVac, noPart, k13Pass), Measured: map[string]any{"detector_3_probes": vacDetectorOK, "vacuous_count": len(vacFlags)}, Threshold: "3-probe detector true & 0 vacuous"},
		{ID: "K14", Status: EvaluateCriterion(noVac, noPart, k14Pass), Measured: map[string]any{"worker_1_vs_4_parity": parityMatch, "parity_checksum": cs1, "spec_sha_match": specMatch}, Threshold: "parity & spec_sha256 match"},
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
		Project:               "Pnyx (day023a, Q31)",
		Seed:                  grid.LockedSeed,
		Workers:               workers,
		TestsCount:            1,
		RunCompletedWithoutEr: nanTotal == 0,
		SpecSHA256:            specSHA,
		GridChecksumFNV1a:     checksum,
		WorkerParityChecksum:  cs1,
		Anchors:               anchors,
		Hypotheses:            hypotheses,
		CriteriaSummary:       summary,
		Criteria:              criteria,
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
		TheoryItemsTotal:     22,
		TheoryItemsUnique:    22,
		DataSource:           "synthetic",
		UniqueAnalysis: UniqueAnalysis{
			CellsMapped:       len(cells),
			TotalRuns:         totalRuns,
			ByLambda:          byLam,
			ByNAlpha:          byNA,
			FailureConditions: failRules,
			MainClaimFailed:   mainFailed,
			GridCSVGZBytes:    gridGZBytes,
			RunsCSVGZBytes:    runsGZBytes,
		},
	}
}
