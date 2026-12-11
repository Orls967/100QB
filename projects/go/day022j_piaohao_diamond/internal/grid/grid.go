package grid

import (
	"fmt"
	"math"
	"piaohao/internal/bank"
	"piaohao/internal/branches"
	"piaohao/internal/equilibrium"
	"piaohao/internal/mixed"
	"piaohao/internal/regime"
	"piaohao/internal/rng"
	"piaohao/internal/sunspot"
	"sort"
	"strings"
	"sync"
)

const LockedSeed uint64 = 2026121132

var (
	AllNs  = []int{4, 6, 8, 10, 12, 14, 16, 18, 20}
	AllC1s = []float64{1, 1.02, 1.05, 1.1, 1.15, 1.2, 1.3, 1.4, 1.5, 1.75, 2}
	AllRs  = []float64{1.05, 1.1, 1.2, 1.3, 1.5, 1.75, 2, 2.5, 3, 4, 5}
	AllLs  = []float64{0.2, 0.3, 0.4, 0.5, 0.6, 0.7, 0.8, 0.9, 1.0}
	AllPis = []float64{0.05, 0.1, 0.2, 0.3, 0.4, 0.5}
)

// CellSpec defines one of the 9,801 bank contract cells.
type CellSpec struct {
	Idx  int
	ID   string
	NIdx int
	CIdx int
	RIdx int
	LIdx int
	C    bank.Contract
}

// ConfigRow holds one of the 117,612 (cell, n_e) configuration results.
type ConfigRow struct {
	CfgID          string
	CellID         string
	N              int
	NE             int
	NP             int
	CapW           int
	EqClass        branches.BranchID
	StrictCounts   []int
	StrictStr      string
	HasNoRunStrict bool
	HasRunStrict   bool
	MixedBranch    branches.BranchID
	MixedRoots     int
	MixedMaxResid  float64
	MixedSignMatch bool
	EnumMismatch   bool
	ClosedFormErr  bool
	MaxResourceErr float64
}

// CellResult holds aggregated metrics for one contract cell.
type CellResult struct {
	Spec               CellSpec
	CapW               int
	CapWErr            int
	Regime             branches.BranchID
	NStrictMin         int
	NStrictMax         int
	FracUniqNoRun      float64
	FracUniqRun        float64
	FracMulti          float64
	FracNoneStrict     float64
	FracFullRunStrict  float64
	MixedRootsTotal    int
	Sunspots           [6]sunspot.Outcome
	Configs            []ConfigRow
}

// BuildFullSpecs returns all 9 x 11 x 11 x 9 = 9,801 contract cells.
func BuildFullSpecs() []CellSpec {
	specs := make([]CellSpec, 0, 9801)
	idx := 0
	for ni, n := range AllNs {
		for ci, c1 := range AllC1s {
			for ri, r := range AllRs {
				for li, l := range AllLs {
					id := fmt.Sprintf("N%02d_C%02d_R%02d_L%02d", n, ci, ri, li)
					specs = append(specs, CellSpec{
						Idx:  idx,
						ID:   id,
						NIdx: ni,
						CIdx: ci,
						RIdx: ri,
						LIdx: li,
						C:    bank.Contract{N: n, C1: c1, R: r, L: l},
					})
					idx++
				}
			}
		}
	}
	return specs
}

// BuildMiniSpecs returns a 27-cell subset for fast parity and race testing.
func BuildMiniSpecs() []CellSpec {
	all := BuildFullSpecs()
	mini := make([]CellSpec, 0, 27)
	for i := 0; i < len(all); i += 363 {
		mini = append(mini, all[i])
	}
	return mini
}

func formatIntSet(xs []int) string {
	if len(xs) == 0 {
		return "{}"
	}
	parts := make([]string, len(xs))
	for i, v := range xs {
		parts[i] = fmt.Sprintf("%d", v)
	}
	return "{" + strings.Join(parts, ";") + "}"
}

func equalIntSlice(a, b []int) bool {
	if len(a) != len(b) {
		return false
	}
	for i := range a {
		if a[i] != b[i] {
			return false
		}
	}
	return true
}

func runCell(spec CellSpec, tr *branches.Tracker, diffBuf, binomBuf []float64) CellResult {
	c := spec.C
	capW := bank.CapacityW(c)
	capWInt := bank.CapacityWInteger(c)
	capWErr := capW - capWInt
	if capWErr < 0 {
		capWErr = -capWErr
	}

	reg := regime.ClassifyRegime(capW, c.N)
	tr.Hit(reg, spec.ID, spec.Idx)

	cfgsOut := make([]equilibrium.ConfigOutcome, c.N)
	cfgRows := make([]ConfigRow, c.N)

	minStrict := c.N + 1
	maxStrict := 0
	cUniqNoRun, cUniqRun, cMulti, cNoneStrict, cFullRun := 0, 0, 0, 0, 0
	mixedRootsTot := 0

	for ne := 0; ne < c.N; ne++ {
		cfgID := fmt.Sprintf("%s_ne%02d", spec.ID, ne)
		orderIdx := spec.Idx*25 + ne

		out := equilibrium.ClassifyConfig(c, capW, ne, cfgID, orderIdx, tr)
		cfgsOut[ne] = out

		mx := mixed.SolveMixed(c, capW, ne, cfgID, orderIdx, tr, diffBuf, binomBuf)
		mixedRootsTot += len(mx.Roots)

		// A4: closed-form run(N) >= wait(N-1) and wait(ne) >= run(ne+1)
		np := c.N - ne
		rwN, _ := bank.RunPayoff(c, c.N, capW)
		wm1, _ := bank.WaitPayoff(c, c.N-1, capW)
		closedFullRunWeak := np == 0 || rwN >= wm1-equilibrium.StrictMargin
		ww0, _ := bank.WaitPayoff(c, ne, capW)
		rp1, _ := bank.RunPayoff(c, ne+1, capW)
		closedNoRunWeak := np == 0 || ww0 >= rp1-equilibrium.StrictMargin

		hasWeakFull := false
		hasWeakNoRun := false
		for _, k := range out.WeakCounts {
			if k == np {
				hasWeakFull = true
			}
			if k == 0 {
				hasWeakNoRun = true
			}
		}
		closedErr := (closedFullRunWeak != hasWeakFull) || (closedNoRunWeak != hasWeakNoRun)

		// A3 / H1: Full 2^{n_p} enumeration for N <= 8
		enumMismatch := false
		if c.N <= 8 {
			es, ew, _, _ := equilibrium.EnumerateProfiles2N(c, capW, ne)
			if !equalIntSlice(es, out.StrictCounts) || !equalIntSlice(ew, out.WeakCounts) {
				enumMismatch = true
			}
		}

		ns := len(out.StrictCounts)
		if ns < minStrict {
			minStrict = ns
		}
		if ns > maxStrict {
			maxStrict = ns
		}
		switch out.EqClass {
		case branches.EQ_UNIQ_NORUN:
			cUniqNoRun++
		case branches.EQ_UNIQ_RUN:
			cUniqRun++
		case branches.EQ_MULTI:
			cMulti++
		case branches.EQ_NONE_STRICT:
			cNoneStrict++
		}
		if out.HasRunStrict {
			cFullRun++
		}

		cfgRows[ne] = ConfigRow{
			CfgID:          cfgID,
			CellID:         spec.ID,
			N:              c.N,
			NE:             ne,
			NP:             np,
			CapW:           capW,
			EqClass:        out.EqClass,
			StrictCounts:   out.StrictCounts,
			StrictStr:      formatIntSet(out.StrictCounts),
			HasNoRunStrict: out.HasNoRunStrict,
			HasRunStrict:   out.HasRunStrict,
			MixedBranch:    mx.Branch,
			MixedRoots:     len(mx.Roots),
			MixedMaxResid:  mx.MaxResid,
			MixedSignMatch: len(mx.Roots) == mx.SignChanges,
			EnumMismatch:   enumMismatch,
			ClosedFormErr:  closedErr,
			MaxResourceErr: out.MaxResourceErr,
		}
	}

	var suns [6]sunspot.Outcome
	for piIdx, pi := range AllPis {
		suns[piIdx] = sunspot.Evaluate(c, capW, pi, cfgsOut, spec.ID, spec.Idx, tr, binomBuf)
	}

	invN := 1.0 / float64(c.N)
	return CellResult{
		Spec:              spec,
		CapW:              capW,
		CapWErr:           capWErr,
		Regime:            reg,
		NStrictMin:        minStrict,
		NStrictMax:        maxStrict,
		FracUniqNoRun:     float64(cUniqNoRun) * invN,
		FracUniqRun:       float64(cUniqRun) * invN,
		FracMulti:         float64(cMulti) * invN,
		FracNoneStrict:    float64(cNoneStrict) * invN,
		FracFullRunStrict: float64(cFullRun) * invN,
		MixedRootsTotal:   mixedRootsTot,
		Sunspots:          suns,
		Configs:           cfgRows,
	}
}

// RunGrid executes specs in parallel across workers and returns results ordered by cell ID.
// If shuffleSeed != 0, the execution order is shuffled via SplitMix64->xoshiro256++ and sorted back by Spec.Idx.
func RunGrid(specs []CellSpec, workers int, shuffleSeed uint64) ([]CellResult, []branches.Entry) {
	if workers < 1 {
		workers = 1
	}
	if workers > len(specs) && len(specs) > 0 {
		workers = len(specs)
	}

	order := make([]int, len(specs))
	for i := range order {
		order[i] = i
	}
	if shuffleSeed != 0 {
		prng := rng.New(shuffleSeed)
		for i := len(order) - 1; i > 0; i-- {
			j := prng.Intn(i + 1)
			order[i], order[j] = order[j], order[i]
		}
	}

	results := make([]CellResult, len(specs))
	trackers := make([]branches.Tracker, workers)
	for i := range trackers {
		trackers[i] = branches.NewTracker()
	}

	var wg sync.WaitGroup
	for w := 0; w < workers; w++ {
		wg.Add(1)
		go func(wid int) {
			defer wg.Done()
			diffBuf := make([]float64, 25)
			binomBuf := make([]float64, 25)
			for pos := wid; pos < len(order); pos += workers {
				idx := order[pos]
				results[pos] = runCell(specs[idx], &trackers[wid], diffBuf, binomBuf)
			}
		}(w)
	}
	wg.Wait()

	sort.Slice(results, func(i, j int) bool {
		return results[i].Spec.Idx < results[j].Spec.Idx
	})
	_ = math.Abs(0)
	return results, branches.MergeTrackers(trackers)
}

// ComputeGridChecksum returns canonical FNV-1a 64-bit checksum over ordered cells.
func ComputeGridChecksum(results []CellResult) string {
	h := rng.FNVOffset64
	for _, r := range results {
		line := fmt.Sprintf("%s,%d,%s,%d,%d,%s,%s,%s,%s,%s,%d,%s,%s,%s,%s,%s,%s\n",
			r.Spec.ID, r.CapW, branches.BranchNames[r.Regime],
			r.NStrictMin, r.NStrictMax,
			rng.FormatFloatDet(r.FracUniqNoRun),
			rng.FormatFloatDet(r.FracUniqRun),
			rng.FormatFloatDet(r.FracMulti),
			rng.FormatFloatDet(r.FracNoneStrict),
			rng.FormatFloatDet(r.FracFullRunStrict),
			r.MixedRootsTotal,
			rng.FormatFloatDet(r.Sunspots[0].V0),
			rng.FormatFloatDet(r.Sunspots[2].V0),
			rng.FormatFloatDet(r.Sunspots[5].V0),
			rng.FormatFloatDet(r.Sunspots[0].SStar),
			rng.FormatFloatDet(r.Sunspots[2].SStar),
			rng.FormatFloatDet(r.Sunspots[5].SStar),
		)
		h = rng.FNV1a64(h, []byte(line))
	}
	return fmt.Sprintf("%016x", h)
}
