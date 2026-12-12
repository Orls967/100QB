package grid

import (
	"day024b_jeong_fdr/internal/depend"
	"day024b_jeong_fdr/internal/metrics"
	"day024b_jeong_fdr/internal/procedures"
	"day024b_jeong_fdr/internal/rng"
	"fmt"
	"hash/fnv"
	"math"
	"sync"
)

const (
	// Seed is the fixed synthetic seed for day024b (2026-12-13, Q24).
	Seed uint64 = 2026121324
	// FullReps is the number of replications per cell in full mode.
	FullReps = 1000
	// SmallReps is the number of replications per cell in small/parity mode.
	SmallReps = 20
	// SampleReps is the number of replications saved per cell in repl_sample.csv.gz.
	SampleReps = 20
)

var (
	// MGrid lists the number of simultaneous tests.
	MGrid = []int{20, 100, 500}
	// Pi0Grid lists null proportions.
	Pi0Grid = []float64{0.5, 0.8, 0.95, 1.0}
	// MuGrid lists alternative means.
	MuGrid = []float64{1.5, 2.5, 3.5}
	// DepGrid lists dependence structures.
	DepGrid = []depend.Kind{depend.Indep, depend.Pos, depend.Pos8, depend.Neg}
	// QGrid lists target FDR levels.
	QGrid = []float64{0.05, 0.10}
)

// CellSpec defines one of the 288 grid cells.
type CellSpec struct {
	ID    string
	Index int
	M     int
	M0    int
	Pi0   float64
	Mu    float64
	Dep   depend.Kind
	Q     float64
}

// ReplSample records BH outcome for one of the first 20 replications of a cell.
type ReplSample struct {
	CellID string
	Rep    int
	R      int
	V      int
	FDP    float64
}

// CellResult holds aggregated statistics for one grid cell.
type CellResult struct {
	Spec            CellSpec
	Replications    int
	FDRBH           float64
	FDRBY           float64
	FDRHolm         float64
	FDRBonf         float64
	FWERBH          float64
	FWERHolm        float64
	PowerBH         float64
	PowerBY         float64
	PowerHolm       float64
	PowerBonf       float64
	FDRSE           float64
	Target          float64
	Pi0StoreyMean   float64
	ViolBHSuperset  int
	ViolBYSubset    int
	NonFiniteCount  int
	PowerDefined    bool
	Samples         [SampleReps]ReplSample
}

// BuildSpecs constructs the 288 canonical grid cells in deterministic ID order.
func BuildSpecs() []CellSpec {
	specs := make([]CellSpec, 0, len(MGrid)*len(Pi0Grid)*len(MuGrid)*len(DepGrid)*len(QGrid))
	idx := 0
	for _, m := range MGrid {
		for _, pi0 := range Pi0Grid {
			m0 := int(math.Round(float64(m) * pi0))
			for _, mu := range MuGrid {
				for _, dep := range DepGrid {
					for _, q := range QGrid {
						specs = append(specs, CellSpec{
							ID:    fmt.Sprintf("JG_%03d", idx),
							Index: idx,
							M:     m,
							M0:    m0,
							Pi0:   pi0,
							Mu:    mu,
							Dep:   dep,
							Q:     q,
						})
						idx++
					}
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
			const maxM = 500
			zBuf := make([]float64, maxM)
			pBuf := make([]float64, maxM)
			sortedBuf := make([]procedures.PIdx, maxM)
			scratchBuf := make([]procedures.PIdx, maxM)
			for pos := s; pos < e; pos++ {
				idx := order[pos]
				m := specs[idx].M
				results[idx] = evalCell(specs[idx], reps, zBuf[:m], pBuf[:m], sortedBuf[:m], scratchBuf[:m])
			}
		}(start, end)
	}
	wg.Wait()

	return results, Checksum(results)
}

func evalCell(spec CellSpec, reps int, zBuf, pBuf []float64, sortedBuf, scratchBuf []procedures.PIdx) CellResult {
	var (
		fdpBHSum, fdpBHSqSum float64
		fdpBYSum             float64
		fdpHolmSum           float64
		fdpBonfSum           float64
		fwerBHCnt            int
		fwerHolmCnt          int
		powBHSum             float64
		powBYSum             float64
		powHolmSum           float64
		powBonfSum           float64
		pi0Sum               float64
		violSuperset         int
		violBYSub            int
		nonFinite            int
		samples              [SampleReps]ReplSample
	)

	cm := procedures.HarmonicNumber(spec.M)
	qBY := spec.Q / cm
	cellMix := uint64(spec.Index+1) * 0x9e3779b97f4a7c15

	for rep := 0; rep < reps; rep++ {
		repSeed := Seed ^ cellMix ^ (uint64(rep+1) * 0xbf58476d1ce4e5b9)
		r := rng.NewXoshiro256PP(repSeed)
		depend.GeneratePValues(r, spec.M, spec.M0, spec.Mu, spec.Dep, zBuf, pBuf)

		for i := 0; i < spec.M; i++ {
			if pBuf[i] < 0 || pBuf[i] > 1 || math.IsNaN(pBuf[i]) {
				nonFinite++
			}
			sortedBuf[i] = procedures.PIdx{P: pBuf[i], Idx: i}
		}
		procedures.SortPIdx(sortedBuf, scratchBuf)

		kBH := procedures.BHCount(sortedBuf, spec.Q)
		kBY := procedures.BHCount(sortedBuf, qBY)
		kHolm := procedures.HolmCount(sortedBuf, spec.Q)
		kBonf := procedures.BonferroniCount(sortedBuf, spec.Q)

		if kBonf > kBH || kHolm > kBH {
			violSuperset++
		}
		if kBY > kBH {
			violBYSub++
		}

		cBH := metrics.EvalTopK(sortedBuf, kBH, spec.M, spec.M0)
		cBY := metrics.EvalTopK(sortedBuf, kBY, spec.M, spec.M0)
		cHolm := metrics.EvalTopK(sortedBuf, kHolm, spec.M, spec.M0)
		cBonf := metrics.EvalTopK(sortedBuf, kBonf, spec.M, spec.M0)

		if cBH.R < cBH.V || cBH.FDP < 0 || cBH.FDP > 1 {
			nonFinite++
		}

		fdpBHSum += cBH.FDP
		fdpBHSqSum += cBH.FDP * cBH.FDP
		fdpBYSum += cBY.FDP
		fdpHolmSum += cHolm.FDP
		fdpBonfSum += cBonf.FDP
		if cBH.V >= 1 {
			fwerBHCnt++
		}
		if cHolm.V >= 1 {
			fwerHolmCnt++
		}
		powBHSum += cBH.Power
		powBYSum += cBY.Power
		powHolmSum += cHolm.Power
		powBonfSum += cBonf.Power
		pi0Sum += procedures.StoreyPi0(pBuf)

		if rep < SampleReps {
			samples[rep] = ReplSample{
				CellID: spec.ID,
				Rep:    rep,
				R:      cBH.R,
				V:      cBH.V,
				FDP:    cBH.FDP,
			}
		}
	}

	rf := float64(reps)
	fdrBH := fdpBHSum / rf
	varFDP := (fdpBHSqSum - rf*fdrBH*fdrBH) / float64(reps-1)
	if varFDP < 0 {
		varFDP = 0
	}
	fdrSE := math.Sqrt(varFDP / rf)
	target := (float64(spec.M0) / float64(spec.M)) * spec.Q

	vals := []float64{fdrBH, fdpBYSum / rf, fdpHolmSum / rf, fdpBonfSum / rf, fdrSE, pi0Sum / rf}
	for _, v := range vals {
		if math.IsNaN(v) || math.IsInf(v, 0) {
			nonFinite++
		}
	}

	return CellResult{
		Spec:           spec,
		Replications:   reps,
		FDRBH:          fdrBH,
		FDRBY:          fdpBYSum / rf,
		FDRHolm:        fdpHolmSum / rf,
		FDRBonf:        fdpBonfSum / rf,
		FWERBH:         float64(fwerBHCnt) / rf,
		FWERHolm:       float64(fwerHolmCnt) / rf,
		PowerBH:        powBHSum / rf,
		PowerBY:        powBYSum / rf,
		PowerHolm:      powHolmSum / rf,
		PowerBonf:      powBonfSum / rf,
		FDRSE:          fdrSE,
		Target:         target,
		Pi0StoreyMean:  pi0Sum / rf,
		ViolBHSuperset: violSuperset,
		ViolBYSubset:   violBYSub,
		NonFiniteCount: nonFinite,
		PowerDefined:   spec.M0 < spec.M,
		Samples:        samples,
	}
}

// Checksum computes the canonical FNV-1a 64-bit hash over ID-ordered cell results.
func Checksum(results []CellResult) string {
	h := fnv.New64a()
	for _, r := range results {
		line := fmt.Sprintf("%s|%d|%s|%s|%s|%s|%s|%s|%s|%s|%s|%s|%s|%s|%d|%d\n",
			r.Spec.ID, r.Replications,
			rng.FormatFloat(r.FDRBH), rng.FormatFloat(r.FDRBY),
			rng.FormatFloat(r.FDRHolm), rng.FormatFloat(r.FDRBonf),
			rng.FormatFloat(r.FWERBH), rng.FormatFloat(r.FWERHolm),
			rng.FormatFloat(r.PowerBH), rng.FormatFloat(r.PowerBY),
			rng.FormatFloat(r.PowerHolm), rng.FormatFloat(r.PowerBonf),
			rng.FormatFloat(r.FDRSE), rng.FormatFloat(r.Pi0StoreyMean),
			r.ViolBHSuperset, r.ViolBYSubset,
		)
		h.Write([]byte(line))
	}
	return fmt.Sprintf("%016x", h.Sum64())
}
