package grid

import (
	"day024a_kaizen_hazard/internal/censor"
	"day024a_kaizen_hazard/internal/kaplan"
	"day024a_kaizen_hazard/internal/mle"
	"day024a_kaizen_hazard/internal/nelsonaalen"
	"day024a_kaizen_hazard/internal/rng"
	"day024a_kaizen_hazard/internal/weibull"
	"fmt"
	"hash/fnv"
	"math"
	"sync"
)

const (
	// Seed is the fixed synthetic seed for day024a (2026-12-13, Q33).
	Seed uint64 = 2026121333
	// FullReps is the number of replications per cell in full mode.
	FullReps = 400
	// SmallReps is the number of replications per cell in small/parity mode.
	SmallReps = 20
)

var (
	// NGrid lists sample sizes.
	NGrid = []int{20, 50, 100, 200, 400}
	// CGrid lists censoring probabilities.
	CGrid = []float64{0.0, 0.2, 0.5, 0.8}
	// KGrid lists Weibull shape parameters.
	KGrid = []float64{0.7, 1.0, 1.5}
	// T0Grid lists evaluation horizons.
	T0Grid = []float64{0.35, 0.7, 1.4}
	// CurveTimes lists evaluation times for curves.csv.gz.
	CurveTimes = []float64{0.1, 0.25, 0.5, 0.75, 1.0, 1.25, 1.5, 2.0}
)

// CellSpec defines one grid cell.
type CellSpec struct {
	ID    string
	Index int
	N     int
	C     float64
	K     float64
	T0    float64
}

// CellResult holds aggregated statistics for one grid cell.
type CellResult struct {
	Spec            CellSpec
	Replications    int
	KMMean          float64
	KMSD            float64
	SEMean          float64
	SERatio         float64
	Cover95         float64
	NAKMGapMean     float64
	LambdaBias      float64
	KHatMean        float64
	WeibullFailFrac float64
	OmittedNi1Total int
	ViolNAKM        int
	ViolKMMonotone  int
	ViolNoCensor    int
	NonFiniteCount  int
	CurveMeans      [8]float64
}

// BuildSpecs constructs the 180 canonical grid cells in deterministic ID order.
func BuildSpecs() []CellSpec {
	specs := make([]CellSpec, 0, len(NGrid)*len(CGrid)*len(KGrid)*len(T0Grid))
	idx := 0
	for _, n := range NGrid {
		for _, c := range CGrid {
			for _, k := range KGrid {
				for _, t0 := range T0Grid {
					specs = append(specs, CellSpec{
						ID:    fmt.Sprintf("KZ_%03d", idx),
						Index: idx,
						N:     n,
						C:     c,
						K:     k,
						T0:    t0,
					})
					idx++
				}
			}
		}
	}
	return specs
}

// Run executes the given grid cells using static worker partitioning and returns results in spec order
// along with the canonical FNV-1a 64-bit checksum.
func Run(specs []CellSpec, reps, workers int, order []int) ([]CellResult, string) {
	if workers < 1 {
		workers = 1
	}
	if workers > len(specs) && len(specs) > 0 {
		workers = len(specs)
	}
	results := make([]CellResult, len(specs))
	if len(order) != len(specs) {
		order = make([]int, len(specs))
		for i := range specs {
			order[i] = i
		}
	}

	var wg sync.WaitGroup
	wg.Add(workers)
	for w := 0; w < workers; w++ {
		start := w * len(specs) / workers
		end := (w + 1) * len(specs) / workers
		go func(s, e int) {
			defer wg.Done()
			maxN := 400
			for pos := s; pos < e; pos++ {
				if specs[order[pos]].N > maxN {
					maxN = specs[order[pos]].N
				}
			}
			obsBuf := make([]censor.Obs, maxN)
			scratchBuf := make([]censor.Obs, maxN)
			var curveBuf [8]float64
			for pos := s; pos < e; pos++ {
				idx := order[pos]
				results[idx] = evalCell(specs[idx], reps, obsBuf[:specs[idx].N], scratchBuf[:specs[idx].N], &curveBuf)
			}
		}(start, end)
	}
	wg.Wait()

	return results, Checksum(results)
}

func evalCell(spec CellSpec, reps int, obsBuf, scratchBuf []censor.Obs, curveBuf *[8]float64) CellResult {
	var (
		kmSum, kmSqSum float64
		seSum          float64
		coverCount     int
		gapSum         float64
		lamBiasSum     float64
		kHatSum        float64
		kHatOK         int
		wFail          int
		omittedTotal   int
		violNAKM       int
		violMono       int
		violNoCens     int
		nonFinite      int
		curveSums      [8]float64
	)

	sTrue := weibull.Survival(spec.T0, spec.K)
	cellMix := uint64(spec.Index+1) * 0x9e3779b97f4a7c15

	for rep := 0; rep < reps; rep++ {
		repSeed := Seed ^ cellMix ^ (uint64(rep+1) * 0xbf58476d1ce4e5b9)
		r := rng.NewXoshiro256PP(repSeed)
		censor.GenerateDataset(r, spec.N, spec.K, spec.C, obsBuf)
		censor.SortDeterministic(obsBuf, scratchBuf)

		kmRes := kaplan.Estimate(obsBuf, spec.T0)
		naVal := nelsonaalen.Estimate(obsBuf, spec.T0)
		if !kmRes.MonotoneOK {
			violMono++
		}
		omittedTotal += kmRes.OmittedNi1

		expNA := math.Exp(-naVal)
		if expNA < kmRes.KM-1e-12 {
			violNAKM++
		}
		gap := expNA - kmRes.KM

		if spec.C == 0 {
			leCount := 0
			for _, o := range obsBuf {
				if o.T <= spec.T0 {
					leCount++
				} else {
					break
				}
			}
			empSurv := 1.0 - float64(leCount)/float64(spec.N)
			if math.Abs(kmRes.KM-empSurv) > 1e-12 {
				violNoCens++
			}
		}

		lo := kmRes.KM - 1.96*kmRes.SE
		if lo < 0 {
			lo = 0
		}
		hi := kmRes.KM + 1.96*kmRes.SE
		if hi > 1 {
			hi = 1
		}
		if sTrue >= lo && sTrue <= hi {
			coverCount++
		}

		kmSum += kmRes.KM
		kmSqSum += kmRes.KM * kmRes.KM
		seSum += kmRes.SE
		gapSum += gap

		if spec.K == 1.0 {
			lam, ok := mle.ExpMLE(obsBuf)
			if !ok || math.IsNaN(lam) || math.IsInf(lam, 0) {
				nonFinite++
			} else {
				lamBiasSum += lam - 1.0
			}
		}

		wRes := mle.WeibullMLE(obsBuf)
		if wRes.Converged && !math.IsNaN(wRes.K) && !math.IsInf(wRes.K, 0) {
			kHatSum += wRes.K
			kHatOK++
		} else {
			wFail++
		}

		kaplan.CurveAt(obsBuf, CurveTimes, curveBuf[:])
		for ci := 0; ci < 8; ci++ {
			curveSums[ci] += curveBuf[ci]
		}
	}

	rf := float64(reps)
	kmMean := kmSum / rf
	varEmp := (kmSqSum - rf*kmMean*kmMean) / float64(reps-1)
	if varEmp < 0 {
		varEmp = 0
	}
	kmSD := math.Sqrt(varEmp)
	seMean := seSum / rf
	seRatio := 0.0
	if kmSD > 0 {
		seRatio = seMean / kmSD
	}
	lamBias := 0.0
	if spec.K == 1.0 {
		lamBias = lamBiasSum / rf
	}
	kHatMean := 0.0
	if kHatOK > 0 {
		kHatMean = kHatSum / float64(kHatOK)
	}
	var curveMeans [8]float64
	for ci := 0; ci < 8; ci++ {
		curveMeans[ci] = curveSums[ci] / rf
	}

	vals := []float64{kmMean, kmSD, seMean, seRatio, lamBias, kHatMean, gapSum / rf}
	for _, v := range vals {
		if math.IsNaN(v) || math.IsInf(v, 0) {
			nonFinite++
		}
	}

	return CellResult{
		Spec:            spec,
		Replications:    reps,
		KMMean:          kmMean,
		KMSD:            kmSD,
		SEMean:          seMean,
		SERatio:         seRatio,
		Cover95:         float64(coverCount) / rf,
		NAKMGapMean:     gapSum / rf,
		LambdaBias:      lamBias,
		KHatMean:        kHatMean,
		WeibullFailFrac: float64(wFail) / rf,
		OmittedNi1Total: omittedTotal,
		ViolNAKM:        violNAKM,
		ViolKMMonotone:  violMono,
		ViolNoCensor:    violNoCens,
		NonFiniteCount:  nonFinite,
		CurveMeans:      curveMeans,
	}
}

// Checksum computes the canonical FNV-1a 64-bit hash over ID-ordered cell results.
func Checksum(results []CellResult) string {
	h := fnv.New64a()
	for _, r := range results {
		line := fmt.Sprintf("%s|%d|%s|%s|%s|%s|%s|%s|%s|%s|%s|%d|%d|%d\n",
			r.Spec.ID, r.Replications,
			rng.FormatFloat(r.KMMean), rng.FormatFloat(r.KMSD),
			rng.FormatFloat(r.SEMean), rng.FormatFloat(r.SERatio),
			rng.FormatFloat(r.Cover95), rng.FormatFloat(r.NAKMGapMean),
			rng.FormatFloat(r.LambdaBias), rng.FormatFloat(r.KHatMean),
			rng.FormatFloat(r.WeibullFailFrac),
			r.ViolNAKM, r.ViolKMMonotone, r.ViolNoCensor,
		)
		h.Write([]byte(line))
	}
	return fmt.Sprintf("%016x", h.Sum64())
}
