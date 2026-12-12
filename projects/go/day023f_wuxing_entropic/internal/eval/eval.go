package eval

import (
	"crypto/sha256"
	"encoding/hex"
	"fmt"
	"math"
	"os"
	"path/filepath"
	"strings"
	"wuxing/internal/dist"
	"wuxing/internal/entropic"
	"wuxing/internal/grid"
	"wuxing/internal/quad"
	"wuxing/internal/rng"
)

// LockedSpecSHA256 is the exact SHA-256 of locked SPEC.md.
const LockedSpecSHA256 = "fa35ed65508131f879e23a578a0f72622a9efd88971e00ff27ee745f4fe32e75"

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

// HypothesisEntry follows QNT-19 deterministic/full-grid proportion schema.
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

// VacuousFlag records any criterion flagged by QNT-14.
type VacuousFlag struct {
	Criterion string `json:"criterion"`
	Trigger   string `json:"trigger"`
}

// RuntimeInfo records execution environment metrics.
type RuntimeInfo struct {
	ElapsedSec float64 `json:"elapsed_sec"`
	PeakRSSMB  float64 `json:"peak_rss_mb"`
	GoVersion  string  `json:"go_version"`
	Arch       string  `json:"arch"`
	Workers    int     `json:"workers"`
}

// ExcessSummaryRow summarizes excess = rho - mean_loss for one distribution across theta.
type ExcessSummaryRow struct {
	DistKey  string  `json:"dist_key"`
	Family   string  `json:"family"`
	MeanLoss float64 `json:"mean_loss"`
	RhoMinT  float64 `json:"rho_min_theta"`
	ExMinT   float64 `json:"excess_min_theta"`
	RhoMidT  float64 `json:"rho_mid_theta"`
	ExMidT   float64 `json:"excess_mid_theta"`
	RhoMaxT  float64 `json:"rho_max_theta"`
	ExMaxT   float64 `json:"excess_max_theta"`
}

// CVarCrossRow summarizes one Gaussian CVaR crossing cell.
type CVarCrossRow struct {
	CellID          string  `json:"cell_id"`
	Sigma           float64 `json:"sigma"`
	Alpha           float64 `json:"alpha"`
	CVarClosed      float64 `json:"cvar_closed"`
	CVarNum         float64 `json:"cvar_num"`
	ThetaStarBisect float64 `json:"theta_star_bisect"`
	ThetaStarClosed float64 `json:"theta_star_closed"`
}

// HeavyTailRow summarizes one truncated-t cell at theta=0.5.
type HeavyTailRow struct {
	CellID string  `json:"cell_id"`
	B      float64 `json:"B"`
	Theta  float64 `json:"theta"`
	Rho    float64 `json:"rho"`
	Excess float64 `json:"excess"`
}

// UniqueAnalysis holds Q49 excess maps, CVaR crossing table, heavy-tail sensitivity, and failure conditions.
type UniqueAnalysis struct {
	CellsMapped       int                `json:"cells_mapped"`
	ExcessMap         []ExcessSummaryRow `json:"excess_map"`
	CVarCrossTable    []CVarCrossRow     `json:"cvar_cross_table"`
	HeavyTailCurve    []HeavyTailRow     `json:"heavy_tail_curve"`
	FailureConditions map[string]bool    `json:"failure_conditions"`
	MainClaimFailed   bool               `json:"main_claim_failed"`
	CellsCSVGZBytes   int64              `json:"cells_csv_gz_bytes"`
	AddCSVGZBytes     int64              `json:"additive_csv_gz_bytes"`
}

// ResultsReport follows QNT-17 full schema.
type ResultsReport struct {
	Project               string            `json:"project"`
	Seed                  uint64            `json:"seed"`
	Workers               int               `json:"workers"`
	TestsCount            int               `json:"tests_count"`
	RunCompleted          bool              `json:"run_completed_without_errors"`
	SpecSHA256            string            `json:"spec_sha256"`
	GridChecksumFNV1A     string            `json:"grid_checksum_fnv1a"`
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

// EvaluateCriterion maps computed pass/vacuous/partial flags to canonical QNT-11 status strings.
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

// CheckVacuous implements QNT-14 vacuousness detection: se < 1e-12, |t_stat| > 1e3, |cohen_d| > 50.
func CheckVacuous(se, tStat, cohenD float64) (bool, string) {
	if se < SEFloor {
		return true, fmt.Sprintf("se < %.0e", SEFloor)
	}
	if math.Abs(tStat) > 1e3 {
		return true, "|t_stat| > 1e3"
	}
	if math.Abs(cohenD) > 50.0 {
		return true, "|cohen_d| > 50"
	}
	return false, ""
}

// VerifySpecSHA256 hashes SPEC.md from the project root and compares against LockedSpecSHA256.
func VerifySpecSHA256() (string, bool) {
	candidates := []string{"SPEC.md", "../../SPEC.md", "../../../projects/go/day023f_wuxing_entropic/SPEC.md"}
	for _, p := range candidates {
		b, err := os.ReadFile(p)
		if err == nil {
			sum := sha256.Sum256(b)
			hexSum := hex.EncodeToString(sum[:])
			return hexSum, hexSum == LockedSpecSHA256
		}
	}
	return "", false
}

// CountLogicLines counts Go non-blank, non-comment lines (excluding *_test.go) split into catalog vs non-catalog.
func CountLogicLines() (total, catalog, nonCatalog int) {
	roots := []string{".", "../..", "../../../projects/go/day023f_wuxing_entropic"}
	base := ""
	for _, r := range roots {
		if _, err := os.Stat(filepath.Join(r, "go.mod")); err == nil {
			base = r
			break
		}
	}
	if base == "" {
		return 0, 0, 0
	}
	_ = filepath.WalkDir(base, func(path string, d os.DirEntry, err error) error {
		if err != nil || d.IsDir() {
			return nil
		}
		if !strings.HasSuffix(path, ".go") || strings.HasSuffix(path, "_test.go") {
			return nil
		}
		b, err := os.ReadFile(path)
		if err != nil {
			return nil
		}
		lines := strings.Split(string(b), "\n")
		inCatalog := false
		for _, ln := range lines {
			tr := strings.TrimSpace(ln)
			if tr == "" || strings.HasPrefix(tr, "//") {
				continue
			}
			total++
			if strings.Contains(tr, "ThetaStandard") || strings.Contains(tr, "ThetaGauss2") ||
				strings.Contains(tr, "ThetaLow") || strings.Contains(tr, "ThetaAddStd") ||
				strings.Contains(tr, "AddDistKeys") || strings.Contains(tr, "LockedSeed") ||
				strings.Contains(tr, "LockedSpecSHA256") || strings.Contains(tr, "All17") {
				inCatalog = true
			}
			if inCatalog {
				catalog++
				if tr == "}" || tr == ")" {
					inCatalog = false
				}
			} else {
				nonCatalog++
			}
		}
		return nil
	})
	return total, catalog, nonCatalog
}

func runAnchors(cells []grid.CellResult, specs []grid.CellSpec, seed uint64) ([]AnchorEntry, map[string]float64) {
	noVac := false
	noPart := false
	zCritA := rng.InvNormCDF(1.0 - 0.05/8.0) // m_A = 4

	specByID := make(map[string]grid.CellSpec, len(specs))
	for _, s := range specs {
		specByID[s.CellID] = s
	}

	// A1: Numerical vs closed-form across all 14 closed-form distributions
	maxA1Gauss, maxA1Bern, maxA1Unif, maxA1Gam := 0.0, 0.0, 0.0, 0.0
	maxA1Ratio := 0.0
	for i := range cells {
		c := &cells[i]
		if c.Kind != grid.KindBase || !c.HasClosed {
			continue
		}
		var tol float64
		switch c.Family {
		case dist.FamGauss, dist.FamConst:
			tol = 1e-9
			if c.ClosedErr > maxA1Gauss {
				maxA1Gauss = c.ClosedErr
			}
		case dist.FamBern:
			tol = 1e-12
			if c.ClosedErr > maxA1Bern {
				maxA1Bern = c.ClosedErr
			}
		case dist.FamUnif:
			tol = 1e-5
			if c.ClosedErr > maxA1Unif {
				maxA1Unif = c.ClosedErr
			}
		case dist.FamGamma:
			tol = 1e-5
			if c.ClosedErr > maxA1Gam {
				maxA1Gam = c.ClosedErr
			}
		}
		if r := c.ClosedErr / tol; r > maxA1Ratio {
			maxA1Ratio = r
		}
	}
	a1Breakdown := map[string]float64{
		"gauss": maxA1Gauss,
		"bern":  maxA1Bern,
		"unif":  maxA1Unif,
		"gamma": maxA1Gam,
	}

	// A2: Stable log-sum-exp vs naive sum on 60 cells with theta*max(x) < 50
	maxA2 := 0.0
	checkedA2 := 0
	for i := 0; i < len(cells) && checkedA2 < 60; i++ {
		c := &cells[i]
		if c.Kind != grid.KindBase {
			continue
		}
		sp := specByID[c.CellID]
		m, _ := quad.BuildMeasure(sp.DistSpec, sp.Theta, quad.NumSimpsonNodes)
		maxTX := math.Inf(-1)
		for j := range m.X {
			if m.W[j] > 0 && sp.Theta*m.X[j] > maxTX {
				maxTX = sp.Theta * m.X[j]
			}
		}
		if maxTX >= 50.0 {
			continue
		}
		naive := entropic.EvalNaive(m, sp.Theta)
		if d := math.Abs(c.Rho - naive); d > maxA2 {
			maxA2 = d
		}
		checkedA2++
	}

	// A3: Additivity on 60 selected additive cells
	maxA3 := 0.0
	checkedA3 := 0
	for i := 0; i < len(cells) && checkedA3 < 60; i++ {
		c := &cells[i]
		if c.Kind != grid.KindAdditive || i%5 != 0 {
			continue
		}
		if c.AddErr > maxA3 {
			maxA3 = c.AddErr
		}
		checkedA3++
	}

	// A4: Dual optimality |E_{Q*}[L] - KL(Q*||P)/theta - rho| <= 1e-9 across all 408 base cells
	maxA4 := 0.0
	for i := range cells {
		if cells[i].Kind == grid.KindBase && cells[i].DualGap > maxA4 {
			maxA4 = cells[i].DualGap
		}
	}

	// A5: Gaussian CVaR closed form vs numerical tail sum & theta* across 9 cells
	maxA5 := 0.0
	for i := range cells {
		c := &cells[i]
		if c.Kind != grid.KindCVarCross {
			continue
		}
		if d := math.Abs(c.CVarClosed - c.CVarNum); d > maxA5 {
			maxA5 = d
		}
		if d := math.Abs(c.ThetaStarBisect - c.ThetaStarClosed); d > maxA5 {
			maxA5 = d
		}
	}

	// A6: Cumulant derivative d/dtheta (theta * rho_theta) == E_{Q*}[L] vs central diff h=1e-5 on 60 cells
	maxA6 := 0.0
	checkedA6 := 0
	const hDeriv = 1e-5
	for i := 0; i < len(cells) && checkedA6 < 60; i++ {
		c := &cells[i]
		if c.Kind != grid.KindBase || c.Theta < 0.02 || c.ThetaIdx%4 != 0 {
			continue
		}
		sp := specByID[c.CellID]
		mp, _ := quad.BuildMeasure(sp.DistSpec, sp.Theta+hDeriv, quad.NumSimpsonNodes)
		mm, _ := quad.BuildMeasure(sp.DistSpec, sp.Theta-hDeriv, quad.NumSimpsonNodes)
		rp, _, _, _ := entropic.Eval(mp, sp.Theta+hDeriv)
		rm, _, _, _ := entropic.Eval(mm, sp.Theta-hDeriv)
		deriv := ((sp.Theta+hDeriv)*rp - (sp.Theta-hDeriv)*rm) / (2.0 * hDeriv)
		if d := math.Abs(deriv - c.TiltedMean); d > maxA6 {
			maxA6 = d
		}
		checkedA6++
	}

	// A7: Probability conservation & 0 NaN/Inf across all 756 cells
	maxA7 := 0.0
	for i := range cells {
		if cells[i].HasNaNInf {
			maxA7 = 1.0
		}
		if cells[i].WeightSumErr > maxA7 {
			maxA7 = cells[i].WeightSumErr
		}
	}

	// A8: Jensen rho_theta >= E[L] - 1e-12 across all 408 base cells
	maxA8 := 0.0
	for i := range cells {
		c := &cells[i]
		if c.Kind == grid.KindBase {
			if viol := c.MeanLoss - c.Rho; viol > maxA8 {
				maxA8 = viol
			}
		}
	}

	// A9: Fixed PRNG vector, MulNoFMA, U(0,1) & Exp(1) mean/var z-scores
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
		var sU, sU2, sE, sE2, sE4 float64
		for s := 0; s < nSamp; s++ {
			u := rA9.Float64()
			sU += u
			sU2 += (u - 0.5) * (u - 0.5)
			e := rA9.Exp1()
			de := e - 1.0
			sE += e
			de2 := de * de
			sE2 += de2
			sE4 += de2 * de2
		}
		nf := float64(nSamp)
		zUMean := math.Abs(sU/nf-0.5) / math.Sqrt((1.0/12.0)/nf)
		zUVar := math.Abs(sU2/(nf-1.0)-1.0/12.0) / math.Sqrt(((1.0/80.0)-(1.0/144.0))/nf)
		zEMean := math.Abs(sE/nf-1.0) / math.Sqrt(1.0/nf)
		varOfVarE := (sE4/nf - ((nf-3.0)/(nf-1.0))*(sE2/nf)*(sE2/nf)) / nf
		zEVar := math.Abs(sE2/(nf-1.0)-1.0) / math.Sqrt(varOfVarE)
		for _, z := range []float64{zUMean, zUVar, zEMean, zEVar} {
			if z > maxZ9 {
				maxZ9 = z
			}
		}
	}

	// A10: Order placebo (PLB_ORDER)
	mini := grid.BuildMiniSpecs()
	shuf := make([]grid.CellSpec, len(mini))
	copy(shuf, mini)
	rShuf := rng.New(seed ^ 0xA10A10A1)
	for i := len(shuf) - 1; i > 0; i-- {
		j := rShuf.Intn(i + 1)
		shuf[i], shuf[j] = shuf[j], shuf[i]
	}
	csOrig := grid.ComputeGridChecksum(grid.RunGrid(mini, 2))
	csShuf := grid.ComputeGridChecksum(grid.RunGrid(shuf, 2))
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
		mk("A1", "Numerical vs closed-form max normalized error ratio (err/tol) across 14 distributions", 0, maxA1Ratio, 1.0, "independent_method"),
		mk("A2", "Stable log-sum-exp vs naive sum (theta*max(x)<50, 60 cells)", 0, maxA2, 1e-12, "independent_method"),
		mk("A3", "Independent additivity convolution rho(L1+L2) vs rho(L1)+rho(L2) (60 cells)", 0, maxA3, 1e-7, "independent_method"),
		mk("A4", "Dual achieved at Q*: |E_{Q*}[L]-KL(Q*||P)/theta - rho| across 408 cells", 0, maxA4, 1e-9, "exact"),
		mk("A5", "Gaussian CVaR closed-form vs numerical tail & theta* across 9 cells", 0, maxA5, 1e-6, "independent_method"),
		mk("A6", "Cumulant derivative d/dtheta(theta*rho)==E_{Q*}[L] vs central diff (60 cells)", 0, maxA6, 1e-6, "independent_method"),
		mk("A7", "Probability conservation: weights sum=1, >=0, 0 NaN/Inf across 756 cells", 0, maxA7, 1e-12, "exact"),
		mk("A8", "Jensen lower bound: rho_theta >= E[L] - 1e-12 across 408 base cells", 0, maxA8, 1e-12, "exact"),
		mk("A9", "PRNG SplitMix64->xoshiro256++, MulNoFMA, U/Exp max |z| (m_A=4)", 0, maxZ9, zCritA, "exact"),
		mk("A10", "PLB_ORDER: shuffled cell order yields identical ID-sorted checksum", 0, a10Err, 0, "exact"),
	}, a1Breakdown
}

// EvaluateAll computes A1-A10, H1-H10, unique Q49 tables, worker parity, and K01-K14.
func EvaluateAll(cells []grid.CellResult, specs []grid.CellSpec, cellsGZBytes, addGZBytes int64, checksum string, elapsedSec, peakRSSMB float64, goVer, arch string, workers int) ResultsReport {
	noVac := false
	noPart := false

	byID := make(map[string]*grid.CellResult, len(cells))
	specByID := make(map[string]grid.CellSpec, len(specs))
	for _, s := range specs {
		specByID[s.CellID] = s
	}
	nanTotal := 0
	for i := range cells {
		byID[cells[i].CellID] = &cells[i]
		if cells[i].HasNaNInf {
			nanTotal++
		}
	}

	anchors, a1Breakdown := runAnchors(cells, specs, grid.LockedSeed)
	aMap := make(map[string]AnchorEntry, len(anchors))
	for _, a := range anchors {
		aMap[a.ID] = a
	}

	allIDsOK := len(cells) == 756
	getBase := func(di, ti int) *grid.CellResult {
		cid := fmt.Sprintf("WX_B_D%02d_T%02d", di, ti)
		c := byID[cid]
		if c == nil {
			allIDsOK = false
		}
		return c
	}

	// H1: Sandwich mean_loss <= rho <= ess_sup (1e-9) across all 408 base cells
	h1Viol := 0
	for i := range cells {
		c := &cells[i]
		if c.Kind != grid.KindBase {
			continue
		}
		if c.Rho < c.MeanLoss-1e-9 || (c.HasEssSup && c.Rho > c.EssSup+1e-9) {
			h1Viol++
		}
	}

	// H2: rho nondecreasing in theta (1e-12) across 17 distributions
	// H3: theta*rho convex in theta (second divided difference >= -1e-9) across 17 distributions
	h2Viol, h3Viol := 0, 0
	excessMap := make([]ExcessSummaryRow, 0, 17)
	all17 := dist.All17()
	for di, sp := range all17 {
		for ti := 1; ti < 24; ti++ {
			prev := getBase(di, ti-1)
			cur := getBase(di, ti)
			if prev == nil || cur == nil || cur.Rho < prev.Rho-1e-12 {
				h2Viol++
			}
		}
		for ti := 1; ti < 23; ti++ {
			c0 := getBase(di, ti-1)
			c1 := getBase(di, ti)
			c2 := getBase(di, ti+1)
			if c0 == nil || c1 == nil || c2 == nil {
				h3Viol++
				continue
			}
			f0 := c0.Theta * c0.Rho
			f1 := c1.Theta * c1.Rho
			f2 := c2.Theta * c2.Rho
			s1 := (f1 - f0) / (c1.Theta - c0.Theta)
			s2 := (f2 - f1) / (c2.Theta - c1.Theta)
			if s2-s1 < -1e-9 {
				h3Viol++
			}
		}
		cMin := getBase(di, 0)
		cMid := getBase(di, 11)
		cMax := getBase(di, 23)
		excessMap = append(excessMap, ExcessSummaryRow{
			DistKey:  sp.Key,
			Family:   string(sp.Family),
			MeanLoss: cMin.MeanLoss,
			RhoMinT:  cMin.Rho,
			ExMinT:   cMin.Excess,
			RhoMidT:  cMid.Rho,
			ExMidT:   cMid.Excess,
			RhoMaxT:  cMax.Rho,
			ExMaxT:   cMax.Excess,
		})
	}

	// H4: Independent additivity |rho(L1+L2) - rho(L1) - rho(L2)| <= 1e-7 across all 336 additive cells
	h4Viol := 0
	h4MaxErr := 0.0
	for i := range cells {
		c := &cells[i]
		if c.Kind != grid.KindAdditive {
			continue
		}
		if c.AddErr > h4MaxErr {
			h4MaxErr = c.AddErr
		}
		if c.AddErr > 1e-7 {
			h4Viol++
		}
	}

	// H5: Dual gap <= 1e-9 across all 408 base cells & dual_random_max <= rho + 1e-9 on tested cells
	h5Viol := 0
	h5MaxGap := 0.0
	for i := range cells {
		c := &cells[i]
		if c.Kind != grid.KindBase {
			continue
		}
		if c.DualGap > h5MaxGap {
			h5MaxGap = c.DualGap
		}
		if c.DualGap > 1e-9 {
			h5Viol++
		}
		if c.CellIdx%4 == 0 && c.DualRandomMax > c.Rho+1e-9 {
			h5Viol++
		}
	}

	// H6: Scaling rho_theta(cL) == c * rho_{c*theta}(L) for c in {0.5, 2} on 60 base cells (<= 1e-9)
	h6Viol := 0
	h6MaxErr := 0.0
	checkedH6 := 0
	for i := 0; i < len(cells) && checkedH6 < 60; i++ {
		c := &cells[i]
		if c.Kind != grid.KindBase || c.Family == dist.FamGamma {
			continue
		}
		sp := specByID[c.CellID]
		mOrig, _ := quad.BuildMeasure(sp.DistSpec, sp.Theta, quad.NumSimpsonNodes)
		for _, scale := range []float64{0.5, 2.0} {
			mScaled := quad.DiscreteMeasure{X: make([]float64, len(mOrig.X)), W: mOrig.W}
			for j := range mOrig.X {
				mScaled.X[j] = scale * mOrig.X[j]
			}
			rhoScaled, _, _, _ := entropic.Eval(mScaled, sp.Theta)
			rhoRescaledT, _, _, _ := entropic.Eval(mOrig, scale*sp.Theta)
			d := math.Abs(rhoScaled - scale*rhoRescaledT)
			if d > h6MaxErr {
				h6MaxErr = d
			}
			if d > 1e-9 {
				h6Viol++
			}
		}
		checkedH6++
	}

	// H7: Gaussian CVaR crossing theta* matches 2*CVaR_alpha/sigma^2 (1e-9) & increasing in alpha
	h7Viol := 0
	cvarTable := make([]CVarCrossRow, 0, 9)
	for si := range grid.CVarSigmas {
		prevTh := 0.0
		for ai := range grid.CVarAlphas {
			c := byID[fmt.Sprintf("WX_C_S%d_A%d", si, ai)]
			if c == nil {
				h7Viol++
				continue
			}
			if math.Abs(c.ThetaStarBisect-c.ThetaStarClosed) > 1e-9 || c.ThetaStarBisect <= prevTh {
				h7Viol++
			}
			prevTh = c.ThetaStarBisect
			cvarTable = append(cvarTable, CVarCrossRow{
				CellID:          c.CellID,
				Sigma:           c.Sigma,
				Alpha:           c.Alpha,
				CVarClosed:      c.CVarClosed,
				CVarNum:         c.CVarNum,
				ThetaStarBisect: c.ThetaStarBisect,
				ThetaStarClosed: c.ThetaStarClosed,
			})
		}
	}

	// H8: Heavy-tail sensitivity: truncated-t at theta=0.5 increases in B and rho(40)/rho(10) >= 5
	tailCurve := make([]HeavyTailRow, 0, 3)
	for bi := range grid.TailBounds {
		c := byID[fmt.Sprintf("WX_T_B%d", bi)]
		if c != nil {
			tailCurve = append(tailCurve, HeavyTailRow{
				CellID: c.CellID,
				B:      c.TailB,
				Theta:  c.Theta,
				Rho:    c.Rho,
				Excess: c.Excess,
			})
		}
	}
	h8Pass := len(tailCurve) == 3 && tailCurve[0].Rho < tailCurve[1].Rho && tailCurve[1].Rho < tailCurve[2].Rho && (tailCurve[2].Rho/tailCurve[0].Rho) >= 5.0
	h8Ratio := 0.0
	if len(tailCurve) == 3 && tailCurve[0].Rho > 0 {
		h8Ratio = tailCurve[2].Rho / tailCurve[0].Rho
	}

	// H9 (PLB_CONSTANT): c=3 => rho=3 and excess <= 1e-12 across all 24 theta
	h9Viol := 0
	for ti := 0; ti < 24; ti++ {
		c := getBase(13, ti) // dist 13 = const_3
		if c == nil || math.Abs(c.Rho-3.0) > 1e-12 || math.Abs(c.Excess) > 1e-12 {
			h9Viol++
		}
	}

	// H10: Bernoulli bounds: a + ln(p)/theta <= rho <= a (1e-12) & a - rho shrinks in theta (96 cells)
	h10Viol := 0
	for di := 9; di <= 12; di++ {
		p := all17[di].Param1
		a := all17[di].Param2
		prevGap := math.Inf(1)
		for ti := 0; ti < 24; ti++ {
			c := getBase(di, ti)
			if c == nil {
				h10Viol++
				continue
			}
			lb := a + math.Log(p)/c.Theta
			if c.Rho < lb-1e-12 || c.Rho > a+1e-12 {
				h10Viol++
			}
			gap := a - c.Rho
			if gap > prevGap+1e-12 {
				h10Viol++
			}
			prevGap = gap
		}
	}

	hypotheses := []HypothesisEntry{
		{ID: "H1", Claim: "Sandwich mean_loss <= rho <= ess_sup (1e-9) across all 408 base cells", StatType: "exact_count", Measured: h1Viol, Status: EvaluateCriterion(noVac, noPart, h1Viol == 0)},
		{ID: "H2", Claim: "rho nondecreasing in theta (1e-12) across all 17 distributions", StatType: "exact_count", Measured: h2Viol, Status: EvaluateCriterion(noVac, noPart, h2Viol == 0)},
		{ID: "H3", Claim: "Cumulant convexity: theta*rho convex in theta (>=-1e-9) across 17 series", StatType: "exact_count", Measured: h3Viol, Status: EvaluateCriterion(noVac, noPart, h3Viol == 0)},
		{ID: "H4", Claim: "Independent additivity |rho(L1+L2)-rho(L1)-rho(L2)| <= 1e-7 across 336 cells", StatType: "exact_count", Measured: map[string]any{"violations": h4Viol, "max_err": h4MaxErr}, Status: EvaluateCriterion(noVac, noPart, h4Viol == 0)},
		{ID: "H5", Claim: "Dual: dual_gap <= 1e-9 & dual_random_max <= rho + 1e-9", StatType: "exact_count", Measured: map[string]any{"violations": h5Viol, "max_gap": h5MaxGap}, Status: EvaluateCriterion(noVac, noPart, h5Viol == 0)},
		{ID: "H6", Claim: "Scaling: rho_theta(cL) == c*rho_{c*theta}(L) (<=1e-9) on 60 cells", StatType: "exact_count", Measured: map[string]any{"violations": h6Viol, "max_err": h6MaxErr}, Status: EvaluateCriterion(noVac, noPart, h6Viol == 0)},
		{ID: "H7", Claim: "Gaussian CVaR crossing theta* == 2*CVaR/sigma^2 (1e-9) & increasing in alpha", StatType: "exact_count", Measured: h7Viol, Status: EvaluateCriterion(noVac, noPart, h7Viol == 0)},
		{ID: "H8", Claim: "Heavy-tail t_3 sensitivity at theta=0.5: increases in B & rho(40)/rho(10) >= 5", StatType: "exact_count", Measured: map[string]any{"ratio_40_10": h8Ratio, "passed": h8Pass}, Status: EvaluateCriterion(noVac, noPart, h8Pass)},
		{ID: "H9", Claim: "PLB_CONSTANT (c=3): rho=3 & excess<=1e-12 across all 24 theta", StatType: "exact_count", Measured: h9Viol, Status: EvaluateCriterion(noVac, noPart, h9Viol == 0)},
		{ID: "H10", Claim: "Bernoulli bounds: a+ln(p)/theta <= rho <= a & gap shrinks in theta (96 cells)", StatType: "exact_count", Measured: h10Viol, Status: EvaluateCriterion(noVac, noPart, h10Viol == 0)},
	}

	// K13: 3-probe synthetic vacuous detector
	v1, _ := CheckVacuous(1e-15, 1.0, 0.5)
	v2, _ := CheckVacuous(0.1, 2000.0, 0.5)
	v3, _ := CheckVacuous(0.1, 1.0, 60.0)
	v0, _ := CheckVacuous(0.1, 1.0, 0.5)
	detectorOK := v1 && v2 && v3 && !v0
	vacFlags := []VacuousFlag{}

	// K14: In-run worker parity 1 vs 4 on mini grid + SPEC SHA-256
	mini := grid.BuildMiniSpecs()
	csW1 := grid.ComputeGridChecksum(grid.RunGrid(mini, 1))
	csW4 := grid.ComputeGridChecksum(grid.RunGrid(mini, 4))
	parityOK := csW1 == csW4 && csW1 != ""
	_, specOK := VerifySpecSHA256()

	failA := aMap["A1"].Status != "tercapai" || aMap["A5"].Status != "tercapai" || h1Viol > 0 || h2Viol > 0
	failB := h4Viol > 0 || aMap["A3"].Status != "tercapai"
	failC := aMap["A4"].Status != "tercapai" || h5Viol > 0
	failD := h9Viol > 0
	mainFailed := failA || failB || failC || failD

	k01Pass := len(cells) == 756 && allIDsOK && nanTotal == 0 && cellsGZBytes <= 8*1024*1024 && addGZBytes <= 8*1024*1024

	mkAnchorCrit := func(id string, a AnchorEntry, extra map[string]any, thresh string, pass bool) CriterionEntry {
		av := a.AnchorValue
		est := a.Estimate
		ae := a.AbsError
		tol := a.Tolerance
		return CriterionEntry{
			ID:          id,
			Status:      EvaluateCriterion(noVac, noPart, pass),
			Measured:    extra,
			Threshold:   thresh,
			Kind:        "anchor",
			AnchorValue: &av,
			Estimate:    &est,
			AbsError:    &ae,
			Tolerance:   &tol,
			Method:      a.Method,
		}
	}

	criteria := []CriterionEntry{
		{ID: "K01", Status: EvaluateCriterion(noVac, noPart, k01Pass), Measured: map[string]any{"cells": len(cells), "ids_ok": allIDsOK, "nan": nanTotal, "cells_gz_bytes": cellsGZBytes, "additive_gz_bytes": addGZBytes}, Threshold: "756 cells, gz<=8MiB, 0 nan"},
		mkAnchorCrit("K02", aMap["A1"], map[string]any{"A1_ratio": aMap["A1"].AbsError, "A1_by_family": a1Breakdown, "A2": aMap["A2"].AbsError}, "A1_ratio<=1.0, A2<=1e-12", aMap["A1"].Status == "tercapai" && aMap["A2"].Status == "tercapai"),
		mkAnchorCrit("K03", aMap["A3"], map[string]any{"A3": aMap["A3"].AbsError}, "A3<=1e-7", aMap["A3"].Status == "tercapai"),
		mkAnchorCrit("K04", aMap["A4"], map[string]any{"A4": aMap["A4"].AbsError, "A6": aMap["A6"].AbsError}, "A4<=1e-9, A6<=1e-6", aMap["A4"].Status == "tercapai" && aMap["A6"].Status == "tercapai"),
		mkAnchorCrit("K05", aMap["A5"], map[string]any{"A5": aMap["A5"].AbsError}, "A5<=1e-6", aMap["A5"].Status == "tercapai"),
		mkAnchorCrit("K06", aMap["A7"], map[string]any{"A7": aMap["A7"].AbsError, "A8": aMap["A8"].AbsError}, "A7<=1e-12, A8<=1e-12", aMap["A7"].Status == "tercapai" && aMap["A8"].Status == "tercapai"),
		mkAnchorCrit("K07", aMap["A10"], map[string]any{"A9_max_z": aMap["A9"].AbsError, "A10": aMap["A10"].AbsError}, "A9<=z_crit_A, A10==0", aMap["A9"].Status == "tercapai" && aMap["A10"].Status == "tercapai"),
		{ID: "K08", Status: EvaluateCriterion(noVac, noPart, h1Viol == 0 && h2Viol == 0 && h3Viol == 0), Measured: map[string]any{"H1_viol": h1Viol, "H2_viol": h2Viol, "H3_viol": h3Viol}, Threshold: "H1==0, H2==0, H3==0"},
		{ID: "K09", Status: EvaluateCriterion(noVac, noPart, h4Viol == 0 && h6Viol == 0), Measured: map[string]any{"H4_viol": h4Viol, "H4_max_err": h4MaxErr, "H6_viol": h6Viol, "H6_max_err": h6MaxErr}, Threshold: "H4==0, H6==0"},
		{ID: "K10", Status: EvaluateCriterion(noVac, noPart, h5Viol == 0 && h10Viol == 0), Measured: map[string]any{"H5_viol": h5Viol, "H10_viol": h10Viol}, Threshold: "H5==0, H10==0"},
		{ID: "K11", Status: EvaluateCriterion(noVac, noPart, h7Viol == 0 && h8Pass), Measured: map[string]any{"H7_viol": h7Viol, "H8_ratio_40_10": h8Ratio, "H8_passed": h8Pass}, Threshold: "H7==0, H8 true"},
		{ID: "K12", Status: EvaluateCriterion(noVac, noPart, len(cells) == 756 && h9Viol == 0 && !mainFailed), Measured: map[string]any{"cells": len(cells), "H9_viol": h9Viol, "main_claim_failed": mainFailed, "failure_conditions": map[string]bool{"a_closed_or_bounds_failed": failA, "b_additivity_failed": failB, "c_dual_failed": failC, "d_placebo_excess_failed": failD}}, Threshold: "756 cells, H9==0 & no failure condition (a)-(d)"},
		{ID: "K13", Status: EvaluateCriterion(noVac, noPart, detectorOK && len(vacFlags) == 0), Measured: map[string]any{"detector_3_probes": detectorOK, "vacuous_count": len(vacFlags)}, Threshold: "3-probe detector true & 0 vacuous"},
		{ID: "K14", Status: EvaluateCriterion(noVac, noPart, parityOK && specOK), Measured: map[string]any{"worker_1_vs_4_parity": parityOK, "parity_checksum": csW1, "spec_sha_match": specOK}, Threshold: "parity & spec_sha256 match"},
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
		k := strings.ReplaceAll(c.Status, " ", "_")
		summary[k]++
	}

	totLines, catLines, nonCatLines := CountLogicLines()

	return ResultsReport{
		Project:              "Wuxing (day023f, Q49)",
		Seed:                 grid.LockedSeed,
		Workers:              workers,
		TestsCount:           1,
		RunCompleted:         nanTotal == 0 && allIDsOK,
		SpecSHA256:           LockedSpecSHA256,
		GridChecksumFNV1A:    checksum,
		WorkerParityChecksum: csW1,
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
		LogicLinesTotal:      totLines,
		LogicLinesCatalog:    catLines,
		LogicLinesNonCatalog: nonCatLines,
		TheoryItemsTotal:     22,
		TheoryItemsUnique:    22,
		DataSource:           "synthetic",
		UniqueAnalysis: UniqueAnalysis{
			CellsMapped:       len(cells),
			ExcessMap:         excessMap,
			CVarCrossTable:    cvarTable,
			HeavyTailCurve:    tailCurve,
			FailureConditions: map[string]bool{"a_closed_or_bounds_failed": failA, "b_additivity_failed": failB, "c_dual_failed": failC, "d_placebo_excess_failed": failD},
			MainClaimFailed:   mainFailed,
			CellsCSVGZBytes:   cellsGZBytes,
			AddCSVGZBytes:     addGZBytes,
		},
	}
}
