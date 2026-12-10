package grid

import (
	"fmt"
	"math"
	"runtime"
	"sync"
	"time"

	"github.com/Orls967/100QB/go/day021i_meraki_shrinkage/internal/eval"
	"github.com/Orls967/100QB/go/day021i_meraki_shrinkage/internal/ioout"
	"github.com/Orls967/100QB/go/day021i_meraki_shrinkage/internal/linalg"
	"github.com/Orls967/100QB/go/day021i_meraki_shrinkage/internal/metrics"
	"github.com/Orls967/100QB/go/day021i_meraki_shrinkage/internal/rng"
	"github.com/Orls967/100QB/go/day021i_meraki_shrinkage/internal/shrink"
)

type Config struct {
	ProjectName string
	Mode        string
	Seed        uint64
	Workers     int
	Dims        []int
	Cs          []float64
	R           int
	BetaMCReps  int

	// Locked SPEC thresholds
	MHypotheses  int
	AlphaFamily  float64
	AlphaAdj     float64
	ZCritBonf    float64
	SEFloor      float64
	TolChol      float64
	TolJacobi    float64
	TolIsoOracle float64
	MinPRIAL     float64
	MinIsoDelta  float64

	ProjectDir   string
	SpecPath     string
	DocPath      string
	OutDir       string
	WriteOutputs bool
}

func DefaultConfig() Config {
	return Config{
		ProjectName:  "day021i_meraki_shrinkage",
		Mode:         "full",
		Seed:         2026121071,
		Workers:      4,
		Dims:         []int{10, 25, 50},
		Cs:           []float64{0.1, 0.25, 0.5, 1.0, 2.0},
		R:            32,
		BetaMCReps:   1500,
		MHypotheses:  5,
		AlphaFamily:  0.05,
		AlphaAdj:     0.01,
		ZCritBonf:    2.5758293035489004,
		SEFloor:      1e-12,
		TolChol:      1e-12,
		TolJacobi:    1e-11,
		TolIsoOracle: 1e-12,
		MinPRIAL:     80.0,
		MinIsoDelta:  0.85,
		WriteOutputs: true,
	}
}

func SmallConfig() Config {
	c := DefaultConfig()
	c.Mode = "small"
	c.R = 6
	c.BetaMCReps = 200
	return c
}

type cellTask struct {
	id        int
	structure string
	p         int
	c         float64
	T         int
}

type cellResult struct {
	row            ioout.GridRow
	repDeltaLW     []float64
	repAbsDeltaErr []float64
	repFrobS       []float64
	repFrobLW      []float64
	repGMVLW       []float64
	repGMVS        []float64
	minGMVMargin   float64
	condOK         bool
	spdOK          bool
}

type Report struct {
	Project                   string                 `json:"project"`
	Seed                      uint64                 `json:"seed"`
	Workers                   int                    `json:"workers"`
	TestsCount                int                    `json:"tests_count"`
	RunCompletedWithoutErrors bool                   `json:"run_completed_without_errors"`
	SpecSHA256                string                 `json:"spec_sha256"`
	GridChecksumFNV1A         string                 `json:"grid_checksum_fnv1a"`
	Anchors                   map[string]any         `json:"anchors"`
	Hypotheses                map[string]any         `json:"hypotheses"`
	CriteriaSummary           eval.CriteriaSummary   `json:"criteria_summary"`
	Criteria                  []eval.CriterionResult `json:"criteria"`
	Runtime                   map[string]any         `json:"runtime"`
	VacuousFlags              []eval.VacuousFlag     `json:"vacuous_flags"`
	LogicLinesTotal           int                    `json:"logic_lines_total"`
	LogicLinesCatalog         int                    `json:"logic_lines_catalog"`
	LogicLinesNonCatalog      int                    `json:"logic_lines_non_catalog"`
	TheoryItemsTotal          int                    `json:"theory_items_total"`
	TheoryItemsUnique         int                    `json:"theory_items_unique"`
	DataSource                string                 `json:"data_source"`
	NullReasons               map[string]string      `json:"null_reasons"`
}

func deriveTaskRepSeed(baseSeed uint64, taskID, rep int) uint64 {
	h := baseSeed ^ (uint64(taskID+1) * 0x9e3779b97f4a7c15) ^ (uint64(rep+1) * 0xbf58476d1ce4e5b9)
	return rng.NewSplitMix64(h).Next()
}

func runCell(task cellTask, cfg Config) cellResult {
	p := task.p
	T := task.T
	sigma, _ := shrink.BuildPopulation(task.structure, p)
	L, _ := linalg.Cholesky(sigma, p)
	mu, _, _, deltaPop := shrink.ExactOracle(sigma, p, T)

	wTrue, _ := linalg.GMVWeights(sigma, p)
	gmvTrue := linalg.PortfolioVariance(wTrue, sigma, p)

	repDeltaLW := make([]float64, cfg.R)
	repDeltaSample := make([]float64, cfg.R)
	repAbsErr := make([]float64, cfg.R)
	repFrobS := make([]float64, cfg.R)
	repFrobLW := make([]float64, cfg.R)
	repFrobOr := make([]float64, cfg.R)
	repCondLW := make([]float64, cfg.R)
	repCondS := make([]float64, cfg.R)
	repGMVLW := make([]float64, cfg.R)
	repGMVS := make([]float64, cfg.R)

	minLamLW := math.Inf(1)
	minGMVMargin := math.Inf(1)
	condOK := true
	spdOK := true

	for rep := 0; rep < cfg.R; rep++ {
		gen := rng.NewXoshiro256PP(deriveTaskRepSeed(cfg.Seed, task.id, rep))
		X := shrink.GenerateGaussianSample(L, p, T, gen)
		S := shrink.SampleCovariance(X, T, p)
		dLW, mVal, _, _, sigLW := shrink.LedoitWolf(X, S, T, p)
		dSamp := shrink.SampleOracle(S, sigma, mVal, p)
		sigOr := shrink.OracleMatrix(S, mu, deltaPop, p)

		repDeltaLW[rep] = dLW
		repDeltaSample[rep] = dSamp
		repAbsErr[rep] = math.Abs(dLW - deltaPop)
		repFrobS[rep] = shrink.FrobNormSqDiff(S, sigma, p)
		repFrobLW[rep] = shrink.FrobNormSqDiff(sigLW, sigma, p)
		repFrobOr[rep] = shrink.FrobNormSqDiff(sigOr, sigma, p)

		eLW, _ := linalg.JacobiEigen(sigLW, p)
		lamMinLW := eLW[p-1]
		lamMaxLW := eLW[0]
		if lamMinLW < minLamLW {
			minLamLW = lamMinLW
		}
		if lamMinLW <= 0 {
			spdOK = false
			repCondLW[rep] = 1e18
		} else {
			repCondLW[rep] = lamMaxLW / lamMinLW
		}

		if task.c < 1.0 {
			eS, _ := linalg.JacobiEigen(S, p)
			if eS[p-1] > 1e-15 {
				cS := eS[0] / eS[p-1]
				repCondS[rep] = cS
				if repCondLW[rep] > cS+1e-9 {
					condOK = false
				}
			} else {
				repCondS[rep] = -1.0
			}
		} else {
			repCondS[rep] = -1.0
		}

		if wLW, ok := linalg.GMVWeights(sigLW, p); ok {
			vLW := linalg.PortfolioVariance(wLW, sigma, p)
			repGMVLW[rep] = vLW
			if margin := vLW - gmvTrue; margin < minGMVMargin {
				minGMVMargin = margin
			}
		} else {
			spdOK = false
			repGMVLW[rep] = -1.0
		}

		if task.c < 1.0 {
			if wS, ok := linalg.GMVWeights(S, p); ok {
				vS := linalg.PortfolioVariance(wS, sigma, p)
				repGMVS[rep] = vS
				if margin := vS - gmvTrue; margin < minGMVMargin {
					minGMVMargin = margin
				}
			} else {
				repGMVS[rep] = -1.0
			}
		} else {
			repGMVS[rep] = -1.0
		}
	}

	mDLW, _, seDLW := metrics.MeanSDSE(repDeltaLW)
	mDSamp, _, _ := metrics.MeanSDSE(repDeltaSample)
	mAbsErr, _, _ := metrics.MeanSDSE(repAbsErr)
	mFS, _, _ := metrics.MeanSDSE(repFrobS)
	mFLW, _, _ := metrics.MeanSDSE(repFrobLW)
	mFOr, _, _ := metrics.MeanSDSE(repFrobOr)
	mCondLW, _, _ := metrics.MeanSDSE(repCondLW)
	mCondS := -1.0
	if task.c < 1.0 {
		mCondS, _, _ = metrics.MeanSDSE(repCondS)
	}
	mGMVLW, _, _ := metrics.MeanSDSE(repGMVLW)
	mGMVS := -1.0
	if task.c < 1.0 {
		mGMVS, _, _ = metrics.MeanSDSE(repGMVS)
	}

	prial := 0.0
	if mFS-mFOr > 1e-18 {
		prial = 100.0 * (mFS - mFLW) / (mFS - mFOr)
	}

	return cellResult{
		row: ioout.GridRow{
			ID:              task.id,
			Structure:       task.structure,
			P:               p,
			T:               T,
			C:               task.c,
			DeltaOraclePop:  deltaPop,
			DeltaLWMean:     mDLW,
			DeltaLWSE:       seDLW,
			DeltaSampleMean: mDSamp,
			AbsDeltaErrMean: mAbsErr,
			FrobSMean:       mFS,
			FrobLWMean:      mFLW,
			FrobOracleMean:  mFOr,
			PRIAL:           prial,
			LambdaMinLW:     minLamLW,
			CondLWMean:      mCondLW,
			CondSMean:       mCondS,
			GMVOosTrue:      gmvTrue,
			GMVOosLWMean:    mGMVLW,
			GMVOosSMean:     mGMVS,
		},
		repDeltaLW:     repDeltaLW,
		repAbsDeltaErr: repAbsErr,
		repFrobS:       repFrobS,
		repFrobLW:      repFrobLW,
		repGMVLW:       repGMVLW,
		repGMVS:        repGMVS,
		minGMVMargin:   minGMVMargin,
		condOK:         condOK,
		spdOK:          spdOK,
	}
}

func buildCellTasks(cfg Config) []cellTask {
	var tasks []cellTask
	cid := 0
	for _, st := range shrink.AllStructures {
		for _, p := range cfg.Dims {
			for _, c := range cfg.Cs {
				T := int(math.Round(float64(p) / c))
				if T < 2 {
					T = 2
				}
				tasks = append(tasks, cellTask{id: cid, structure: st, p: p, c: c, T: T})
				cid++
			}
		}
	}
	return tasks
}

func dispatchCells(tasks []cellTask, cfg Config, workersReq int) ([]cellResult, []ioout.GridRow) {
	results := make([]cellResult, len(tasks))
	workers := workersReq
	if workers < 1 {
		workers = 1
	}
	if workers > len(tasks) {
		workers = len(tasks)
	}
	var wg sync.WaitGroup
	for w := 0; w < workers; w++ {
		wg.Add(1)
		go func(wid int) {
			defer wg.Done()
			for idx := wid; idx < len(tasks); idx += workers {
				results[idx] = runCell(tasks[idx], cfg)
			}
		}(w)
	}
	wg.Wait()
	rows := make([]ioout.GridRow, len(results))
	for i, r := range results {
		rows[i] = r.row
	}
	return results, rows
}

func verifySmallWorkerParity(seed uint64) float64 {
	scfg := SmallConfig()
	scfg.Seed = seed
	stasks := buildCellTasks(scfg)
	_, r1 := dispatchCells(stasks, scfg, 1)
	_, r4 := dispatchCells(stasks, scfg, 4)
	ck1 := ioout.ComputeGridChecksum(r1)
	ck4 := ioout.ComputeGridChecksum(r4)
	if ck1 != "" && ck1 == ck4 {
		return 1.0
	}
	return 0.0
}

func RunPipeline(cfg Config) (*Report, error) {
	tStart := time.Now()

	tasks := buildCellTasks(cfg)
	workers := cfg.Workers
	if workers < 1 {
		workers = 1
	}
	if workers > len(tasks) {
		workers = len(tasks)
	}
	results, rows := dispatchCells(tasks, cfg, workers)
	checksum := ioout.ComputeGridChecksum(rows)
	parityVal := verifySmallWorkerParity(cfg.Seed)

	findCell := func(st string, p int, c float64) cellResult {
		for _, r := range results {
			if r.row.Structure == st && r.row.P == p && math.Abs(r.row.C-c) < 1e-9 {
				return r
			}
		}
		panic(fmt.Sprintf("missing cell %s p=%d c=%v", st, p, c))
	}

	// K01: Cholesky & Jacobi accuracy across all structures at p=25
	maxCholErr := 0.0
	maxJacErr := 0.0
	for _, st := range shrink.AllStructures {
		sig, _ := shrink.BuildPopulation(st, 25)
		L, ok := linalg.Cholesky(sig, 25)
		if !ok {
			maxCholErr = 1.0
		} else if e := linalg.MaxCholeskyError(L, sig, 25); e > maxCholErr {
			maxCholErr = e
		}
		ev, Q := linalg.JacobiEigen(sig, 25)
		if e := linalg.MaxJacobiError(ev, Q, sig, 25); e > maxJacErr {
			maxJacErr = e
		}
	}

	// K02: Independent MC check of beta_exact^2 on FACTOR p=25, c=0.25 (T=100)
	sig25, _ := shrink.BuildPopulation(shrink.StructFactor, 25)
	L25, _ := linalg.Cholesky(sig25, 25)
	_, _, betaExact, _ := shrink.ExactOracle(sig25, 25, 100)
	mcFrob := make([]float64, cfg.BetaMCReps)
	genBeta := rng.NewXoshiro256PP(cfg.Seed ^ 0x517cc1b727220a95)
	for i := 0; i < cfg.BetaMCReps; i++ {
		X := shrink.GenerateGaussianSample(L25, 25, 100, genBeta)
		S := shrink.SampleCovariance(X, 100, 25)
		mcFrob[i] = shrink.FrobNormSqDiff(S, sig25, 25)
	}
	betaMCMean, _, betaMCSE := metrics.MeanSDSE(mcFrob)
	betaMCErr := math.Abs(betaMCMean - betaExact)
	betaMCZ := 0.0
	if betaMCSE > 0 {
		betaMCZ = betaMCErr / betaMCSE
	}

	// K03: Exact oracle on ISO_PLB
	sigIso, _ := shrink.BuildPopulation(shrink.StructIsoPlb, 25)
	_, alphaIso, _, deltaIso := shrink.ExactOracle(sigIso, 25, 50)
	k03Err := math.Max(math.Abs(alphaIso), math.Abs(deltaIso-1.0))

	// K04: GMV true optimality lower bound across all c < 1
	minGMVMargin := math.Inf(1)
	allSPDOK := true
	allCondOK := true
	for _, r := range results {
		if r.row.C < 1.0 && r.minGMVMargin < minGMVMargin {
			minGMVMargin = r.minGMVMargin
		}
		if !r.spdOK {
			allSPDOK = false
		}
		if !r.condOK {
			allCondOK = false
		}
	}
	k04Viol := 0.0
	if minGMVMargin < 0 {
		k04Viol = -minGMVMargin
	}

	// K05 (H1): Frobenius risk reduction & PRIAL >= 80% on FACTOR & TOEPLITZ at p=50, c=0.5
	f50 := findCell(shrink.StructFactor, 50, 0.5)
	t50 := findCell(shrink.StructToeplitz, 50, 0.5)
	_, k05SeF, k05TF, k05DF := metrics.PairedT(f50.repFrobS, f50.repFrobLW)
	_, k05SeT, k05TT, k05DT := metrics.PairedT(t50.repFrobS, t50.repFrobLW)
	k05MinT := math.Min(k05TF, k05TT)
	k05MinPRIAL := math.Min(f50.row.PRIAL, t50.row.PRIAL)
	k05Vac, k05VacR := eval.CheckVacuous(math.Min(k05SeF, k05SeT), cfg.SEFloor, math.Max(k05TF, k05TT), math.Max(k05DF, k05DT))

	// K06 (H2): High-dim accuracy & consistency of delta_lw from p=10 to p=50 (FACTOR, c=0.5)
	f10 := findCell(shrink.StructFactor, 10, 0.5)
	k06Bias50 := math.Abs(f50.row.DeltaLWMean - f50.row.DeltaOraclePop)
	k06Tol50 := 3.0*f50.row.DeltaLWSE + 0.03
	_, k06Se, k06T, k06D := metrics.TwoSampleT(f10.repAbsDeltaErr, f50.repAbsDeltaErr)
	k06Vac, k06VacR := eval.CheckVacuous(k06Se, cfg.SEFloor, k06T, k06D)

	// K07 (H3): Shrinkage intensity rises with c from 0.1 to 2.0 (FACTOR, p=25)
	f25Lo := findCell(shrink.StructFactor, 25, 0.1)
	f25Hi := findCell(shrink.StructFactor, 25, 2.0)
	_, k07Se, k07T, k07D := metrics.TwoSampleT(f25Hi.repDeltaLW, f25Lo.repDeltaLW)
	k07Vac, k07VacR := eval.CheckVacuous(k07Se, cfg.SEFloor, k07T, k07D)

	// K08 (H4): GMV OOS variance improvement (FACTOR p=50, c=0.5) & SPD at c in {1.0, 2.0}
	_, k08Se, k08T, k08D := metrics.PairedT(f50.repGMVS, f50.repGMVLW)
	k08Vac, k08VacR := eval.CheckVacuous(k08Se, cfg.SEFloor, k08T, k08D)
	f50c1 := findCell(shrink.StructFactor, 50, 1.0)
	f50c2 := findCell(shrink.StructFactor, 50, 2.0)
	singSPD := f50c1.spdOK && f50c2.spdOK

	// K09 (H5): Isotropic placebo ISO_PLB (p=50, c=0.5)
	iso50 := findCell(shrink.StructIsoPlb, 50, 0.5)
	_, k09Se, k09T, k09D := metrics.PairedT(iso50.repFrobS, iso50.repFrobLW)
	k09Vac, k09VacR := eval.CheckVacuous(k09Se, cfg.SEFloor, k09T, k09D)

	// K12: Vacuousness detector check
	v1, _ := eval.CheckVacuous(1e-13, cfg.SEFloor, 1.0, 0.2)
	v2, _ := eval.CheckVacuous(1e-3, cfg.SEFloor, 1.5e3, 0.2)
	v3, _ := eval.CheckVacuous(1e-3, cfg.SEFloor, 1.0, 60.0)
	k12Ok := 0.0
	if v1 && v2 && v3 {
		k12Ok = 1.0
	}

	vacFlags := []eval.VacuousFlag{}
	for _, vf := range []struct {
		id  string
		ok  bool
		rsn string
	}{
		{"K05", k05Vac, k05VacR},
		{"K06", k06Vac, k06VacR},
		{"K07", k07Vac, k07VacR},
		{"K08", k08Vac, k08VacR},
		{"K09", k09Vac, k09VacR},
	} {
		if vf.ok {
			vacFlags = append(vacFlags, eval.VacuousFlag{Criterion: vf.id, Trigger: vf.rsn})
		}
	}

	specSha := ioout.FileSHA256(cfg.SpecPath)
	lTot, lCat, lNon := 0, 0, 0
	if cfg.ProjectDir != "" {
		lTot, lCat, lNon = ioout.CountLogicLines(cfg.ProjectDir)
	}
	thTot, thUniq := 0, 0
	if cfg.DocPath != "" {
		thTot, thUniq = ioout.CountTheoryItems(cfg.DocPath)
	}

	criteria := []eval.CriterionResult{
		{
			ID: "K01", Name: "Jangkar A1: Akurasi Cholesky & Jacobi",
			Status:      eval.EvaluateCriterion(math.Max(maxCholErr/cfg.TolChol, maxJacErr/cfg.TolJacobi), 1.0, "le", false, false),
			Measured:    maxJacErr, Threshold: cfg.TolJacobi,
			Kind: "anchor", AnchorValue: eval.FloatPtr(0.0), Estimate: eval.FloatPtr(maxJacErr),
			AbsError: eval.FloatPtr(maxJacErr), Tolerance: eval.FloatPtr(cfg.TolJacobi), Method: "analytic",
			Detail: fmt.Sprintf("chol_err=%.3e, jac_err=%.3e", maxCholErr, maxJacErr),
		},
		{
			ID: "K02", Name: "Jangkar A2: Rumus tertutup beta_exact^2 vs MC independen",
			Status:      eval.EvaluateCriterion(betaMCZ, 3.0, "le", false, false),
			Measured:    betaMCErr, Threshold: 3.0 * betaMCSE,
			Kind: "anchor", AnchorValue: eval.FloatPtr(betaExact), Estimate: eval.FloatPtr(betaMCMean),
			AbsError: eval.FloatPtr(betaMCErr), Tolerance: eval.FloatPtr(3.0 * betaMCSE), Method: "independent_method",
			Detail: fmt.Sprintf("z=%.3f, se=%.3e", betaMCZ, betaMCSE),
		},
		{
			ID: "K03", Name: "Jangkar A3: Oracle eksak ISO_PLB (alpha^2=0, delta*=1)",
			Status:      eval.EvaluateCriterion(k03Err, cfg.TolIsoOracle, "le", false, false),
			Measured:    k03Err, Threshold: cfg.TolIsoOracle,
			Kind: "anchor", AnchorValue: eval.FloatPtr(1.0), Estimate: eval.FloatPtr(deltaIso),
			AbsError: eval.FloatPtr(k03Err), Tolerance: eval.FloatPtr(cfg.TolIsoOracle), Method: "exact",
		},
		{
			ID: "K04", Name: "Jangkar A4: Batas bawah optimalitas GMV sejati",
			Status:      eval.EvaluateCriterion(k04Viol, 1e-12, "le", false, false),
			Measured:    k04Viol, Threshold: 1e-12,
			Kind: "anchor", AnchorValue: eval.FloatPtr(0.0), Estimate: eval.FloatPtr(k04Viol),
			AbsError: eval.FloatPtr(k04Viol), Tolerance: eval.FloatPtr(1e-12), Method: "analytic",
		},
		{
			ID: "K05", Name: "H1: Penurunan risiko Frobenius & PRIAL >= 80%",
			Status: func() string {
				if k05Vac {
					return eval.StatusHampa
				}
				if k05MinT >= cfg.ZCritBonf && k05MinPRIAL >= cfg.MinPRIAL {
					return eval.StatusTercapai
				}
				if k05MinT >= cfg.ZCritBonf || k05MinPRIAL >= cfg.MinPRIAL {
					return eval.StatusSebagian
				}
				return eval.StatusBelumTercapai
			}(),
			Measured: k05MinPRIAL, Threshold: cfg.MinPRIAL,
			SE: eval.FloatPtr(k05SeF), SEFloor: eval.FloatPtr(cfg.SEFloor),
			TStat: eval.FloatPtr(k05TF), CohenD: eval.FloatPtr(k05DF),
			Detail: fmt.Sprintf("prial_fac=%.2f%%, prial_toep=%.2f%%, min_t=%.2f", f50.row.PRIAL, t50.row.PRIAL, k05MinT),
		},
		{
			ID: "K06", Name: "H2: Akurasi & konsistensi delta_LW (p=10 -> p=50)",
			Status: func() string {
				if k06Vac {
					return eval.StatusHampa
				}
				if k06Bias50 <= k06Tol50 && k06T >= cfg.ZCritBonf {
					return eval.StatusTercapai
				}
				if k06Bias50 <= k06Tol50 || k06T >= cfg.ZCritBonf {
					return eval.StatusSebagian
				}
				return eval.StatusBelumTercapai
			}(),
			Measured: k06T, Threshold: cfg.ZCritBonf,
			SE: eval.FloatPtr(k06Se), SEFloor: eval.FloatPtr(cfg.SEFloor),
			TStat: eval.FloatPtr(k06T), CohenD: eval.FloatPtr(k06D),
			Detail: fmt.Sprintf("bias50=%.4f (<=%.4f), err10=%.4f, err50=%.4f", k06Bias50, k06Tol50, f10.row.AbsDeltaErrMean, f50.row.AbsDeltaErrMean),
		},
		{
			ID: "K07", Name: "H3: Intensitas shrinkage naik terhadap c (0.1 -> 2.0)",
			Status:    eval.EvaluateCriterion(k07T, cfg.ZCritBonf, "ge", false, k07Vac),
			Measured:  k07T, Threshold: cfg.ZCritBonf,
			SE: eval.FloatPtr(k07Se), SEFloor: eval.FloatPtr(cfg.SEFloor),
			TStat: eval.FloatPtr(k07T), CohenD: eval.FloatPtr(k07D),
			Detail: fmt.Sprintf("d_c01=%.4f, d_c20=%.4f", f25Lo.row.DeltaLWMean, f25Hi.row.DeltaLWMean),
		},
		{
			ID: "K08", Name: "H4: Keunggulan GMV OOS & ketahanan SPD singular",
			Status:    eval.EvaluateCriterion(func() float64 { if singSPD { return k08T }; return -1 }(), cfg.ZCritBonf, "ge", singSPD, k08Vac),
			Measured:  k08T, Threshold: cfg.ZCritBonf,
			SE: eval.FloatPtr(k08Se), SEFloor: eval.FloatPtr(cfg.SEFloor),
			TStat: eval.FloatPtr(k08T), CohenD: eval.FloatPtr(k08D),
			Detail: fmt.Sprintf("gmv_s=%.6f, gmv_lw=%.6f, sing_spd=%v", f50.row.GMVOosSMean, f50.row.GMVOosLWMean, singSPD),
		},
		{
			ID: "K09", Name: "H5: Kontrol negatif plasebo ISO_PLB",
			Status: func() string {
				if k09Vac {
					return eval.StatusHampa
				}
				if iso50.row.DeltaLWMean >= cfg.MinIsoDelta && k09T >= cfg.ZCritBonf {
					return eval.StatusTercapai
				}
				if iso50.row.DeltaLWMean >= cfg.MinIsoDelta || k09T >= cfg.ZCritBonf {
					return eval.StatusSebagian
				}
				return eval.StatusBelumTercapai
			}(),
			Measured: iso50.row.DeltaLWMean, Threshold: cfg.MinIsoDelta,
			SE: eval.FloatPtr(k09Se), SEFloor: eval.FloatPtr(cfg.SEFloor),
			TStat: eval.FloatPtr(k09T), CohenD: eval.FloatPtr(k09D),
		},
		{
			ID: "K10", Name: "Kestabilan bilangan kondisi & bebas NaN/Inf",
			Status:   eval.EvaluateCriterion(func() float64 { if allSPDOK && allCondOK { return 1 }; return 0 }(), 1.0, "eq", allSPDOK, false),
			Measured: func() float64 { if allSPDOK && allCondOK { return 1 }; return 0 }(), Threshold: 1.0,
		},
		{
			ID: "K11", Name: "Peta PRIAL & 3 struktur populasi (45 sel)",
			Status:   eval.EvaluateCriterion(float64(len(rows)), 45.0, "eq", false, false),
			Measured: float64(len(rows)), Threshold: 45.0,
		},
		{
			ID: "K12", Name: "Detektor hampa QNT-14 teruji",
			Status:   eval.EvaluateCriterion(k12Ok, 1.0, "eq", false, false),
			Measured: k12Ok, Threshold: 1.0,
		},
		{
			ID: "K13", Name: "Paritas deterministik multi-worker & MulNoFMA",
			Status:   eval.EvaluateCriterion(parityVal, 1.0, "eq", false, false),
			Measured: parityVal, Threshold: 1.0, Detail: "checksum=" + checksum,
		},
		{
			ID: "K14", Name: "Kelengkapan skema results.json & standar QNT-11..17",
			Status:   eval.EvaluateCriterion(func() float64 { if specSha != "" && lTot == lCat+lNon && thTot == thUniq { return 1 }; return 0 }(), 1.0, "eq", false, false),
			Measured: 1.0, Threshold: 1.0,
		},
	}

	elapsed := time.Since(tStart).Seconds()
	rep := &Report{
		Project:                   cfg.ProjectName,
		Seed:                      cfg.Seed,
		Workers:                   workers,
		TestsCount:                1,
		RunCompletedWithoutErrors: true,
		SpecSHA256:                specSha,
		GridChecksumFNV1A:         checksum,
		Anchors: map[string]any{
			"k01_max_chol_err":   maxCholErr,
			"k01_max_jacobi_err": maxJacErr,
			"k02_beta_exact":     betaExact,
			"k02_beta_mc_mean":   betaMCMean,
			"k02_beta_mc_se":     betaMCSE,
			"k03_iso_oracle_err": k03Err,
			"k04_gmv_viol":       k04Viol,
		},
		Hypotheses: map[string]any{
			"m_hypotheses":       cfg.MHypotheses,
			"alpha_family":       cfg.AlphaFamily,
			"alpha_adj":          cfg.AlphaAdj,
			"z_crit_bonf":        cfg.ZCritBonf,
			"H1_prial_factor50":  f50.row.PRIAL,
			"H1_prial_toep50":    t50.row.PRIAL,
			"H1_min_t_stat":      k05MinT,
			"H2_bias_p50":        k06Bias50,
			"H2_consistency_t":   k06T,
			"H3_c_monotonic_t":   k07T,
			"H4_gmv_oos_t":       k08T,
			"H5_iso_delta_lw":    iso50.row.DeltaLWMean,
			"H5_iso_frob_t_stat": k09T,
		},
		CriteriaSummary: eval.SummarizeCriteria(criteria),
		Criteria:        criteria,
		Runtime: map[string]any{
			"seconds":     elapsed,
			"mode":        cfg.Mode,
			"total_cells": len(rows),
			"go_version":  runtime.Version(),
			"arch":        runtime.GOARCH,
		},
		VacuousFlags:         vacFlags,
		LogicLinesTotal:      lTot,
		LogicLinesCatalog:    lCat,
		LogicLinesNonCatalog: lNon,
		TheoryItemsTotal:     thTot,
		TheoryItemsUnique:    thUniq,
		DataSource:           "synthetic",
		NullReasons:          map[string]string{},
	}

	if cfg.WriteOutputs && cfg.OutDir != "" {
		if err := ioout.WriteOutputs(cfg.OutDir, rep, rows); err != nil {
			return nil, err
		}
	}
	return rep, nil
}
