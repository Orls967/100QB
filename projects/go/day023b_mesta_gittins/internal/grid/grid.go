package grid

import (
	"fmt"
	"math"
	"mesta/internal/beta"
	"mesta/internal/gittins"
	"mesta/internal/policy"
	"mesta/internal/rng"
	"mesta/internal/twoarm"
	"sort"
	"sync"
)

// LockedSeed is the fixed PRNG seed locked in SPEC.md.
const LockedSeed uint64 = 2026121250

// LockedMaxSF is the maximum s+f = 36 for the 703-state index grid.
const LockedMaxSF = 36

// LockedHorizons defines the 3 horizons N in {24, 30, 36} for policy cells.
var LockedHorizons = [3]int{24, 30, 36}

// IndexCellSpec identifies one of the 16,872 index grid cells.
type IndexCellSpec struct {
	Idx      int
	ID       string
	BetaIdx  int
	PriorIdx int
	Beta     float64
	Prior    beta.Prior
	S        int
	F        int
	Depth    int
}

// IndexCellResult stores the calibrated Gittins index and diagnostics for one index cell.
type IndexCellResult struct {
	Spec      IndexCellSpec
	CellID    string
	Beta      float64
	PriorCode string
	PriorA    float64
	PriorB    float64
	S         int
	F         int
	Nu        float64
	PostMean  float64
	Bonus     float64
	Iters     int
	Depth     int
	TailBound float64
	HasNaNInf bool
}

// PolicyCellSpec identifies one of the 432 ordered two-arm policy cells.
type PolicyCellSpec struct {
	Idx       int
	ID        string
	BetaIdx   int
	Prior1Idx int
	Prior2Idx int
	Horizon   int
	Beta      float64
	Prior1    beta.Prior
	Prior2    beta.Prior
}

// PolicyCellResult stores exact V*, V_Gi, V_Gr, gaps, and tie-broken root pulls.
type PolicyCellResult struct {
	Spec        PolicyCellSpec
	CellID      string
	Beta        float64
	Prior1Code  string
	Prior2Code  string
	Horizon     int
	VOpt        float64
	VGittins    float64
	VGreedy     float64
	GapGi       float64
	GapGr       float64
	FirstPullGi int
	FirstPullGr int
	NStates     int
	MaxProbErr  float64
	HasNaNInf   bool
}

// NuLookupTable holds precomputed Gittins indices [betaIdx][priorIdx][s*37 + f] for O(1) lookup.
type NuLookupTable struct {
	Stride int
	Data   [4][6][]float64
}

// BuildFullIndexSpecs builds the 16,872 index cells (4 betas * 6 priors * 703 states s+f<=36).
func BuildFullIndexSpecs() []IndexCellSpec {
	specs := make([]IndexCellSpec, 0, 16872)
	idx := 0
	for bi, disc := range gittins.LockedBetas {
		depth := gittins.LockedDepths[bi]
		for pi, pr := range beta.LockedPriors {
			for s := 0; s <= LockedMaxSF; s++ {
				for f := 0; s+f <= LockedMaxSF; f++ {
					id := fmt.Sprintf("IDX_B%d_P%d_S%02d_F%02d", bi, pi, s, f)
					specs = append(specs, IndexCellSpec{
						Idx:      idx,
						ID:       id,
						BetaIdx:  bi,
						PriorIdx: pi,
						Beta:     disc,
						Prior:    pr,
						S:        s,
						F:        f,
						Depth:    depth,
					})
					idx++
				}
			}
		}
	}
	return specs
}

// BuildFullPolicySpecs builds the 432 policy cells (4 betas * 6*6 ordered prior pairs * 3 horizons).
func BuildFullPolicySpecs() []PolicyCellSpec {
	specs := make([]PolicyCellSpec, 0, 432)
	idx := 0
	for bi, disc := range gittins.LockedBetas {
		for p1i, p1 := range beta.LockedPriors {
			for p2i, p2 := range beta.LockedPriors {
				for _, h := range LockedHorizons {
					id := fmt.Sprintf("POL_B%d_P%d_Q%d_N%02d", bi, p1i, p2i, h)
					specs = append(specs, PolicyCellSpec{
						Idx:       idx,
						ID:        id,
						BetaIdx:   bi,
						Prior1Idx: p1i,
						Prior2Idx: p2i,
						Horizon:   h,
						Beta:      disc,
						Prior1:    p1,
						Prior2:    p2,
					})
					idx++
				}
			}
		}
	}
	return specs
}

// BuildMiniGrids constructs a representative mini subset (48 index cells + 16 policy cells at N=18)
// for --mode small, --check-parity, PLB_ORDER, and in-run K14 parity.
func BuildMiniGrids() ([]IndexCellSpec, []PolicyCellSpec) {
	idxSpecs := make([]IndexCellSpec, 0, 48)
	idx := 0
	for _, bi := range []int{0, 1, 2, 3} {
		disc := gittins.LockedBetas[bi]
		depth := gittins.LockedDepths[bi]
		for _, pi := range []int{0, 1, 2} {
			pr := beta.LockedPriors[pi]
			for _, sf := range [][2]int{{0, 0}, {1, 0}, {0, 1}, {3, 2}} {
				s, f := sf[0], sf[1]
				id := fmt.Sprintf("IDX_B%d_P%d_S%02d_F%02d", bi, pi, s, f)
				idxSpecs = append(idxSpecs, IndexCellSpec{
					Idx:      idx,
					ID:       id,
					BetaIdx:  bi,
					PriorIdx: pi,
					Beta:     disc,
					Prior:    pr,
					S:        s,
					F:        f,
					Depth:    depth,
				})
				idx++
			}
		}
	}

	polSpecs := make([]PolicyCellSpec, 0, 16)
	pIdx := 0
	for _, bi := range []int{1, 3} {
		disc := gittins.LockedBetas[bi]
		for _, p1i := range []int{0, 1} {
			for _, p2i := range []int{0, 2, 4, 5} {
				id := fmt.Sprintf("POL_B%d_P%d_Q%d_N%02d", bi, p1i, p2i, 18)
				polSpecs = append(polSpecs, PolicyCellSpec{
					Idx:       pIdx,
					ID:        id,
					BetaIdx:   bi,
					Prior1Idx: p1i,
					Prior2Idx: p2i,
					Horizon:   18,
					Beta:      disc,
					Prior1:    beta.LockedPriors[p1i],
					Prior2:    beta.LockedPriors[p2i],
				})
				pIdx++
			}
		}
	}
	return idxSpecs, polSpecs
}

func runOneIndexCell(sp IndexCellSpec, sc *gittins.Scratch) IndexCellResult {
	nu := gittins.CalibrateIndex(sp.Prior.A, sp.Prior.B, sp.S, sp.F, sp.Beta, sp.Depth, sc)
	m := beta.PosteriorMean(sp.Prior.A, sp.Prior.B, sp.S, sp.F)
	tail := math.Pow(sp.Beta, float64(sp.Depth))
	bad := math.IsNaN(nu) || math.IsInf(nu, 0) || math.IsNaN(m) || m <= 0 || m >= 1 || nu < 0 || nu > 1
	return IndexCellResult{
		Spec:      sp,
		CellID:    sp.ID,
		Beta:      sp.Beta,
		PriorCode: sp.Prior.Code,
		PriorA:    sp.Prior.A,
		PriorB:    sp.Prior.B,
		S:         sp.S,
		F:         sp.F,
		Nu:        nu,
		PostMean:  m,
		Bonus:     nu - m,
		Iters:     gittins.BisectionIters,
		Depth:     sp.Depth,
		TailBound: tail,
		HasNaNInf: bad,
	}
}

// RunIndexGrid computes Gittins indices across static strided workers and sorts canonically by CellID.
func RunIndexGrid(specs []IndexCellSpec, workers int) []IndexCellResult {
	if workers < 1 {
		workers = 1
	}
	if workers > len(specs) && len(specs) > 0 {
		workers = len(specs)
	}
	res := make([]IndexCellResult, len(specs))
	var wg sync.WaitGroup
	for w := 0; w < workers; w++ {
		wg.Add(1)
		go func(wid int) {
			defer wg.Done()
			sc := gittins.NewScratch(140)
			for i := wid; i < len(specs); i += workers {
				res[i] = runOneIndexCell(specs[i], sc)
			}
		}(w)
	}
	wg.Wait()
	sort.Slice(res, func(i, j int) bool {
		return res[i].CellID < res[j].CellID
	})
	return res
}

// BuildNuLookupTable populates O(1) index lookup tables from calibrated index cell results.
func BuildNuLookupTable(idxResults []IndexCellResult) NuLookupTable {
	stride := LockedMaxSF + 1
	var tbl NuLookupTable
	tbl.Stride = stride
	for bi := 0; bi < 4; bi++ {
		for pi := 0; pi < 6; pi++ {
			tbl.Data[bi][pi] = make([]float64, stride*stride)
		}
	}
	for i := range idxResults {
		r := &idxResults[i]
		tbl.Data[r.Spec.BetaIdx][r.Spec.PriorIdx][r.S*stride+r.F] = r.Nu
	}
	return tbl
}

// EnsureNuTableForMini calibrates any missing (s, f) up to maxN for mini policy evaluations.
func EnsureNuTableForMini(maxN, workers int) NuLookupTable {
	stride := LockedMaxSF + 1
	var tbl NuLookupTable
	tbl.Stride = stride
	specs := make([]IndexCellSpec, 0, 4*6*(maxN+1)*(maxN+2)/2)
	idx := 0
	for bi, disc := range gittins.LockedBetas {
		depth := gittins.LockedDepths[bi]
		for pi, pr := range beta.LockedPriors {
			for s := 0; s < maxN; s++ {
				for f := 0; s+f < maxN; f++ {
					specs = append(specs, IndexCellSpec{
						Idx:      idx,
						ID:       fmt.Sprintf("IDX_B%d_P%d_S%02d_F%02d", bi, pi, s, f),
						BetaIdx:  bi,
						PriorIdx: pi,
						Beta:     disc,
						Prior:    pr,
						S:        s,
						F:        f,
						Depth:    depth,
					})
					idx++
				}
			}
		}
	}
	res := RunIndexGrid(specs, workers)
	return BuildNuLookupTable(res)
}

// RunPolicyGrid evaluates all two-arm policy cells across static strided workers and sorts by CellID.
func RunPolicyGrid(specs []PolicyCellSpec, tbl *NuLookupTable, workers int) []PolicyCellResult {
	if workers < 1 {
		workers = 1
	}
	if workers > len(specs) && len(specs) > 0 {
		workers = len(specs)
	}
	res := make([]PolicyCellResult, len(specs))
	var wg sync.WaitGroup
	for w := 0; w < workers; w++ {
		wg.Add(1)
		go func(wid int) {
			defer wg.Done()
			sc := twoarm.NewScratch(LockedMaxSF)
			for i := wid; i < len(specs); i += workers {
				sp := specs[i]
				nu1 := tbl.Data[sp.BetaIdx][sp.Prior1Idx]
				nu2 := tbl.Data[sp.BetaIdx][sp.Prior2Idx]
				ev := twoarm.EvaluateExact(sp.Prior1, sp.Prior2, sp.Beta, sp.Horizon, nu1, nu2, tbl.Stride, sc)
				dec := policy.DecideFirstPull(sp.Prior1, sp.Prior2, nu1[0], nu2[0])
				res[i] = PolicyCellResult{
					Spec:        sp,
					CellID:      sp.ID,
					Beta:        sp.Beta,
					Prior1Code:  sp.Prior1.Code,
					Prior2Code:  sp.Prior2.Code,
					Horizon:     sp.Horizon,
					VOpt:        ev.VOpt,
					VGittins:    ev.VGittins,
					VGreedy:     ev.VGreedy,
					GapGi:       ev.GapGi,
					GapGr:       ev.GapGr,
					FirstPullGi: dec.PullGi,
					FirstPullGr: dec.PullGr,
					NStates:     ev.NStates,
					MaxProbErr:  ev.MaxProbErr,
					HasNaNInf:   ev.HasNaNInf,
				}
			}
		}(w)
	}
	wg.Wait()
	sort.Slice(res, func(i, j int) bool {
		return res[i].CellID < res[j].CellID
	})
	return res
}

// ComputeGridChecksum computes canonical FNV-1a 64-bit checksum over ID-sorted index & policy results.
func ComputeGridChecksum(idxRes []IndexCellResult, polRes []PolicyCellResult) string {
	h := rng.FNVOffset64
	buf := make([]byte, 0, 256)
	for i := range idxRes {
		r := &idxRes[i]
		buf = buf[:0]
		buf = append(buf, r.CellID...)
		buf = append(buf, ',')
		buf = rng.FormatFloatDet(buf, r.Nu)
		buf = append(buf, ',')
		buf = rng.FormatFloatDet(buf, r.PostMean)
		buf = append(buf, ',')
		buf = rng.FormatFloatDet(buf, r.Bonus)
		buf = append(buf, '\n')
		h = rng.FNV1aUpdate(h, buf)
	}
	for i := range polRes {
		p := &polRes[i]
		buf = buf[:0]
		buf = append(buf, p.CellID...)
		buf = append(buf, ',')
		buf = rng.FormatFloatDet(buf, p.VOpt)
		buf = append(buf, ',')
		buf = rng.FormatFloatDet(buf, p.VGittins)
		buf = append(buf, ',')
		buf = rng.FormatFloatDet(buf, p.VGreedy)
		buf = append(buf, ',')
		buf = rng.FormatFloatDet(buf, p.GapGi)
		buf = append(buf, ',')
		buf = rng.FormatFloatDet(buf, p.GapGr)
		buf = append(buf, '\n')
		h = rng.FNV1aUpdate(h, buf)
	}
	return fmt.Sprintf("%016x", h)
}
