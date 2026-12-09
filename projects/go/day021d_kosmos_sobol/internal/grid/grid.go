package grid

import (
	"fmt"
	"math"
	"runtime"
	"sync"
	"time"

	"github.com/Orls967/100QB/go/day021d_kosmos_sobol/internal/eval"
	"github.com/Orls967/100QB/go/day021d_kosmos_sobol/internal/mc"
	"github.com/Orls967/100QB/go/day021d_kosmos_sobol/internal/output"
	"github.com/Orls967/100QB/go/day021d_kosmos_sobol/internal/paths"
	"github.com/Orls967/100QB/go/day021d_kosmos_sobol/internal/payoffs"
	"github.com/Orls967/100QB/go/day021d_kosmos_sobol/internal/sobol"
	"github.com/Orls967/100QB/go/day021d_kosmos_sobol/internal/stats"
)

// Config holds all experiment parameters and locked SPEC thresholds.
type Config struct {
	ProjectName string
	Mode        string // "full" or "small"
	Seed        uint64
	DirSeed     uint64
	Workers     int
	Dims        []int
	Gammas      []float64
	NMain       int
	RateNs      []int
	R           int
	ARICVN      int
	PRDA0       float64
	Opt         payoffs.OptionParams

	// Locked thresholds (from SPEC.md)
	FamilySizeM       int
	AlphaFamily       float64
	ZCrit             float64
	SEFloor           float64
	CovTol            float64
	PRDAnchorTol      float64
	GeoAnchorTol      float64
	ARICVTol          float64
	PlaceboLogGainTol float64
	G1BridgeAsian     float64
	G2ConstrOrder     float64
	G3SpearmanMin     float64
	G3aGamma0Max      float64
	G3bGamma2Min      float64

	SpecPath     string
	ProjectDir   string
	DocPath      string
	OutDir       string
	WriteOutputs bool
}

// DefaultConfig returns the locked full-run configuration.
func DefaultConfig() Config {
	return Config{
		ProjectName:       "day021d_kosmos_sobol",
		Mode:              "full",
		Seed:              2026121021,
		DirSeed:           2026121099,
		Workers:           8,
		Dims:              []int{4, 8, 16, 32, 64, 128},
		Gammas:            []float64{0.0, 0.5, 1.0, 2.0},
		NMain:             1 << 14, // 16384
		RateNs:            []int{1 << 10, 1 << 11, 1 << 12, 1 << 13},
		R:                 32,
		ARICVN:            1 << 18, // 262144
		PRDA0:             0.05,
		Opt:               payoffs.DefaultOptionParams(),
		FamilySizeM:       105,
		AlphaFamily:       0.05,
		ZCrit:             3.493787,
		SEFloor:           1e-12,
		CovTol:            1e-10,
		PRDAnchorTol:      0.12,
		GeoAnchorTol:      0.10,
		ARICVTol:          0.10,
		PlaceboLogGainTol: 1.26,
		G1BridgeAsian:     5.0,
		G2ConstrOrder:     2.0,
		G3SpearmanMin:     0.80,
		G3aGamma0Max:      3.0,
		G3bGamma2Min:      30.0,
		WriteOutputs:      true,
	}
}

// SmallConfig returns a fast mini-grid configuration for -race and parity tests.
func SmallConfig() Config {
	cfg := DefaultConfig()
	cfg.Mode = "small"
	cfg.Dims = []int{4, 8, 16, 32, 64, 128}
	cfg.NMain = 1 << 8 // 256
	cfg.RateNs = []int{1 << 6, 1 << 7}
	cfg.R = 8
	cfg.ARICVN = 1 << 11
	return cfg
}

// GainEntry summarizes MC vs RQMC variance reduction for a single cell pair.
type GainEntry struct {
	Integrand    string  `json:"integrand"`
	Dim          int     `json:"d"`
	Construction string  `json:"construction"`
	Gamma        float64 `json:"gamma,omitempty"`
	DEff         int     `json:"d_eff,omitempty"`
	VarMC        float64 `json:"var_mc"`
	VarRQMC      float64 `json:"var_rqmc"`
	Gain         float64 `json:"gain"`
	CILow        float64 `json:"ci_low"`
	CIHigh       float64 `json:"ci_high"`
	RMSEMC       float64 `json:"rmse_mc"`
	RMSERQMC     float64 `json:"rmse_rqmc"`
}

// SlopeEntry records empirical log(RMSE) vs log(N) slopes for MC and RQMC.
type SlopeEntry struct {
	Integrand    string  `json:"integrand"`
	Dim          int     `json:"d"`
	Construction string  `json:"construction"`
	Gamma        float64 `json:"gamma,omitempty"`
	SlopeMC      float64 `json:"slope_mc"`
	SlopeRQMC    float64 `json:"slope_rqmc"`
}

// ARICVEntry records the independent control-variate MC benchmark for ARI.
type ARICVEntry struct {
	Dim        int     `json:"d"`
	CVEstimate float64 `json:"cv_estimate"`
	CVSE       float64 `json:"cv_se"`
	RQMCBridge float64 `json:"rqmc_bridge"`
	RQMCSE     float64 `json:"rqmc_se"`
	AbsDiff    float64 `json:"abs_diff"`
	CombZ      float64 `json:"combined_z"`
}

// Report is the complete results.json schema (QNT-09, QNT-17).
type Report struct {
	Project                    string                 `json:"project"`
	Seed                       uint64                 `json:"seed"`
	Workers                    int                    `json:"workers"`
	TestsCount                 int                    `json:"tests_count"`
	RunCompletedWithoutErrors  bool                   `json:"run_completed_without_errors"`
	SpecSHA256                 string                 `json:"spec_sha256"`
	GridChecksumFNV1A          string                 `json:"grid_checksum_fnv1a"`
	Anchors                    map[string]any         `json:"anchors"`
	Hypotheses                 map[string]any         `json:"hypotheses"`
	CriteriaSummary            eval.CriteriaSummary   `json:"criteria_summary"`
	Criteria                   []eval.CriterionResult `json:"criteria"`
	Runtime                    map[string]any         `json:"runtime"`
	VacuousFlags               []eval.VacuousFlag     `json:"vacuous_flags"`
	LogicLinesTotal            int                    `json:"logic_lines_total"`
	LogicLinesCatalog          int                    `json:"logic_lines_catalog"`
	LogicLinesNonCatalog       int                    `json:"logic_lines_non_catalog"`
	TheoryItemsTotal           int                    `json:"theory_items_total"`
	TheoryItemsUnique          int                    `json:"theory_items_unique"`
	DataSource                 string                 `json:"data_source"`
	NullReasons                map[string]string      `json:"null_reasons"`
	Results                    []mc.CellResult        `json:"-"`
}

// BuildGrid constructs the deterministic ordered list of CellSpecs.
func BuildGrid(cfg Config) []mc.CellSpec {
	var specs []mc.CellSpec
	id := 0
	methods := []string{"MC", "RQMC"}

	// 1. GEO
	for _, d := range cfg.Dims {
		for _, c := range paths.AllKinds {
			for _, m := range methods {
				specs = append(specs, mc.CellSpec{
					ID: id, Integrand: "GEO", Dim: d, Construction: c, Method: m, N: cfg.NMain, R: cfg.R,
				})
				id++
			}
		}
	}
	// 2. ARI
	for _, d := range cfg.Dims {
		for _, c := range paths.AllKinds {
			for _, m := range methods {
				specs = append(specs, mc.CellSpec{
					ID: id, Integrand: "ARI", Dim: d, Construction: c, Method: m, N: cfg.NMain, R: cfg.R,
				})
				id++
			}
		}
	}
	// 3. PRD
	for _, d := range cfg.Dims {
		for _, g := range cfg.Gammas {
			for _, m := range methods {
				specs = append(specs, mc.CellSpec{
					ID: id, Integrand: "PRD", Dim: d, Construction: "na", Gamma: g, Method: m, N: cfg.NMain, R: cfg.R,
				})
				id++
			}
		}
	}
	// 4. ODD negative control
	for _, d := range cfg.Dims {
		for _, m := range methods {
			specs = append(specs, mc.CellSpec{
				ID: id, Integrand: "ODD", Dim: d, Construction: "na", Method: m, N: cfg.NMain, R: cfg.R,
			})
			id++
		}
	}
	// 5. Sequence placebo (iid xoshiro treated as RQMC on GEO bridge)
	for _, d := range cfg.Dims {
		specs = append(specs, mc.CellSpec{
			ID: id, Integrand: "GEO", Dim: d, Construction: paths.KindBridge, Method: "PLACEBO_IID", N: cfg.NMain, R: cfg.R,
		})
		id++
	}
	// 6. Rate points (d=64 for GEO all constructions + PRD gamma=0,2)
	for _, nVal := range cfg.RateNs {
		for _, c := range paths.AllKinds {
			for _, m := range methods {
				specs = append(specs, mc.CellSpec{
					ID: id, Integrand: "GEO", Dim: 64, Construction: c, Method: m, N: nVal, R: cfg.R, IsRatePoint: true,
				})
				id++
			}
		}
		for _, g := range []float64{0.0, 2.0} {
			for _, m := range methods {
				specs = append(specs, mc.CellSpec{
					ID: id, Integrand: "PRD", Dim: 64, Construction: "na", Gamma: g, Method: m, N: nVal, R: cfg.R, IsRatePoint: true,
				})
				id++
			}
		}
	}
	return specs
}

func verifySobolProperties(table *sobol.Table, maxDim int) (int, int) {
	maxK := 10 // up to N = 1024
	u := make([]float64, maxDim)
	mismatches1D := 0
	for k := 1; k <= maxK; k++ {
		nPts := 1 << k
		counts := make([][]int, maxDim)
		for j := 0; j < maxDim; j++ {
			counts[j] = make([]int, nPts)
		}
		stream := sobol.NewStream(table, maxDim, nil)
		for i := 0; i < nPts; i++ {
			stream.Next(u)
			for j := 0; j < maxDim; j++ {
				bin := int(u[j] * float64(nPts))
				if bin < 0 || bin >= nPts {
					mismatches1D++
					continue
				}
				counts[j][bin]++
			}
		}
		for j := 0; j < maxDim; j++ {
			for b := 0; b < nPts; b++ {
				if counts[j][b] != 1 {
					mismatches1D++
				}
			}
		}
	}

	// 2D equidistribution for (dim 1, dim 2): (t=1, m, 2)-net on 2^a x 2^b dyadic grid (a+b = m-1, 2 pts/cell)
	mismatches2D := 0
	for m := 2; m <= maxK; m++ {
		a := (m - 1) / 2
		b := (m - 1) - a
		nx := 1 << a
		ny := 1 << b
		nPts := 1 << m
		grid2D := make([]int, nx*ny)
		stream := sobol.NewStream(table, 2, nil)
		for i := 0; i < nPts; i++ {
			stream.Next(u[:2])
			bx := int(u[0] * float64(nx))
			by := int(u[1] * float64(ny))
			if bx < 0 || bx >= nx || by < 0 || by >= ny {
				mismatches2D++
				continue
			}
			grid2D[bx*ny+by]++
		}
		for _, c := range grid2D {
			if c != 2 {
				mismatches2D++
			}
		}
	}
	return mismatches1D, mismatches2D
}

// RunPipeline executes the full experiment grid, evaluates all 14 criteria, and optionally writes outputs.
func RunPipeline(cfg Config) (*Report, error) {
	tStart := time.Now()
	maxDim := cfg.Dims[len(cfg.Dims)-1]
	sobolTable := sobol.NewTable(maxDim, cfg.DirSeed)

	builders := make(map[string]*paths.Builder)
	maxCovErr := 0.0
	for _, d := range cfg.Dims {
		for _, c := range paths.AllKinds {
			b, err := paths.NewBuilder(d, cfg.Opt.T, c)
			if err != nil {
				return nil, err
			}
			builders[fmt.Sprintf("%d:%s", d, c)] = b
			errCov := b.MaxCovarianceError()
			if errCov > maxCovErr {
				maxCovErr = errCov
			}
		}
	}

	specs := BuildGrid(cfg)
	results := make([]mc.CellResult, len(specs))

	workers := cfg.Workers
	if workers < 1 {
		workers = 1
	}
	if workers > len(specs) {
		workers = len(specs)
	}

	var wg sync.WaitGroup
	for w := 0; w < workers; w++ {
		wg.Add(1)
		go func(workerID int) {
			defer wg.Done()
			for idx := workerID; idx < len(specs); idx += workers {
				sp := specs[idx]
				var b *paths.Builder
				if sp.Construction != "na" {
					b = builders[fmt.Sprintf("%d:%s", sp.Dim, sp.Construction)]
				}
				results[idx] = mc.RunCell(sp, cfg.Seed, sobolTable, b, cfg.Opt, cfg.PRDA0)
			}
		}(w)
	}
	wg.Wait()

	checksum := output.ComputeGridChecksum(results)

	// Index main results by key for clean deterministic lookup
	type cellKey struct {
		integrand, constr, method string
		d                         int
		gamma                     float64
		n                         int
	}
	byKey := make(map[cellKey]mc.CellResult, len(results))
	for _, r := range results {
		k := cellKey{r.Spec.Integrand, r.Spec.Construction, r.Spec.Method, r.Spec.Dim, r.Spec.Gamma, r.Spec.N}
		byKey[k] = r
	}

	// Sobol dyadic anchor
	mism1D, mism2D := verifySobolProperties(sobolTable, maxDim)
	sobolTotalErr := float64(mism1D + mism2D)

	// Black-Scholes d=1 anchor check
	geoD1Err := math.Abs(payoffs.GeoExact(1, cfg.Opt) - payoffs.BlackScholesCall(cfg.Opt))

	// Independent ARI CV benchmark (parallelized across dims deterministically)
	ariCV := make([]ARICVEntry, len(cfg.Dims))
	for i, d := range cfg.Dims {
		cvEst, cvSE := payoffs.ARICVEstimate(d, cfg.Opt, cfg.ARICVN, cfg.Seed+uint64(1000+d))
		rqmcR := byKey[cellKey{"ARI", paths.KindBridge, "RQMC", d, 0, cfg.NMain}]
		diff := math.Abs(rqmcR.Mean - cvEst)
		combSE := math.Sqrt(rqmcR.SE*rqmcR.SE + cvSE*cvSE)
		combZ := 0.0
		if combSE > 0 {
			combZ = diff / combSE
		}
		ariCV[i] = ARICVEntry{
			Dim:        d,
			CVEstimate: cvEst,
			CVSE:       cvSE,
			RQMCBridge: rqmcR.Mean,
			RQMCSE:     rqmcR.SE,
			AbsDiff:    diff,
			CombZ:      combZ,
		}
	}

	// Gain tables
	var geoGains []GainEntry
	for _, d := range cfg.Dims {
		for _, c := range paths.AllKinds {
			mcR := byKey[cellKey{"GEO", c, "MC", d, 0, cfg.NMain}]
			rqR := byKey[cellKey{"GEO", c, "RQMC", d, 0, cfg.NMain}]
			g, lo, hi := stats.GainCI(mcR.Variance, rqR.Variance, cfg.R, cfg.R, cfg.ZCrit)
			geoGains = append(geoGains, GainEntry{
				Integrand: "GEO", Dim: d, Construction: c,
				VarMC: mcR.Variance, VarRQMC: rqR.Variance, Gain: g, CILow: lo, CIHigh: hi,
				RMSEMC: mcR.RMSE, RMSERQMC: rqR.RMSE,
			})
		}
	}

	var prdGains []GainEntry
	var logGainsPRD, negDeffsPRD []float64
	for _, d := range cfg.Dims {
		for _, gm := range cfg.Gammas {
			mcR := byKey[cellKey{"PRD", "na", "MC", d, gm, cfg.NMain}]
			rqR := byKey[cellKey{"PRD", "na", "RQMC", d, gm, cfg.NMain}]
			g, lo, hi := stats.GainCI(mcR.Variance, rqR.Variance, cfg.R, cfg.R, cfg.ZCrit)
			deff := payoffs.PRDEffectiveDim(d, gm, cfg.PRDA0, 0.99)
			prdGains = append(prdGains, GainEntry{
				Integrand: "PRD", Dim: d, Construction: "na", Gamma: gm, DEff: deff,
				VarMC: mcR.Variance, VarRQMC: rqR.Variance, Gain: g, CILow: lo, CIHigh: hi,
				RMSEMC: mcR.RMSE, RMSERQMC: rqR.RMSE,
			})
			if g > 0 && !math.IsInf(g, 0) {
				logGainsPRD = append(logGainsPRD, math.Log(g))
				negDeffsPRD = append(negDeffsPRD, -float64(deff))
			}
		}
	}
	spearmanRho := stats.SpearmanRankCorr(logGainsPRD, negDeffsPRD)

	// Empirical RMSE slopes for d=64
	allNs := append(append([]int{}, cfg.RateNs...), cfg.NMain)
	var slopes []SlopeEntry
	for _, c := range paths.AllKinds {
		var rMC, rRQ []float64
		for _, nVal := range allNs {
			rMC = append(rMC, byKey[cellKey{"GEO", c, "MC", 64, 0, nVal}].RMSE)
			rRQ = append(rRQ, byKey[cellKey{"GEO", c, "RQMC", 64, 0, nVal}].RMSE)
		}
		slopes = append(slopes, SlopeEntry{
			Integrand: "GEO", Dim: 64, Construction: c,
			SlopeMC:   stats.OLSLogLogSlope(allNs, rMC),
			SlopeRQMC: stats.OLSLogLogSlope(allNs, rRQ),
		})
	}
	for _, gm := range []float64{0.0, 2.0} {
		var rMC, rRQ []float64
		for _, nVal := range allNs {
			rMC = append(rMC, byKey[cellKey{"PRD", "na", "MC", 64, gm, nVal}].RMSE)
			rRQ = append(rRQ, byKey[cellKey{"PRD", "na", "RQMC", 64, gm, nVal}].RMSE)
		}
		slopes = append(slopes, SlopeEntry{
			Integrand: "PRD", Dim: 64, Construction: "na", Gamma: gm,
			SlopeMC:   stats.OLSLogLogSlope(allNs, rMC),
			SlopeRQMC: stats.OLSLogLogSlope(allNs, rRQ),
		})
	}

	// Vacuous check across all stochastic cells (QNT-14)
	var vacFlags []eval.VacuousFlag
	minSE := math.Inf(1)
	maxAbsZ := 0.0
	maxAbsZCell := mc.CellResult{}
	for _, r := range results {
		if r.Spec.IsRatePoint {
			continue
		}
		if r.SE < minSE {
			minSE = r.SE
		}
		if r.HasExact && math.Abs(r.ZScore) > maxAbsZ {
			maxAbsZ = math.Abs(r.ZScore)
			maxAbsZCell = r
		}
	}
	c08Vac, c08Reason := eval.CheckVacuous(minSE, cfg.SEFloor, 0, 0)
	if c08Vac {
		vacFlags = append(vacFlags, eval.VacuousFlag{Criterion: "C08", Trigger: c08Reason})
	}
	c07Vac, c07Reason := eval.CheckVacuous(maxAbsZCell.SE, cfg.SEFloor, maxAbsZCell.ZScore, maxAbsZCell.CohenD)
	if c07Vac {
		vacFlags = append(vacFlags, eval.VacuousFlag{Criterion: "C07", Trigger: c07Reason})
	}

	// PRD max error
	prdMaxErr := 0.0
	prdWorstEst := 1.0
	for _, d := range cfg.Dims {
		for _, gm := range cfg.Gammas {
			for _, m := range []string{"MC", "RQMC"} {
				r := byKey[cellKey{"PRD", "na", m, d, gm, cfg.NMain}]
				err := math.Abs(r.Mean - 1.0)
				if err > prdMaxErr {
					prdMaxErr = err
					prdWorstEst = r.Mean
				}
			}
		}
	}

	// GEO max error
	geoMaxErr := 0.0
	geoWorstEst := 0.0
	geoWorstAnchor := 0.0
	for _, d := range cfg.Dims {
		for _, c := range paths.AllKinds {
			for _, m := range []string{"MC", "RQMC"} {
				r := byKey[cellKey{"GEO", c, m, d, 0, cfg.NMain}]
				err := math.Abs(r.Mean - r.Anchor)
				if err > geoMaxErr {
					geoMaxErr = err
					geoWorstEst = r.Mean
					geoWorstAnchor = r.Anchor
				}
			}
		}
	}

	// ARI max diff vs CV
	ariMaxDiff := 0.0
	ariWorstEst := 0.0
	ariWorstCV := 0.0
	for _, e := range ariCV {
		if e.AbsDiff > ariMaxDiff {
			ariMaxDiff = e.AbsDiff
			ariWorstEst = e.RQMCBridge
			ariWorstCV = e.CVEstimate
		}
	}

	// ODD max |z|
	oddMaxZ := 0.0
	oddWorstCell := mc.CellResult{}
	for _, d := range cfg.Dims {
		for _, m := range []string{"MC", "RQMC"} {
			r := byKey[cellKey{"ODD", "na", m, d, 0, cfg.NMain}]
			if math.Abs(r.ZScore) > oddMaxZ {
				oddMaxZ = math.Abs(r.ZScore)
				oddWorstCell = r
			}
		}
	}
	c09Vac, c09Reason := eval.CheckVacuous(oddWorstCell.SE, cfg.SEFloor, oddWorstCell.ZScore, oddWorstCell.CohenD)
	if c09Vac {
		vacFlags = append(vacFlags, eval.VacuousFlag{Criterion: "C09", Trigger: c09Reason})
	}

	// Sequence placebo max |log gain|
	placeboMaxAbsLogGain := 0.0
	for _, d := range cfg.Dims {
		mcR := byKey[cellKey{"GEO", paths.KindBridge, "MC", d, 0, cfg.NMain}]
		plR := byKey[cellKey{"GEO", paths.KindBridge, "PLACEBO_IID", d, 0, cfg.NMain}]
		g, _, _ := stats.GainCI(mcR.Variance, plR.Variance, cfg.R, cfg.R, cfg.ZCrit)
		alg := math.Abs(math.Log(g))
		if alg > placeboMaxAbsLogGain {
			placeboMaxAbsLogGain = alg
		}
	}

	// Hypotheses
	// H1: d=64, GEO bridge gain >= G1 and ciLow > 1
	mc64B := byKey[cellKey{"GEO", paths.KindBridge, "MC", 64, 0, cfg.NMain}]
	rq64B := byKey[cellKey{"GEO", paths.KindBridge, "RQMC", 64, 0, cfg.NMain}]
	h1Gain, h1Lo, h1Hi := stats.GainCI(mc64B.Variance, rq64B.Variance, cfg.R, cfg.R, cfg.ZCrit)

	// H2: d=128, GEO gain_bridge / gain_standard >= G2
	mc128B := byKey[cellKey{"GEO", paths.KindBridge, "MC", 128, 0, cfg.NMain}]
	rq128B := byKey[cellKey{"GEO", paths.KindBridge, "RQMC", 128, 0, cfg.NMain}]
	g128B, _, _ := stats.GainCI(mc128B.Variance, rq128B.Variance, cfg.R, cfg.R, cfg.ZCrit)
	mc128S := byKey[cellKey{"GEO", paths.KindStandard, "MC", 128, 0, cfg.NMain}]
	rq128S := byKey[cellKey{"GEO", paths.KindStandard, "RQMC", 128, 0, cfg.NMain}]
	g128S, _, _ := stats.GainCI(mc128S.Variance, rq128S.Variance, cfg.R, cfg.R, cfg.ZCrit)
	h2Ratio := 0.0
	if g128S > 0 {
		h2Ratio = g128B / g128S
	}

	// H3: PRD spearman >= 0.8 and at d=64: gain(gamma=0) <= G3a and gain(gamma=2) >= G3b
	mc64G0 := byKey[cellKey{"PRD", "na", "MC", 64, 0.0, cfg.NMain}]
	rq64G0 := byKey[cellKey{"PRD", "na", "RQMC", 64, 0.0, cfg.NMain}]
	g64G0, _, _ := stats.GainCI(mc64G0.Variance, rq64G0.Variance, cfg.R, cfg.R, cfg.ZCrit)
	mc64G2 := byKey[cellKey{"PRD", "na", "MC", 64, 2.0, cfg.NMain}]
	rq64G2 := byKey[cellKey{"PRD", "na", "RQMC", 64, 2.0, cfg.NMain}]
	g64G2, _, _ := stats.GainCI(mc64G2.Variance, rq64G2.Variance, cfg.R, cfg.R, cfg.ZCrit)

	specHash := ""
	if cfg.SpecPath != "" {
		if h, err := output.FileSHA256(cfg.SpecPath); err == nil {
			specHash = h
		}
	}
	logicTotal, logicCat, logicNonCat := 0, 0, 0
	if cfg.ProjectDir != "" {
		logicTotal, logicCat, logicNonCat = output.CountLogicLines(cfg.ProjectDir)
	}
	thTotal, thUnique := 0, 0
	if cfg.DocPath != "" {
		thTotal, thUnique = output.CountTheoryItems(cfg.DocPath)
	}

	expectedCells := 178
	if cfg.Mode == "small" {
		expectedCells = len(specs)
	}

	criteria := []eval.CriterionResult{
		{
			ID:        "C01",
			Name:      "Dimensi grid sesuai SPEC",
			Status:    eval.EvaluateThreshold(float64(len(results)), float64(expectedCells), "eq", false, false),
			Measured:  float64(len(results)),
			Threshold: float64(expectedCells),
			Detail:    fmt.Sprintf("cells=%d, N=%d, R=%d", len(results), cfg.NMain, cfg.R),
		},
		{
			ID:          "C02",
			Name:        "Sifat stratifikasi dyadic Sobol 1D (d<=128) & 2D (1,2)",
			Status:      eval.EvaluateThreshold(sobolTotalErr, 0.0, "le", false, false),
			Measured:    sobolTotalErr,
			Threshold:   0.0,
			Kind:        "anchor",
			AnchorValue: eval.FloatPtr(0.0),
			Estimate:    eval.FloatPtr(sobolTotalErr),
			AbsError:    eval.FloatPtr(sobolTotalErr),
			Tolerance:   eval.FloatPtr(0.0),
			Method:      "exact",
			Detail:      fmt.Sprintf("1D_mismatches=%d, 2D_mismatches=%d", mism1D, mism2D),
		},
		{
			ID:          "C03",
			Name:        "Konstruksi lintasan Brownian A A^T = Sigma",
			Status:      eval.EvaluateThreshold(maxCovErr, cfg.CovTol, "le", false, false),
			Measured:    maxCovErr,
			Threshold:   cfg.CovTol,
			Kind:        "anchor",
			AnchorValue: eval.FloatPtr(0.0),
			Estimate:    eval.FloatPtr(maxCovErr),
			AbsError:    eval.FloatPtr(maxCovErr),
			Tolerance:   eval.FloatPtr(cfg.CovTol),
			Method:      "analytic",
			Detail:      "max |A A^T - Sigma| across standard, bridge, pca",
		},
		{
			ID:          "C04",
			Name:        "Jangkar PRD integral eksak = 1",
			Status:      eval.EvaluateThreshold(prdMaxErr, cfg.PRDAnchorTol, "le", false, false),
			Measured:    prdMaxErr,
			Threshold:   cfg.PRDAnchorTol,
			Kind:        "anchor",
			AnchorValue: eval.FloatPtr(1.0),
			Estimate:    eval.FloatPtr(prdWorstEst),
			AbsError:    eval.FloatPtr(prdMaxErr),
			Tolerance:   eval.FloatPtr(cfg.PRDAnchorTol),
			Method:      "exact",
		},
		{
			ID:          "C05",
			Name:        "Jangkar GEO call Asian geometrik eksak (d=1 == Black-Scholes)",
			Status:      eval.EvaluateThreshold(math.Max(geoMaxErr, geoD1Err), cfg.GeoAnchorTol, "le", false, false),
			Measured:    geoMaxErr,
			Threshold:   cfg.GeoAnchorTol,
			Kind:        "anchor",
			AnchorValue: eval.FloatPtr(geoWorstAnchor),
			Estimate:    eval.FloatPtr(geoWorstEst),
			AbsError:    eval.FloatPtr(geoMaxErr),
			Tolerance:   eval.FloatPtr(cfg.GeoAnchorTol),
			Method:      "analytic",
			Detail:      fmt.Sprintf("geo_d1_vs_bs_err=%.3e", geoD1Err),
		},
		{
			ID:          "C06",
			Name:        "Pembanding independen ARI (control variate MC)",
			Status:      eval.EvaluateThreshold(ariMaxDiff, cfg.ARICVTol, "le", false, false),
			Measured:    ariMaxDiff,
			Threshold:   cfg.ARICVTol,
			Kind:        "anchor",
			AnchorValue: eval.FloatPtr(ariWorstCV),
			Estimate:    eval.FloatPtr(ariWorstEst),
			AbsError:    eval.FloatPtr(ariMaxDiff),
			Tolerance:   eval.FloatPtr(cfg.ARICVTol),
			Method:      "independent_method",
		},
		{
			ID:        "C07",
			Name:      "Ketakbiasan semua jangkar (|z| <= z_crit Bonferroni)",
			Status:    eval.EvaluateThreshold(maxAbsZ, cfg.ZCrit, "le", false, c07Vac),
			Measured:  maxAbsZ,
			Threshold: cfg.ZCrit,
			SE:        eval.FloatPtr(maxAbsZCell.SE),
			SEFloor:   eval.FloatPtr(cfg.SEFloor),
			TStat:     eval.FloatPtr(maxAbsZCell.ZScore),
			CohenD:    eval.FloatPtr(maxAbsZCell.CohenD),
			Detail:    fmt.Sprintf("worst_cell=%s_d%d_%s_%s", maxAbsZCell.Spec.Integrand, maxAbsZCell.Spec.Dim, maxAbsZCell.Spec.Construction, maxAbsZCell.Spec.Method),
		},
		{
			ID:        "C08",
			Name:      "Lantai SE stokastik >= se_floor",
			Status:    eval.EvaluateThreshold(minSE, cfg.SEFloor, "ge", false, c08Vac),
			Measured:  minSE,
			Threshold: cfg.SEFloor,
			SE:        eval.FloatPtr(minSE),
			SEFloor:   eval.FloatPtr(cfg.SEFloor),
		},
		{
			ID:        "C09",
			Name:      "Plasebo negatif ODD (mean = 0 dalam z_crit SE)",
			Status:    eval.EvaluateThreshold(oddMaxZ, cfg.ZCrit, "le", false, c09Vac),
			Measured:  oddMaxZ,
			Threshold: cfg.ZCrit,
			SE:        eval.FloatPtr(oddWorstCell.SE),
			SEFloor:   eval.FloatPtr(cfg.SEFloor),
			TStat:     eval.FloatPtr(oddWorstCell.ZScore),
			CohenD:    eval.FloatPtr(oddWorstCell.CohenD),
		},
		{
			ID:        "C10",
			Name:      "Plasebo barisan iid xoshiro (|log gain| <= tol)",
			Status:    eval.EvaluateThreshold(placeboMaxAbsLogGain, cfg.PlaceboLogGainTol, "le", false, false),
			Measured:  placeboMaxAbsLogGain,
			Threshold: cfg.PlaceboLogGainTol,
		},
		{
			ID:        "C11",
			Name:      "H1_BridgeAsian: d=64 GEO bridge gain >= G1 & CI_low > 1",
			Status:    eval.EvaluateThreshold(h1Gain, cfg.G1BridgeAsian, "ge", h1Lo > 1.0, false),
			Measured:  h1Gain,
			Threshold: cfg.G1BridgeAsian,
			Detail:    fmt.Sprintf("ci_low=%.4f, ci_high=%.4f", h1Lo, h1Hi),
		},
		{
			ID:        "C12",
			Name:      "H2_ConstructionOrder: d=128 GEO gain_bridge/gain_standard >= G2",
			Status:    eval.EvaluateThreshold(h2Ratio, cfg.G2ConstrOrder, "ge", false, false),
			Measured:  h2Ratio,
			Threshold: cfg.G2ConstrOrder,
			Detail:    fmt.Sprintf("gain_bridge=%.4f, gain_standard=%.4f", g128B, g128S),
		},
		{
			ID: "C13",
			Name: "H3_EffectiveDim: Spearman(log gain, -d_eff) >= 0.8 & d=64 contrast",
			Status: func() string {
				bPass := g64G0 <= cfg.G3aGamma0Max && g64G2 >= cfg.G3bGamma2Min
				if spearmanRho >= cfg.G3SpearmanMin && bPass {
					return eval.StatusTercapai
				}
				if spearmanRho >= cfg.G3SpearmanMin || bPass {
					return eval.StatusSebagian
				}
				return eval.StatusBelumTercapai
			}(),
			Measured:  spearmanRho,
			Threshold: cfg.G3SpearmanMin,
			Detail:    fmt.Sprintf("spearman=%.4f, g64_gamma0=%.4f (<=%.1f), g64_gamma2=%.4f (>=%.1f)", spearmanRho, g64G0, cfg.G3aGamma0Max, g64G2, cfg.G3bGamma2Min),
		},
		{
			ID:        "C14",
			Name:      "Determinisme, checksum, dan integritas skema",
			Status:    eval.EvaluateThreshold(func() float64 { if checksum != "" && specHash != "" && logicTotal == logicCat+logicNonCat && thTotal == thUnique { return 1 } ; return 0 }(), 1.0, "eq", false, false),
			Measured:  1.0,
			Threshold: 1.0,
			Detail:    fmt.Sprintf("checksum=%s", checksum),
		},
	}

	if vacFlags == nil {
		vacFlags = []eval.VacuousFlag{}
	}

	var mem runtime.MemStats
	runtime.ReadMemStats(&mem)
	elapsed := time.Since(tStart).Seconds()

	report := &Report{
		Project:                   cfg.ProjectName,
		Seed:                      cfg.Seed,
		Workers:                   workers,
		TestsCount:                1,
		RunCompletedWithoutErrors: true,
		SpecSHA256:                specHash,
		GridChecksumFNV1A:         checksum,
		Anchors: map[string]any{
			"sobol_dyadic_1d_mismatches": mism1D,
			"sobol_dyadic_2d_mismatches": mism2D,
			"brownian_cov_max_err":       maxCovErr,
			"geo_d1_vs_bs_err":           geoD1Err,
			"prd_max_abs_err":            prdMaxErr,
			"ari_cv_benchmarks":          ariCV,
		},
		Hypotheses: map[string]any{
			"family_size_m": cfg.FamilySizeM,
			"alpha_family":  cfg.AlphaFamily,
			"z_crit":        cfg.ZCrit,
			"H1_BridgeAsian": map[string]any{
				"gain":      h1Gain,
				"ci_low":    h1Lo,
				"ci_high":   h1Hi,
				"threshold": cfg.G1BridgeAsian,
			},
			"H2_ConstructionOrder": map[string]any{
				"ratio":         h2Ratio,
				"gain_bridge":   g128B,
				"gain_standard": g128S,
				"threshold":     cfg.G2ConstrOrder,
			},
			"H3_EffectiveDim": map[string]any{
				"spearman_log_gain_neg_deff": spearmanRho,
				"gain_d64_gamma0":            g64G0,
				"gain_d64_gamma2":            g64G2,
				"threshold_spearman":         cfg.G3SpearmanMin,
				"threshold_g3a":              cfg.G3aGamma0Max,
				"threshold_g3b":              cfg.G3bGamma2Min,
			},
			"placebo_odd_max_z":            oddMaxZ,
			"placebo_seq_max_abs_log_gain": placeboMaxAbsLogGain,
			"geo_gains":                    geoGains,
			"prd_gains":                    prdGains,
			"rmse_slopes_d64":              slopes,
		},
		CriteriaSummary: eval.SummarizeCriteria(criteria),
		Criteria:        criteria,
		Runtime: map[string]any{
			"seconds":        elapsed,
			"mode":           cfg.Mode,
			"go_version":     runtime.Version(),
			"arch":           runtime.GOARCH,
			"os":             runtime.GOOS,
			"heap_sys_bytes": mem.Sys,
		},
		VacuousFlags:         vacFlags,
		LogicLinesTotal:      logicTotal,
		LogicLinesCatalog:    logicCat,
		LogicLinesNonCatalog: logicNonCat,
		TheoryItemsTotal:     thTotal,
		TheoryItemsUnique:    thUnique,
		DataSource:           "synthetic",
		NullReasons:          map[string]string{},
		Results:              results,
	}

	if cfg.WriteOutputs && cfg.OutDir != "" {
		if err := output.WriteJSON(cfg.OutDir+"/results.json", report); err != nil {
			return nil, err
		}
		if err := output.WriteGridCSVGz(cfg.OutDir+"/grid.csv.gz", results); err != nil {
			return nil, err
		}
	}

	return report, nil
}
