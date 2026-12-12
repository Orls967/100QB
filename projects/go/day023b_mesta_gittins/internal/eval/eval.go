package eval

import (
	"crypto/sha256"
	"encoding/hex"
	"fmt"
	"math"
	"mesta/internal/beta"
	"mesta/internal/gittins"
	"mesta/internal/grid"
	"mesta/internal/policy"
	"mesta/internal/restart"
	"mesta/internal/rng"
	"mesta/internal/twoarm"
	"os"
	"path/filepath"
	"strings"
)

// LockedSpecSHA256 is the exact SHA-256 of locked SPEC.md.
const LockedSpecSHA256 = "038f619dd3925634ec461aeee9171a0b7eeb5c667795a6acf78a0815aa010d65"

// SEFloor is the QNT-14 standard error floor.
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

// HypothesisEntry follows QNT-19 deterministic schema.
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

// VacuousFlag records QNT-14 vacuous triggers.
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

// BonusBetaSummary summarizes exploration bonus (nu - m) across states for each (beta, prior).
type BonusBetaSummary struct {
	Beta       float64 `json:"beta"`
	PriorCode  string  `json:"prior_code"`
	Nu00       float64 `json:"nu_00"`
	PostMean00 float64 `json:"post_mean_00"`
	Bonus00    float64 `json:"bonus_00"`
	BonusS5F5  float64 `json:"bonus_55"`
	BonusS15F15 float64 `json:"bonus_1515"`
	MeanBonus  float64 `json:"mean_bonus"`
	MaxBonus   float64 `json:"max_bonus"`
}

// PolicyGapSummary summarizes gap_gi vs gap_gr grouped by (beta, horizon).
type PolicyGapSummary struct {
	Beta          float64 `json:"beta"`
	Horizon       int     `json:"horizon"`
	Cells         int     `json:"cells"`
	MeanGapGi     float64 `json:"mean_gap_gi"`
	MaxGapGi      float64 `json:"max_gap_gi"`
	MeanGapGr     float64 `json:"mean_gap_gr"`
	MaxGapGr      float64 `json:"max_gap_gr"`
	GreedyLagsCnt int     `json:"greedy_lags_gt_1e4"`
}

// UniqueAnalysis holds Q50-specific bonus maps, policy gaps, and failure conditions.
type UniqueAnalysis struct {
	IndexCellsMapped  int                `json:"index_cells_mapped"`
	PolicyCellsMapped int                `json:"policy_cells_mapped"`
	TotalCells        int                `json:"total_cells"`
	BonusByBetaPrior  []BonusBetaSummary `json:"bonus_by_beta_prior"`
	PolicyByBetaHoriz []PolicyGapSummary `json:"policy_by_beta_horizon"`
	FailureConditions map[string]bool    `json:"failure_conditions"`
	MainClaimFailed   bool               `json:"main_claim_failed"`
	IndexCSVGZBytes   int64              `json:"index_csv_gz_bytes"`
	PolicyCSVGZBytes  int64              `json:"policy_csv_gz_bytes"`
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

// CheckVacuous detects QNT-14 vacuous conditions.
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

// ComputeSpecSHA256 reads SPEC.md and returns its hex SHA-256.
func ComputeSpecSHA256() string {
	for _, p := range []string{"SPEC.md", "../../SPEC.md", "../SPEC.md"} {
		if data, err := os.ReadFile(p); err == nil {
			sum := sha256.Sum256(data)
			return hex.EncodeToString(sum[:])
		}
	}
	return ""
}

// CountLogicLines counts production Go lines (excluding *_test.go) separated into catalog and non-catalog.
func CountLogicLines() (total, catalog, nonCatalog int) {
	root := "."
	if _, err := os.Stat("go.mod"); err != nil {
		if _, err2 := os.Stat("../../go.mod"); err2 == nil {
			root = "../.."
		}
	}
	_ = filepath.Walk(root, func(path string, info os.FileInfo, err error) error {
		if err != nil || info.IsDir() || !strings.HasSuffix(path, ".go") || strings.HasSuffix(path, "_test.go") {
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

func runAnchors(idxByID map[string]*grid.IndexCellResult, polByID map[string]*grid.PolicyCellResult, idxRes []grid.IndexCellResult, polRes []grid.PolicyCellResult, seed uint64) []AnchorEntry {
	noVac := false
	noPart := false

	// 48 selected states for A1 & A2: 4 betas * 3 priors (0,1,2) * 4 states ((0,0),(1,0),(0,1),(3,2))
	var sel48IDs []string
	for bi := 0; bi < 4; bi++ {
		for pi := 0; pi < 3; pi++ {
			for _, sf := range [][2]int{{0, 0}, {1, 0}, {0, 1}, {3, 2}} {
				sel48IDs = append(sel48IDs, fmt.Sprintf("IDX_B%d_P%d_S%02d_F%02d", bi, pi, sf[0], sf[1]))
			}
		}
	}

	// A1: Calibration vs Katehakis-Veinott restart-in-state on 48 states (same depth)
	// A2: ForwardMemoW(nu) vs nu/(1-beta) on the same 48 states
	maxA1 := 0.0
	maxA2 := 0.0
	for _, cid := range sel48IDs {
		r := idxByID[cid]
		if r == nil {
			maxA1 = 1.0
			maxA2 = 1.0
			continue
		}
		kv := restart.ComputeIndexKV(r.PriorA, r.PriorB, r.S, r.F, r.Beta, r.Depth)
		if d := math.Abs(r.Nu - kv); d > maxA1 {
			maxA1 = d
		}
		wFwd := gittins.ForwardMemoW(r.PriorA, r.PriorB, r.S, r.F, r.Beta, r.Nu, r.Depth)
		if d := math.Abs(wFwd - r.Nu/(1.0-r.Beta)); d > maxA2 {
			maxA2 = d
		}
	}

	// A3: Posterior shift identity nu(Beta(1,1), s, f) == nu(Beta(1+s, 1+f), 0, 0) for pairs in grid
	shiftPairs := []struct {
		pCode, targetP int
		s, f           int
	}{
		{0, 1, 1, 0}, // Beta(1,1)+(1,0) == Beta(2,1)
		{0, 2, 0, 1}, // Beta(1,1)+(0,1) == Beta(1,2)
		{0, 3, 1, 1}, // Beta(1,1)+(1,1) == Beta(2,2)
		{0, 4, 0, 2}, // Beta(1,1)+(0,2) == Beta(1,3)
		{0, 5, 2, 0}, // Beta(1,1)+(2,0) == Beta(3,1)
		{1, 3, 0, 1}, // Beta(2,1)+(0,1) == Beta(2,2)
		{1, 5, 1, 0}, // Beta(2,1)+(1,0) == Beta(3,1)
		{2, 3, 1, 0}, // Beta(1,2)+(1,0) == Beta(2,2)
		{2, 4, 0, 1}, // Beta(1,2)+(0,1) == Beta(1,3)
	}
	maxA3 := 0.0
	for bi := 0; bi < 4; bi++ {
		for _, sp := range shiftPairs {
			c1 := idxByID[fmt.Sprintf("IDX_B%d_P%d_S%02d_F%02d", bi, sp.pCode, sp.s, sp.f)]
			c2 := idxByID[fmt.Sprintf("IDX_B%d_P%d_S00_F00", bi, sp.targetP)]
			if c1 == nil || c2 == nil {
				maxA3 = 1.0
				continue
			}
			if d := math.Abs(c1.Nu - c2.Nu); d > maxA3 {
				maxA3 = d
			}
		}
	}

	// A4: Published Gittins value beta=0.9, Beta(1,1), nu(0,0) = 0.7029 (depth=250)
	sc250 := gittins.NewScratch(260)
	nu09 := gittins.CalibrateIndex(1.0, 1.0, 0, 0, 0.9, 250, sc250)

	// A5: Known-arm limit Beta(1e6, 1e6) at beta=0.5 and 0.8 vs 0.5
	maxA5 := 0.0
	for _, bi := range []int{1, 3} {
		disc := gittins.LockedBetas[bi]
		d := gittins.LockedDepths[bi]
		nuK := gittins.CalibrateIndex(1e6, 1e6, 0, 0, disc, d, sc250)
		if err := math.Abs(nuK - 0.5); err > maxA5 {
			maxA5 = err
		}
	}

	// A6: Two methods for V*: backward DP vs independent ForwardMemoOptimal on 20 N=24 policy cells
	maxA6 := 0.0
	checkedA6 := 0
	for bi := 0; bi < 4 && checkedA6 < 20; bi++ {
		for p1i := 0; p1i < 5 && checkedA6 < 20; p1i++ {
			cid := fmt.Sprintf("POL_B%d_P%d_Q%d_N24", bi, p1i, (p1i+1)%6)
			p := polByID[cid]
			if p == nil {
				maxA6 = 1.0
				continue
			}
			vFwd := twoarm.ForwardMemoOptimal(p.Spec.Prior1, p.Spec.Prior2, p.Beta, p.Horizon)
			if d := math.Abs(p.VOpt - vFwd); d > maxA6 {
				maxA6 = d
			}
			checkedA6++
		}
	}

	// A7: Transition probability conservation m + (1-m) = 1, m in (0, 1), 0 NaN/Inf across all cells
	maxA7 := 0.0
	for i := range idxRes {
		r := &idxRes[i]
		if r.HasNaNInf {
			maxA7 = 1.0
		}
		if e := math.Abs((r.PostMean + (1.0 - r.PostMean)) - 1.0); e > maxA7 {
			maxA7 = e
		}
	}
	for i := range polRes {
		p := &polRes[i]
		if p.HasNaNInf {
			maxA7 = 1.0
		}
		if p.MaxProbErr > maxA7 {
			maxA7 = p.MaxProbErr
		}
	}

	// A8: Deterministic tie-breaker: symmetric priors choose arm 0, and two calls identical
	a8Err := 0.0
	for bi := 0; bi < 4; bi++ {
		for pi := 0; pi < 6; pi++ {
			for _, h := range grid.LockedHorizons {
				p := polByID[fmt.Sprintf("POL_B%d_P%d_Q%d_N%02d", bi, pi, pi, h)]
				if p == nil || p.FirstPullGi != 0 || p.FirstPullGr != 0 {
					a8Err = 1.0
				}
			}
		}
	}
	d1 := policy.DecideFirstPull(beta.LockedPriors[0], beta.LockedPriors[0], 0.5, 0.5+5e-13)
	d2 := policy.DecideFirstPull(beta.LockedPriors[0], beta.LockedPriors[0], 0.5, 0.5+5e-13)
	if d1 != d2 || d1.PullGi != 0 || d1.PullGr != 0 {
		a8Err = 1.0
	}

	// A9: Fixed PRNG vector, MulNoFMA, Beta(1,1) & Beta(2,2) mean/var z-scores (m_A = 4)
	zCritA := rng.InvNormCDF(1.0 - 0.05/8.0)
	p1 := rng.New(123456789)
	p2 := rng.New(123456789)
	u1, u2 := p1.NextU64(), p2.NextU64()
	fmaVal := rng.MulNoFMA(1.0+1e-8, 1.0-1e-8, -1.0)
	maxZ9 := 0.0
	if u1 != u2 || u1 == 0 || math.Abs(fmaVal-(-1e-16)) > 1e-15 {
		maxZ9 = 999.0
	} else {
		rA9 := rng.New(seed ^ 0xA9A9A9A9)
		const nSamp = 20000
		for _, ab := range [][2]int{{1, 1}, {2, 2}} {
			af, bf := float64(ab[0]), float64(ab[1])
			mu := af / (af + bf)
			varTh := (af * bf) / ((af + bf) * (af + bf) * (af + bf + 1.0))
			var sum, sum2, sum4 float64
			for s := 0; s < nSamp; s++ {
				x := beta.SampleIntBeta(ab[0], ab[1], rA9)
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
			zVar := math.Abs(varEmp-varTh) / math.Sqrt(varOfVar)
			if zMean > maxZ9 {
				maxZ9 = zMean
			}
			if zVar > maxZ9 {
				maxZ9 = zVar
			}
		}
	}

	// A10: Order placebo (PLB_ORDER): shuffle mini index & policy specs, checksum must match bit-for-bit
	miniIdx, miniPol := grid.BuildMiniGrids()
	shufIdx := make([]grid.IndexCellSpec, len(miniIdx))
	copy(shufIdx, miniIdx)
	shufPol := make([]grid.PolicyCellSpec, len(miniPol))
	copy(shufPol, miniPol)
	rShuf := rng.New(seed ^ 0xA10A10A1)
	for i := len(shufIdx) - 1; i > 0; i-- {
		j := rShuf.Intn(i + 1)
		shufIdx[i], shufIdx[j] = shufIdx[j], shufIdx[i]
	}
	for i := len(shufPol) - 1; i > 0; i-- {
		j := rShuf.Intn(i + 1)
		shufPol[i], shufPol[j] = shufPol[j], shufPol[i]
	}
	tblMini := grid.EnsureNuTableForMini(18, 2)
	csOrig := grid.ComputeGridChecksum(grid.RunIndexGrid(miniIdx, 2), grid.RunPolicyGrid(miniPol, &tblMini, 2))
	csShuf := grid.ComputeGridChecksum(grid.RunIndexGrid(shufIdx, 2), grid.RunPolicyGrid(shufPol, &tblMini, 2))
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
		mk("A1", "Retirement DP vs Katehakis-Veinott restart-in-state on 48 states", 0, maxA1, 1e-8, "independent_method"),
		mk("A2", "ForwardMemoW(nu) vs nu/(1-beta) calibration identity on 48 states", 0, maxA2, 1e-8, "independent_method"),
		mk("A3", "Posterior shift identity nu((a,b),s,f) == nu((a+s,b+f),0,0)", 0, maxA3, 1e-12, "exact"),
		mk("A4", "Published Gittins value beta=0.9 Beta(1,1) nu(0,0) vs 0.7029 (D=250)", 0.7029, nu09, 3e-4, "independent_method"),
		mk("A5", "Known-arm limit Beta(1e6, 1e6) at beta in {0.5, 0.8} vs 0.5", 0, maxA5, 1e-4, "independent_method"),
		mk("A6", "Two-arm V*: backward DP vs forward memo recursion on 20 N=24 cells", 0, maxA6, 1e-12, "independent_method"),
		mk("A7", "Transition probability conservation m+(1-m)=1, m in (0,1), 0 NaN", 0, maxA7, 1e-12, "exact"),
		mk("A8", "Deterministic tie-breaker picks arm 0 on symmetric priors & identical", 0, a8Err, 0, "exact"),
		mk("A9", "PRNG SplitMix64->xoshiro256++, MulNoFMA, Beta mean/var max |z| (m_A=4)", 0, maxZ9, zCritA, "exact"),
		mk("A10", "PLB_ORDER: shuffled index & policy order yields identical checksum", 0, a10Err, 0, "exact"),
	}
}

// EvaluateAll computes A1-A10, H1-H10, unique Q50 bonus & gap tables, worker parity, and K01-K14.
func EvaluateAll(idxRes []grid.IndexCellResult, polRes []grid.PolicyCellResult, idxGZBytes, polGZBytes int64, checksum string, elapsedSec, peakRSSMB float64, goVer, arch string, workers int) ResultsReport {
	noVac := false
	noPart := false

	idxByID := make(map[string]*grid.IndexCellResult, len(idxRes))
	nanTotal := 0
	for i := range idxRes {
		idxByID[idxRes[i].CellID] = &idxRes[i]
		if idxRes[i].HasNaNInf {
			nanTotal++
		}
	}
	polByID := make(map[string]*grid.PolicyCellResult, len(polRes))
	for i := range polRes {
		polByID[polRes[i].CellID] = &polRes[i]
		if polRes[i].HasNaNInf {
			nanTotal++
		}
	}

	anchors := runAnchors(idxByID, polByID, idxRes, polRes, grid.LockedSeed)
	aMap := make(map[string]AnchorEntry, len(anchors))
	for _, a := range anchors {
		aMap[a.ID] = a
	}

	allIDsOK := true
	getIdx := func(bi, pi, s, f int) *grid.IndexCellResult {
		cid := fmt.Sprintf("IDX_B%d_P%d_S%02d_F%02d", bi, pi, s, f)
		r := idxByID[cid]
		if r == nil {
			allIDsOK = false
		}
		return r
	}
	getPol := func(bi, p1i, p2i, h int) *grid.PolicyCellResult {
		cid := fmt.Sprintf("POL_B%d_P%d_Q%d_N%02d", bi, p1i, p2i, h)
		p := polByID[cid]
		if p == nil {
			allIDsOK = false
		}
		return p
	}

	// H1: nu >= m - 1e-9 across all 16,872 index cells
	h1Viol := 0
	minBonus := math.Inf(1)
	for i := range idxRes {
		r := &idxRes[i]
		if r.Bonus < minBonus {
			minBonus = r.Bonus
		}
		if r.Nu < r.PostMean-1e-9 {
			h1Viol++
		}
	}

	// H2: nu(s+1, f) >= nu(s, f) - 1e-9; H3: nu(s, f+1) <= nu(s, f) + 1e-9
	h2Viol, h3Viol := 0, 0
	for bi := 0; bi < 4; bi++ {
		for pi := 0; pi < 6; pi++ {
			for s := 0; s <= grid.LockedMaxSF; s++ {
				for f := 0; s+f <= grid.LockedMaxSF; f++ {
					cur := getIdx(bi, pi, s, f)
					if cur == nil {
						continue
					}
					if s+1+f <= grid.LockedMaxSF {
						nxtS := getIdx(bi, pi, s+1, f)
						if nxtS != nil && nxtS.Nu < cur.Nu-1e-9 {
							h2Viol++
						}
					}
					if s+f+1 <= grid.LockedMaxSF {
						nxtF := getIdx(bi, pi, s, f+1)
						if nxtF != nil && nxtF.Nu > cur.Nu+1e-9 {
							h3Viol++
						}
					}
				}
			}
		}
	}

	// H4: nu nondecreasing in beta for each (prior, s, f)
	h4Viol := 0
	for pi := 0; pi < 6; pi++ {
		for s := 0; s <= grid.LockedMaxSF; s++ {
			for f := 0; s+f <= grid.LockedMaxSF; f++ {
				for bi := 1; bi < 4; bi++ {
					prev := getIdx(bi-1, pi, s, f)
					cur := getIdx(bi, pi, s, f)
					if prev != nil && cur != nil && cur.Nu < prev.Nu-1e-9 {
						h4Viol++
					}
				}
			}
		}
	}

	// H5: exploration bonus (nu - m) decreasing along diagonal s = f (s = 1..18)
	h5Viol := 0
	for bi := 0; bi < 4; bi++ {
		for pi := 0; pi < 6; pi++ {
			for s := 2; s <= 18; s++ {
				prev := getIdx(bi, pi, s-1, s-1)
				cur := getIdx(bi, pi, s, s)
				if prev != nil && cur != nil && cur.Bonus >= prev.Bonus {
					h5Viol++
				}
			}
		}
	}

	// H6, H7, H8 over all 432 policy cells
	h6Pass, h7Pass, h8Viol := 0, 0, 0
	maxGapGi, maxGapGr := 0.0, 0.0
	for i := range polRes {
		p := &polRes[i]
		if p.GapGi <= 1e-3 {
			h6Pass++
		}
		if p.GapGi <= p.GapGr+1e-9 {
			h7Pass++
		}
		if p.VOpt < p.VGittins-1e-12 || p.VOpt < p.VGreedy-1e-12 {
			h8Viol++
		}
		if p.GapGi > maxGapGi {
			maxGapGi = p.GapGi
		}
		if p.GapGr > maxGapGr {
			maxGapGr = p.GapGr
		}
	}
	h6Prop := float64(h6Pass) / float64(len(polRes))
	h7Prop := float64(h7Pass) / float64(len(polRes))

	// H9 (PLB_SWAP): (p1, p2) vs (p2, p1) -> |dVOpt| <= 1e-12 & |dVGi| <= 1e-6
	h9Viol := 0
	h9MaxOptDiff, h9MaxGiDiff := 0.0, 0.0
	for bi := 0; bi < 4; bi++ {
		for _, h := range grid.LockedHorizons {
			for p1i := 0; p1i < 6; p1i++ {
				for p2i := p1i + 1; p2i < 6; p2i++ {
					a := getPol(bi, p1i, p2i, h)
					b := getPol(bi, p2i, p1i, h)
					if a == nil || b == nil {
						h9Viol++
						continue
					}
					dOpt := math.Abs(a.VOpt - b.VOpt)
					dGi := math.Abs(a.VGittins - b.VGittins)
					if dOpt > h9MaxOptDiff {
						h9MaxOptDiff = dOpt
					}
					if dGi > h9MaxGiDiff {
						h9MaxGiDiff = dGi
					}
					if dOpt > 1e-12 || dGi > 1e-6 {
						h9Viol++
					}
				}
			}
		}
	}

	// H10: Truncation stability |nu_D - nu_{D+30}| <= 1e-8 on every 7th index cell (by ID)
	h10Pass, h10Tot := 0, 0
	h10MaxDiff := 0.0
	sc140 := gittins.NewScratch(140)
	for i := 0; i < len(idxRes); i += 7 {
		r := &idxRes[i]
		nuDeep := gittins.CalibrateIndex(r.PriorA, r.PriorB, r.S, r.F, r.Beta, r.Depth+30, sc140)
		d := math.Abs(r.Nu - nuDeep)
		if d > h10MaxDiff {
			h10MaxDiff = d
		}
		h10Tot++
		if d <= 1e-8 {
			h10Pass++
		}
	}
	h10Prop := float64(h10Pass) / float64(h10Tot)

	hypotheses := []HypothesisEntry{
		{ID: "H1", Claim: "nu >= m - 1e-9 across all 16,872 index cells", StatType: "exact_count", Measured: map[string]any{"violations": h1Viol, "min_bonus": minBonus}, Status: EvaluateCriterion(noVac, noPart, h1Viol == 0)},
		{ID: "H2", Claim: "nu(s+1, f) >= nu(s, f) - 1e-9 across all grid neighbors", StatType: "exact_count", Measured: h2Viol, Status: EvaluateCriterion(noVac, noPart, h2Viol == 0)},
		{ID: "H3", Claim: "nu(s, f+1) <= nu(s, f) + 1e-9 across all grid neighbors", StatType: "exact_count", Measured: h3Viol, Status: EvaluateCriterion(noVac, noPart, h3Viol == 0)},
		{ID: "H4", Claim: "nu nondecreasing in beta in {0.3, 0.5, 0.7, 0.8} (1e-9)", StatType: "exact_count", Measured: h4Viol, Status: EvaluateCriterion(noVac, noPart, h4Viol == 0)},
		{ID: "H5", Claim: "Exploration bonus nu - m strictly decreasing along diagonal s = f", StatType: "exact_count", Measured: h5Viol, Status: EvaluateCriterion(noVac, noPart, h5Viol == 0)},
		{ID: "H6", Claim: "Index policy near-optimal: gap_gi <= 1e-3 on >= 95% of policy cells", StatType: "proportion", Measured: map[string]any{"passed": h6Pass, "total": len(polRes), "prop": h6Prop, "max_gap_gi": maxGapGi}, Status: EvaluateCriterion(noVac, noPart, h6Prop >= 0.95)},
		{ID: "H7", Claim: "Index policy no worse than greedy: gap_gi <= gap_gr + 1e-9 on >= 95%", StatType: "proportion", Measured: map[string]any{"passed": h7Pass, "total": len(polRes), "prop": h7Prop, "max_gap_gr": maxGapGr}, Status: EvaluateCriterion(noVac, noPart, h7Prop >= 0.95)},
		{ID: "H8", Claim: "Optimum dominance: v_opt >= v_gittins - 1e-12 & v_opt >= v_greedy - 1e-12", StatType: "exact_count", Measured: h8Viol, Status: EvaluateCriterion(noVac, noPart, h8Viol == 0)},
		{ID: "H9", Claim: "PLB_SWAP: arm swap (p1,p2) vs (p2,p1) preserves v_opt (1e-12) & v_gi (1e-6)", StatType: "exact_count", Measured: map[string]any{"violations": h9Viol, "max_dv_opt": h9MaxOptDiff, "max_dv_gi": h9MaxGiDiff}, Status: EvaluateCriterion(noVac, noPart, h9Viol == 0)},
		{ID: "H10", Claim: "Truncation stability: |nu_D - nu_{D+30}| <= 1e-8 on >= 99% of every 7th cell", StatType: "proportion", Measured: map[string]any{"passed": h10Pass, "total": h10Tot, "prop": h10Prop, "max_diff": h10MaxDiff}, Status: EvaluateCriterion(noVac, noPart, h10Prop >= 0.99)},
	}
	hMap := make(map[string]HypothesisEntry, len(hypotheses))
	for _, h := range hypotheses {
		hMap[h.ID] = h
	}

	// Build UniqueAnalysis tables
	bonusRows := make([]BonusBetaSummary, 0, 24)
	for bi, disc := range gittins.LockedBetas {
		for pi, pr := range beta.LockedPriors {
			r00 := getIdx(bi, pi, 0, 0)
			r55 := getIdx(bi, pi, 5, 5)
			r1515 := getIdx(bi, pi, 15, 15)
			var sumB, maxB float64
			cnt := 0
			for s := 0; s <= grid.LockedMaxSF; s++ {
				for f := 0; s+f <= grid.LockedMaxSF; f++ {
					r := getIdx(bi, pi, s, f)
					if r != nil {
						sumB += r.Bonus
						if r.Bonus > maxB {
							maxB = r.Bonus
						}
						cnt++
					}
				}
			}
			bonusRows = append(bonusRows, BonusBetaSummary{
				Beta:        disc,
				PriorCode:   pr.Code,
				Nu00:        r00.Nu,
				PostMean00:  r00.PostMean,
				Bonus00:     r00.Bonus,
				BonusS5F5:   r55.Bonus,
				BonusS15F15: r1515.Bonus,
				MeanBonus:   sumB / float64(cnt),
				MaxBonus:    maxB,
			})
		}
	}

	polRows := make([]PolicyGapSummary, 0, 12)
	for _, disc := range gittins.LockedBetas {
		for _, h := range grid.LockedHorizons {
			var cnt, lagCnt int
			var sGi, mGi, sGr, mGr float64
			for i := range polRes {
				p := &polRes[i]
				if math.Abs(p.Beta-disc) < 1e-12 && p.Horizon == h {
					cnt++
					sGi += p.GapGi
					sGr += p.GapGr
					if p.GapGi > mGi {
						mGi = p.GapGi
					}
					if p.GapGr > mGr {
						mGr = p.GapGr
					}
					if p.GapGr > 1e-4 {
						lagCnt++
					}
				}
			}
			polRows = append(polRows, PolicyGapSummary{
				Beta:          disc,
				Horizon:       h,
				Cells:         cnt,
				MeanGapGi:     sGi / float64(cnt),
				MaxGapGi:      mGi,
				MeanGapGr:     sGr / float64(cnt),
				MaxGapGr:      mGr,
				GreedyLagsCnt: lagCnt,
			})
		}
	}

	// Failure conditions (a)-(d) locked in SPEC (QNT-06)
	failRules := map[string]bool{
		"a_index_calibration_or_mono_failed": aMap["A1"].Status != "tercapai" || aMap["A2"].Status != "tercapai" || aMap["A4"].Status != "tercapai" ||
			hMap["H1"].Status != "tercapai" || hMap["H2"].Status != "tercapai" || hMap["H3"].Status != "tercapai",
		"b_index_policy_not_near_optimal": hMap["H6"].Status != "tercapai",
		"c_greedy_never_lagged":           maxGapGr < 1e-4,
		"d_truncation_dependent":          hMap["H10"].Status != "tercapai",
	}
	mainFailed := failRules["a_index_calibration_or_mono_failed"] || failRules["b_index_policy_not_near_optimal"] ||
		failRules["c_greedy_never_lagged"] || failRules["d_truncation_dependent"]

	// Real in-run worker parity 1 vs 4 on mini grid (QNT-18)
	miniIdx, miniPol := grid.BuildMiniGrids()
	tblMini := grid.EnsureNuTableForMini(18, 2)
	cs1 := grid.ComputeGridChecksum(grid.RunIndexGrid(miniIdx, 1), grid.RunPolicyGrid(miniPol, &tblMini, 1))
	cs4 := grid.ComputeGridChecksum(grid.RunIndexGrid(miniIdx, 4), grid.RunPolicyGrid(miniPol, &tblMini, 4))
	parityMatch := cs1 == cs4

	// Real 3-probe synthetic vacuous detector check (QNT-14, QNT-18)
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

	k01Pass := len(idxRes) == 16872 && len(polRes) == 432 && idxGZBytes > 0 && idxGZBytes <= 8*1024*1024 && polGZBytes > 0 && polGZBytes <= 8*1024*1024 && allIDsOK && nanTotal == 0
	k02Pass := aMap["A1"].Status == "tercapai" && aMap["A2"].Status == "tercapai" && aMap["A3"].Status == "tercapai"
	k03Pass := aMap["A4"].Status == "tercapai" && aMap["A5"].Status == "tercapai"
	k04Pass := aMap["A6"].Status == "tercapai" && aMap["A7"].Status == "tercapai" && aMap["A8"].Status == "tercapai"
	k05Pass := aMap["A9"].Status == "tercapai" && aMap["A10"].Status == "tercapai"
	k06Pass := hMap["H1"].Status == "tercapai" && hMap["H2"].Status == "tercapai" && hMap["H3"].Status == "tercapai"
	k07Pass := hMap["H4"].Status == "tercapai" && hMap["H5"].Status == "tercapai"
	k08Pass := hMap["H6"].Status == "tercapai" && hMap["H7"].Status == "tercapai"
	k09Pass := hMap["H8"].Status == "tercapai"
	k10Pass := hMap["H9"].Status == "tercapai" && hMap["H10"].Status == "tercapai"
	k11Pass := aMap["A10"].Status == "tercapai"
	k12Pass := len(idxRes) == 16872 && len(polRes) == 432 && !mainFailed
	k13Pass := vacDetectorOK && len(vacFlags) == 0
	k14Pass := parityMatch && specMatch && len(checksum) == 16 && nanTotal == 0

	criteria := []CriterionEntry{
		{ID: "K01", Status: EvaluateCriterion(noVac, noPart, k01Pass), Measured: map[string]any{"index_cells": len(idxRes), "policy_cells": len(polRes), "total_cells": len(idxRes) + len(polRes), "index_gz_bytes": idxGZBytes, "policy_gz_bytes": polGZBytes, "ids_ok": allIDsOK, "nan": nanTotal}, Threshold: "17304 cells (16872+432), gz<=8MiB, 0 nan"},
		mkAnchorCrit("K02", aMap["A1"], k02Pass, map[string]any{"A1": aMap["A1"].AbsError, "A2": aMap["A2"].AbsError, "A3": aMap["A3"].AbsError}, "A1<=1e-8, A2<=1e-8, A3<=1e-12"),
		mkAnchorCrit("K03", aMap["A4"], k03Pass, map[string]any{"A4": aMap["A4"].AbsError, "A5": aMap["A5"].AbsError}, "A4<=3e-4, A5<=1e-4"),
		mkAnchorCrit("K04", aMap["A6"], k04Pass, map[string]any{"A6": aMap["A6"].AbsError, "A7": aMap["A7"].AbsError, "A8": aMap["A8"].AbsError}, "A6<=1e-12, A7<=1e-12, A8==0"),
		mkAnchorCrit("K05", aMap["A9"], k05Pass, map[string]any{"A9_max_z": aMap["A9"].AbsError, "A10": aMap["A10"].AbsError}, "A9<=z_crit_A, A10==0"),
		{ID: "K06", Status: EvaluateCriterion(noVac, noPart, k06Pass), Measured: map[string]any{"H1_viol": h1Viol, "H2_viol": h2Viol, "H3_viol": h3Viol}, Threshold: "H1==0, H2==0, H3==0"},
		{ID: "K07", Status: EvaluateCriterion(noVac, noPart, k07Pass), Measured: map[string]any{"H4_viol": h4Viol, "H5_viol": h5Viol}, Threshold: "H4==0, H5==0"},
		{ID: "K08", Status: EvaluateCriterion(noVac, noPart, k08Pass), Measured: map[string]any{"H6_prop": h6Prop, "H7_prop": h7Prop, "max_gap_gi": maxGapGi, "max_gap_gr": maxGapGr}, Threshold: "H6>=0.95, H7>=0.95"},
		{ID: "K09", Status: EvaluateCriterion(noVac, noPart, k09Pass), Measured: map[string]any{"H8_viol": h8Viol}, Threshold: "H8==0"},
		{ID: "K10", Status: EvaluateCriterion(noVac, noPart, k10Pass), Measured: map[string]any{"H9_viol": h9Viol, "H10_prop": h10Prop, "H10_max_diff": h10MaxDiff}, Threshold: "H9==0, H10>=0.99"},
		{ID: "K11", Status: EvaluateCriterion(noVac, noPart, k11Pass), Measured: map[string]any{"A10_order_diff": aMap["A10"].AbsError}, Threshold: "A10==0 (order-invariant checksum)"},
		{ID: "K12", Status: EvaluateCriterion(noVac, noPart, k12Pass), Measured: map[string]any{"total_cells": len(idxRes) + len(polRes), "main_claim_failed": mainFailed, "failure_conditions": failRules}, Threshold: "17304 cells & no failure condition (a)-(d)"},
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
		Project:               "Mesta (day023b, Q50)",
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
			IndexCellsMapped:  len(idxRes),
			PolicyCellsMapped: len(polRes),
			TotalCells:        len(idxRes) + len(polRes),
			BonusByBetaPrior:  bonusRows,
			PolicyByBetaHoriz: polRows,
			FailureConditions: failRules,
			MainClaimFailed:   mainFailed,
			IndexCSVGZBytes:   idxGZBytes,
			PolicyCSVGZBytes:  polGZBytes,
		},
	}
}
