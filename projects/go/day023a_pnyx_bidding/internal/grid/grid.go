package grid

import (
	"fmt"
	"math"
	"pnyx/internal/bne"
	"pnyx/internal/dynamics"
	"pnyx/internal/rng"
	"sort"
	"sync"
)

// LockedSeed is the fixed PRNG seed locked in SPEC.md.
const LockedSeed uint64 = 2026121231

// Locked experiment grid parameters (8 * 4 * 7 * 2 * 2 = 896 cells).
var (
	AllNs      = []int{2, 3, 4, 5, 6, 8, 10, 15}
	AllAlphas  = []float64{0.5, 1.0, 2.0, 3.0}
	AllLambdas = []float64{0.01, 0.02, 0.05, 0.1, 0.2, 0.5, 1.0}
	AllVs      = []int{20, 40}
	AllBs      = []int{40, 80}
)

// CellSpec identifies one of the 896 locked grid cells.
type CellSpec struct {
	Idx       int
	ID        string
	NIdx      int
	AlphaIdx  int
	LambdaIdx int
	VIdx      int
	BIdx      int
	N         int
	Alpha     float64
	Lambda    float64
	V         int
	B         int
}

// CellResult stores the 3 start-point runs (S0, S1, S2) and cell-level aggregates.
type CellResult struct {
	Spec           CellSpec
	CellID         string
	N              int
	Alpha          float64
	Lambda         float64
	V              int
	B              int
	Kappa          float64
	RevBNE         float64
	Runs           [3]dynamics.RunMetrics
	ErrFinalMean   float64
	ErrMinBest     float64
	OscMean        float64
	ConvergedCount int
	AllConverged   bool
	RevDynMean     float64
	RevRelErrMean  float64
	MonoFracMean   float64
	StartSpread    float64
	MaxRowMassErr  float64
	MinSigmaEntry  float64
	UnexpectedNaN  int
}

// BuildFullSpecs constructs the 896 canonical cell specifications in deterministic order.
func BuildFullSpecs() []CellSpec {
	specs := make([]CellSpec, 0, 896)
	idx := 0
	for ni, n := range AllNs {
		for ai, a := range AllAlphas {
			for li, lam := range AllLambdas {
				for vi, v := range AllVs {
					for bi, b := range AllBs {
						id := fmt.Sprintf("N%02d_A%d_L%d_V%02d_B%02d", n, ai, li, v, b)
						specs = append(specs, CellSpec{
							Idx:       idx,
							ID:        id,
							NIdx:      ni,
							AlphaIdx:  ai,
							LambdaIdx: li,
							VIdx:      vi,
							BIdx:      bi,
							N:         n,
							Alpha:     a,
							Lambda:    lam,
							V:         v,
							B:         b,
						})
						idx++
					}
				}
			}
		}
	}
	return specs
}

// BuildMiniSpecs constructs a 24-cell representative grid for small mode, parity, and PLB_ORDER.
func BuildMiniSpecs() []CellSpec {
	ns := []int{2, 4, 8}
	aIdxs := []int{0, 1}
	lIdxs := []int{1, 6} // lambda = 0.02 and 1.0
	vIdxs := []int{0}    // V = 20
	bIdxs := []int{0, 1} // B = 40, 80
	specs := make([]CellSpec, 0, 24)
	idx := 0
	for ni, n := range ns {
		for _, ai := range aIdxs {
			for _, li := range lIdxs {
				for _, vi := range vIdxs {
					for _, bi := range bIdxs {
						v := AllVs[vi]
						b := AllBs[bi]
						id := fmt.Sprintf("N%02d_A%d_L%d_V%02d_B%02d", n, ai, li, v, b)
						specs = append(specs, CellSpec{
							Idx:       idx,
							ID:        id,
							NIdx:      ni,
							AlphaIdx:  ai,
							LambdaIdx: li,
							VIdx:      vi,
							BIdx:      bi,
							N:         n,
							Alpha:     AllAlphas[ai],
							Lambda:    AllLambdas[li],
							V:         v,
							B:         b,
						})
						idx++
					}
				}
			}
		}
	}
	return specs
}

// RunSingleCell executes all 3 starting points (S0 uniform, S1/S2 Dirichlet(1)) for one cell.
func RunSingleCell(spec CellSpec, rounds int, seed uint64, sc *dynamics.Scratch) CellResult {
	var runs [3]dynamics.RunMetrics
	minEF := math.Inf(1)
	maxEF := math.Inf(-1)
	errMinBest := math.Inf(1)
	maxRowErr := 0.0
	minSig := math.Inf(1)
	var sumEF, sumOsc, sumRev, sumRevRel, sumMono float64
	convCnt := 0
	nanCnt := 0

	for s := 0; s < 3; s++ {
		rm := dynamics.RunTrajectory(spec.N, spec.Alpha, spec.Lambda, spec.V, spec.B, rounds, s, spec.Idx, seed, sc)
		runs[s] = rm
		if rm.HasNaNInf {
			nanCnt++
		}
		sumEF += rm.ErrFinal
		sumOsc += rm.Osc
		sumRev += rm.RevDynamics
		sumRevRel += rm.RevRelErr
		sumMono += rm.MonoFrac
		if rm.ErrFinal < minEF {
			minEF = rm.ErrFinal
		}
		if rm.ErrFinal > maxEF {
			maxEF = rm.ErrFinal
		}
		if rm.ErrMin < errMinBest {
			errMinBest = rm.ErrMin
		}
		if rm.Converged {
			convCnt++
		}
		if rm.MaxRowMassErr > maxRowErr {
			maxRowErr = rm.MaxRowMassErr
		}
		if rm.MinSigmaEntry < minSig {
			minSig = rm.MinSigmaEntry
		}
	}

	return CellResult{
		Spec:           spec,
		CellID:         spec.ID,
		N:              spec.N,
		Alpha:          spec.Alpha,
		Lambda:         spec.Lambda,
		V:              spec.V,
		B:              spec.B,
		Kappa:          bne.Kappa(spec.N, spec.Alpha),
		RevBNE:         bne.ExpectedV2Closed(spec.N, spec.Alpha),
		Runs:           runs,
		ErrFinalMean:   sumEF / 3.0,
		ErrMinBest:     errMinBest,
		OscMean:        sumOsc / 3.0,
		ConvergedCount: convCnt,
		AllConverged:   convCnt == 3,
		RevDynMean:     sumRev / 3.0,
		RevRelErrMean:  sumRevRel / 3.0,
		MonoFracMean:   sumMono / 3.0,
		StartSpread:    maxEF - minEF,
		MaxRowMassErr:  maxRowErr,
		MinSigmaEntry:  minSig,
		UnexpectedNaN:  nanCnt,
	}
}

// RunGrid executes all specs across static strided worker goroutines and returns results sorted by CellID.
func RunGrid(specs []CellSpec, rounds, workers int, seed uint64) []CellResult {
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
			sc := dynamics.NewScratch(40, 80, 15, rounds)
			for i := wid; i < len(specs); i += workers {
				results[i] = RunSingleCell(specs[i], rounds, seed, sc)
			}
		}(w)
	}
	wg.Wait()
	// Canonical sort by CellID ensures order-invariance (A10 / PLB_ORDER) and worker parity (QNT-10).
	sort.Slice(results, func(i, j int) bool {
		return results[i].CellID < results[j].CellID
	})
	return results
}

// ComputeGridChecksum computes a canonical FNV-1a 64-bit checksum over ID-sorted cells and their 3 runs.
func ComputeGridChecksum(results []CellResult) string {
	h := rng.FNVOffset64
	buf := make([]byte, 0, 512)
	for i := range results {
		c := &results[i]
		buf = buf[:0]
		buf = append(buf, c.CellID...)
		buf = append(buf, ',')
		buf = rng.FormatFloatDet(buf, c.ErrFinalMean)
		buf = append(buf, ',')
		buf = rng.FormatFloatDet(buf, c.ErrMinBest)
		buf = append(buf, ',')
		buf = rng.FormatFloatDet(buf, c.OscMean)
		buf = append(buf, ',')
		buf = rng.FormatFloatDet(buf, c.RevDynMean)
		buf = append(buf, ',')
		buf = rng.FormatFloatDet(buf, c.RevBNE)
		buf = append(buf, ',')
		buf = rng.FormatFloatDet(buf, c.RevRelErrMean)
		buf = append(buf, ',')
		buf = rng.FormatFloatDet(buf, c.MonoFracMean)
		buf = append(buf, ',')
		buf = rng.FormatFloatDet(buf, c.StartSpread)
		for s := 0; s < 3; s++ {
			rm := &c.Runs[s]
			buf = append(buf, '|')
			buf = rng.FormatFloatDet(buf, rm.ErrFinal)
			buf = append(buf, ',')
			buf = rng.FormatFloatDet(buf, rm.Osc)
			buf = append(buf, ',')
			if rm.Converged {
				buf = append(buf, '1')
			} else {
				buf = append(buf, '0')
			}
		}
		buf = append(buf, '\n')
		h = rng.FNV1aUpdate(h, buf)
	}
	return fmt.Sprintf("%016x", h)
}
