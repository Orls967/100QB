package grid

import (
	"fmt"
	"forum/internal/kl"
	"forum/internal/lmsr"
	"forum/internal/rng"
	"forum/internal/trades"
	"math"
	"strconv"
	"sync"
)

const LockedSeed uint64 = 2026121130

// AllNs, AllBs, AllAlphas, AllTs define the locked 8x8x4x3x3 = 2,304-cell grid.
var (
	AllNs     = []int{2, 3, 4, 5, 6, 8, 10, 12}
	AllBs     = []float64{0.25, 0.5, 1, 2, 5, 10, 25, 50}
	AllAlphas = []float64{0.3, 1.0, 3.0}
	AllTs     = []int{1, 5, 20}
)

// CellSpec identifies one cell in the 2,304-cell Forum LMSR grid.
type CellSpec struct {
	Idx          int
	ID           string
	BaseGroupIdx int // Independent of b so CRN across b is exact
	NIdx         int
	BIdx         int
	PriorIdx     int
	AlphaIdx     int
	TIdx         int
	N            int
	B            float64
	Prior        lmsr.PriorKind
	Alpha        float64
	T            int
}

// CellResult holds all Q30 domain-specific metrics and audit errors for one cell.
type CellResult struct {
	Spec             CellSpec `json:"-"`
	CellID           string   `json:"cell_id"`
	N                int      `json:"n"`
	B                float64  `json:"b"`
	Prior            string   `json:"prior"`
	Alpha            float64  `json:"alpha"`
	T                int      `json:"T"`
	Paths            int      `json:"paths"`
	LossMean         float64  `json:"loss_mean"`
	LossSE           float64  `json:"loss_se"`
	LossMaxWorst     float64  `json:"loss_max_worst"`
	BoundWorst       float64  `json:"bound_worst"`
	TightnessMax     float64  `json:"tightness_max"`
	KLMeanTheory     float64  `json:"kl_mean_theory"`
	KLMeanEmp        float64  `json:"kl_mean_emp"`
	KLSE             float64  `json:"-"`
	BoundViolations  int      `json:"bound_violations"`
	PathIndepErr     float64  `json:"path_indep_err"`
	ScaleErr         float64  `json:"scale_err"`
	GibbsGapMin      float64  `json:"gibbs_gap_min"`
	ExtremeTightness float64  `json:"-"`
	InitCostErr      float64  `json:"-"`
	InitPriceErr     float64  `json:"-"`
	A4SampleIdErr    float64  `json:"-"`
	MaxIdentityErr   float64  `json:"-"`
	MaxBoundExcess   float64  `json:"-"`
	MaxTelescopeErr  float64  `json:"-"`
	MaxGibbsEqErr    float64  `json:"-"`
	MaxRoundTripErr  float64  `json:"-"`
	UnexpectedNaN    int      `json:"-"`
}

// BuildFullSpecs constructs all 8 x 8 x 4 x 3 x 3 = 2,304 cells in canonical ID order.
func BuildFullSpecs() []CellSpec {
	specs := make([]CellSpec, 0, 2304)
	idx := 0
	for ni, n := range AllNs {
		for bi, b := range AllBs {
			for pi, pr := range lmsr.AllPriors {
				for ai, a := range AllAlphas {
					for ti, t := range AllTs {
						// BaseGroupIdx omits bi so cells differing only in b share identical CRN streams.
						baseIdx := ((ni*len(lmsr.AllPriors)+pi)*len(AllAlphas)+ai)*len(AllTs) + ti
						id := fmt.Sprintf("N%02d_B%02d_P%d_A%d_T%02d", n, bi, pi, ai, t)
						specs = append(specs, CellSpec{
							Idx:          idx,
							ID:           id,
							BaseGroupIdx: baseIdx,
							NIdx:         ni,
							BIdx:         bi,
							PriorIdx:     pi,
							AlphaIdx:     ai,
							TIdx:         ti,
							N:            n,
							B:            b,
							Prior:        pr,
							Alpha:        a,
							T:            t,
						})
						idx++
					}
				}
			}
		}
	}
	return specs
}

// BuildMiniSpecs constructs a 32-cell subset covering all priors and multiple b values for fast parity/race tests.
func BuildMiniSpecs() []CellSpec {
	specs := make([]CellSpec, 0, 32)
	idx := 0
	for ni, n := range []int{2, 6} {
		for bi, b := range []float64{0.5, 1.0, 5.0, 25.0} {
			for pi, pr := range lmsr.AllPriors {
				baseIdx := ni*len(lmsr.AllPriors) + pi
				id := fmt.Sprintf("M_N%02d_B%02d_P%d_A1_T05", n, bi, pi)
				specs = append(specs, CellSpec{
					Idx:          idx,
					ID:           id,
					BaseGroupIdx: baseIdx,
					NIdx:         ni,
					BIdx:         bi,
					PriorIdx:     pi,
					AlphaIdx:     1,
					TIdx:         1,
					N:            n,
					B:            b,
					Prior:        pr,
					Alpha:        1.0,
					T:            5,
				})
				idx++
			}
		}
	}
	return specs
}

// RunSingleCell executes one cell deterministically using pre-allocated scratch buffers.
func RunSingleCell(spec CellSpec, paths int, seed uint64, sc *trades.Scratch) CellResult {
	n := spec.N
	p0 := sc.P0[:n]
	q0 := sc.Q0[:n]
	pCheck := sc.PCur[:n]

	lmsr.BuildPrior(spec.Prior, n, p0)
	lmsr.InitQuantities(p0, spec.B, q0)
	cQ0 := lmsr.Prices(q0, spec.B, pCheck)

	initCostErr := math.Abs(cQ0)
	initPriceErr := 0.0
	for i := 0; i < n; i++ {
		if d := math.Abs(pCheck[i] - p0[i]); d > initPriceErr {
			initPriceErr = d
		}
	}

	boundWorst, _ := lmsr.WorstBound(p0, spec.B)
	klTheory := kl.ExpectedKLDirichlet(spec.Alpha, spec.B, p0)
	extTight := trades.ExtremeTightnessProbe(n, spec.B, p0, q0, cQ0, sc)

	var sumLoss, sumLoss2 float64
	var sumKL, sumKL2 float64
	lossMaxWorst := math.Inf(-1)
	gibbsGapMin := math.Inf(1)
	boundViols := 0
	var maxA4IdErr, maxIdErr, maxBoundExc, maxTeleErr, maxPathErr, maxGibbsEq, maxRTErr float64
	nanCount := 0

	for rep := 0; rep < paths; rep++ {
		r := rng.SeedFrom3(seed, spec.BaseGroupIdx, rep)
		checkExtra := rep < 10
		out := trades.SimulatePath(n, spec.B, spec.Alpha, spec.T, p0, q0, cQ0, r, sc, checkExtra)
		if out.HasNaNInf || math.IsNaN(out.LossRealized) || math.IsInf(out.LossRealized, 0) ||
			math.IsNaN(out.BKLTrue) || math.IsInf(out.BKLTrue, 0) {
			nanCount++
		}
		sumLoss += out.LossRealized
		sumLoss2 += out.LossRealized * out.LossRealized
		sumKL += out.BKLTrue
		sumKL2 += out.BKLTrue * out.BKLTrue

		if out.LossMax > lossMaxWorst {
			lossMaxWorst = out.LossMax
		}
		if out.GibbsGap < gibbsGapMin {
			gibbsGapMin = out.GibbsGap
		}
		if out.BoundViolated {
			boundViols++
		}
		if rep < 10 && out.IdentityErr > maxA4IdErr {
			maxA4IdErr = out.IdentityErr
		}
		if out.IdentityErr > maxIdErr {
			maxIdErr = out.IdentityErr
		}
		if out.BoundExcess > maxBoundExc {
			maxBoundExc = out.BoundExcess
		}
		if out.TelescopeErr > maxTeleErr {
			maxTeleErr = out.TelescopeErr
		}
		if out.PathIndepErr > maxPathErr {
			maxPathErr = out.PathIndepErr
		}
		if checkExtra {
			if out.GibbsEqErr > maxGibbsEq {
				maxGibbsEq = out.GibbsEqErr
			}
			if out.RoundTripErr > maxRTErr {
				maxRTErr = out.RoundTripErr
			}
		}
	}

	nf := float64(paths)
	lossMean := sumLoss / nf
	klMeanEmp := sumKL / nf
	lossSE := 0.0
	klSE := 0.0
	if paths > 1 {
		vL := (sumLoss2 - sumLoss*sumLoss/nf) / float64(paths-1)
		if vL < 0 {
			vL = 0
		}
		lossSE = math.Sqrt(vL / nf)
		vK := (sumKL2 - sumKL*sumKL/nf) / float64(paths-1)
		if vK < 0 {
			vK = 0
		}
		klSE = math.Sqrt(vK / nf)
	}

	tightMax := lossMaxWorst / boundWorst

	return CellResult{
		Spec:             spec,
		CellID:           spec.ID,
		N:                spec.N,
		B:                spec.B,
		Prior:            string(spec.Prior),
		Alpha:            spec.Alpha,
		T:                spec.T,
		Paths:            paths,
		LossMean:         lossMean,
		LossSE:           lossSE,
		LossMaxWorst:     lossMaxWorst,
		BoundWorst:       boundWorst,
		TightnessMax:     tightMax,
		KLMeanTheory:     klTheory,
		KLMeanEmp:        klMeanEmp,
		KLSE:             klSE,
		BoundViolations:  boundViols,
		PathIndepErr:     maxPathErr,
		ScaleErr:         0.0, // populated deterministically across CRN b-groups after parallel join
		GibbsGapMin:      gibbsGapMin,
		ExtremeTightness: extTight,
		InitCostErr:      initCostErr,
		InitPriceErr:     initPriceErr,
		A4SampleIdErr:    maxA4IdErr,
		MaxIdentityErr:   maxIdErr,
		MaxBoundExcess:   maxBoundExc,
		MaxTelescopeErr:  maxTeleErr,
		MaxGibbsEqErr:    maxGibbsEq,
		MaxRoundTripErr:  maxRTErr,
		UnexpectedNaN:    nanCount,
	}
}

// RunGrid executes all specs in parallel across workers with static partitioning and canonical cell-ID ordering.
func RunGrid(specs []CellSpec, paths, workers int, seed uint64) []CellResult {
	if workers < 1 {
		workers = 1
	}
	if workers > len(specs) && len(specs) > 0 {
		workers = len(specs)
	}
	results := make([]CellResult, len(specs))
	var wg sync.WaitGroup
	for w := 0; w < workers; w++ {
		wg.Add(1)
		go func(wid int) {
			defer wg.Done()
			sc := trades.NewScratch(12)
			for i := wid; i < len(specs); i += workers {
				results[i] = RunSingleCell(specs[i], paths, seed, sc)
			}
		}(w)
	}
	wg.Wait()

	// Compute deterministic CRN scale invariance error against reference b=1.0 (or first b in BaseGroupIdx).
	refByGroup := make(map[int]int, len(results)/8+1)
	for i := range results {
		bg := results[i].Spec.BaseGroupIdx
		if _, ok := refByGroup[bg]; !ok || results[i].B == 1.0 {
			refByGroup[bg] = i
		}
	}
	for i := range results {
		refIdx := refByGroup[results[i].Spec.BaseGroupIdx]
		ref := results[refIdx]
		dMean := math.Abs(results[i].LossMean/results[i].B - ref.LossMean/ref.B)
		dMax := math.Abs(results[i].LossMaxWorst/results[i].B - ref.LossMaxWorst/ref.B)
		if dMax > dMean {
			results[i].ScaleErr = dMax
		} else {
			results[i].ScaleErr = dMean
		}
	}

	return results
}

// ComputeGridChecksum returns the canonical FNV-1a 64-bit hex checksum over all cell results in ID order.
func ComputeGridChecksum(results []CellResult) string {
	h := rng.FNVOffset64
	buf := make([]byte, 0, 256)
	for i := range results {
		r := &results[i]
		buf = buf[:0]
		buf = append(buf, r.CellID...)
		buf = append(buf, ',')
		buf = rng.AppendFloatDet(buf, r.LossMean)
		buf = append(buf, ',')
		buf = rng.AppendFloatDet(buf, r.LossSE)
		buf = append(buf, ',')
		buf = rng.AppendFloatDet(buf, r.LossMaxWorst)
		buf = append(buf, ',')
		buf = rng.AppendFloatDet(buf, r.BoundWorst)
		buf = append(buf, ',')
		buf = rng.AppendFloatDet(buf, r.TightnessMax)
		buf = append(buf, ',')
		buf = rng.AppendFloatDet(buf, r.KLMeanTheory)
		buf = append(buf, ',')
		buf = rng.AppendFloatDet(buf, r.KLMeanEmp)
		buf = append(buf, ',')
		buf = strconv.AppendInt(buf, int64(r.BoundViolations), 10)
		buf = append(buf, ',')
		buf = rng.AppendFloatDet(buf, r.PathIndepErr)
		buf = append(buf, ',')
		buf = rng.AppendFloatDet(buf, r.ScaleErr)
		buf = append(buf, ',')
		buf = rng.AppendFloatDet(buf, r.GibbsGapMin)
		buf = append(buf, '\n')
		h = rng.FNV1a64(h, buf)
	}
	return fmt.Sprintf("%016x", h)
}
