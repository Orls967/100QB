package grid

import (
	"fmt"
	"koinonia/internal/binom"
	"koinonia/internal/paths"
	"koinonia/internal/profit"
	"koinonia/internal/quote"
	"koinonia/internal/rng"
	"sort"
	"sync"
)

// LockedSeed is the fixed PRNG seed locked in SPEC.md.
const LockedSeed uint64 = 2026121228

// Locked grid parameters: 13 * 11 * 3 * 2 = 858 cells.
var (
	AllMus    = []float64{0.0, 0.05, 0.1, 0.15, 0.2, 0.3, 0.4, 0.5, 0.6, 0.7, 0.8, 0.9, 0.95}
	AllP0s    = []float64{0.05, 0.1, 0.2, 0.3, 0.4, 0.5, 0.6, 0.7, 0.8, 0.9, 0.95}
	AllQs     = []float64{0.3, 0.5, 0.7}
	AllTruths = []int{1, 0}
)

// CellSpec identifies one of the 858 Glosten-Milgrom grid cells.
type CellSpec struct {
	Idx    int
	ID     string
	MuIdx  int
	P0Idx  int
	QIdx   int
	VIdx   int
	Mu     float64
	P0     float64
	Q      float64
	TruthV int
}

// CellResult stores exact t=0..300 metrics and t=0 trader breakdown for one cell.
type CellResult struct {
	Spec               CellSpec
	CellID             string
	Mu                 float64
	P0                 float64
	Q                  float64
	TruthV             int
	Params             quote.Params
	Traj               paths.TrajectoryResult
	InformedGainRate   float64
	UninformedLossRate float64
	MarketMakerProfit0 float64
	IdentityDiff0      float64
}

// BuildFullSpecs builds all 858 canonical grid cells.
func BuildFullSpecs() []CellSpec {
	specs := make([]CellSpec, 0, 858)
	idx := 0
	for mi, mu := range AllMus {
		for pi, p0 := range AllP0s {
			for qi, q := range AllQs {
				for vi, tv := range AllTruths {
					id := fmt.Sprintf("GM_M%02d_P%02d_Q%d_V%d", mi, pi, qi, tv)
					specs = append(specs, CellSpec{
						Idx:    idx,
						ID:     id,
						MuIdx:  mi,
						P0Idx:  pi,
						QIdx:   qi,
						VIdx:   vi,
						Mu:     mu,
						P0:     p0,
						Q:      q,
						TruthV: tv,
					})
					idx++
				}
			}
		}
	}
	return specs
}

// BuildMiniSpecs builds a 24-cell representative grid for small mode, parity, and PLB_ORDER.
func BuildMiniSpecs() []CellSpec {
	mIdxs := []int{0, 4, 7, 11} // mu = 0, 0.2, 0.5, 0.9
	pIdxs := []int{1, 5, 9}    // p0 = 0.1, 0.5, 0.9
	qIdxs := []int{1}          // q = 0.5
	specs := make([]CellSpec, 0, 24)
	idx := 0
	for _, mi := range mIdxs {
		for _, pi := range pIdxs {
			for _, qi := range qIdxs {
				for vi, tv := range AllTruths {
					id := fmt.Sprintf("GM_M%02d_P%02d_Q%d_V%d", mi, pi, qi, tv)
					specs = append(specs, CellSpec{
						Idx:    idx,
						ID:     id,
						MuIdx:  mi,
						P0Idx:  pi,
						QIdx:   qi,
						VIdx:   vi,
						Mu:     AllMus[mi],
						P0:     AllP0s[pi],
						Q:      AllQs[qi],
						TruthV: tv,
					})
					idx++
				}
			}
		}
	}
	return specs
}

func runOneCell(sp CellSpec, lt *binom.LogFactTable, sc *paths.Scratch) CellResult {
	par := quote.NewParams(sp.Mu, sp.P0, sp.Q)
	traj := paths.EvaluateExactTrajectory(par, sp.TruthV, lt, sc)
	pb := profit.SingleTradeBreakdown(par, sp.P0)
	return CellResult{
		Spec:               sp,
		CellID:             sp.ID,
		Mu:                 sp.Mu,
		P0:                 sp.P0,
		Q:                  sp.Q,
		TruthV:             sp.TruthV,
		Params:             par,
		Traj:               traj,
		InformedGainRate:   pb.InformedGainRate,
		UninformedLossRate: pb.UninformedLossRate,
		MarketMakerProfit0: pb.MarketMakerProfit,
		IdentityDiff0:      pb.IdentityDiff,
	}
}

// RunGrid executes all specs across static strided worker goroutines and returns results sorted by CellID.
func RunGrid(specs []CellSpec, workers int) []CellResult {
	if workers < 1 {
		workers = 1
	}
	if workers > len(specs) && len(specs) > 0 {
		workers = len(specs)
	}
	lt := binom.NewLogFactTable(paths.MaxTrades)
	results := make([]CellResult, len(specs))
	var wg sync.WaitGroup
	for w := 0; w < workers; w++ {
		wg.Add(1)
		go func(wid int) {
			defer wg.Done()
			sc := paths.NewScratch()
			for i := wid; i < len(specs); i += workers {
				results[i] = runOneCell(specs[i], lt, sc)
			}
		}(w)
	}
	wg.Wait()
	sort.Slice(results, func(i, j int) bool {
		return results[i].CellID < results[j].CellID
	})
	return results
}

// ComputeGridChecksum computes canonical FNV-1a 64-bit checksum over ID-sorted cells and snapshots.
func ComputeGridChecksum(results []CellResult) string {
	h := rng.FNVOffset64
	buf := make([]byte, 0, 512)
	for i := range results {
		c := &results[i]
		buf = buf[:0]
		buf = append(buf, c.CellID...)
		buf = append(buf, ',')
		buf = rng.FormatFloatDet(buf, c.Traj.Spread0)
		buf = append(buf, ',')
		buf = rng.FormatFloatDet(buf, c.Traj.Spread300)
		buf = append(buf, ',')
		buf = rng.FormatFloatDet(buf, c.Traj.PostMean300)
		buf = append(buf, ',')
		buf = rng.FormatFloatDet(buf, c.Traj.SpreadRatio)
		buf = append(buf, ',')
		buf = rng.FormatFloatDet(buf, c.InformedGainRate)
		buf = append(buf, ',')
		buf = rng.FormatFloatDet(buf, c.UninformedLossRate)
		for k := 0; k < 10; k++ {
			s := &c.Traj.Snapshots[k]
			buf = append(buf, '|')
			buf = rng.FormatFloatDet(buf, s.Ask)
			buf = append(buf, ',')
			buf = rng.FormatFloatDet(buf, s.Bid)
			buf = append(buf, ',')
			buf = rng.FormatFloatDet(buf, s.PostMean)
		}
		buf = append(buf, '\n')
		h = rng.FNV1aUpdate(h, buf)
	}
	return fmt.Sprintf("%016x", h)
}
