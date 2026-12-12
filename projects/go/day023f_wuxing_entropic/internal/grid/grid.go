package grid

import (
	"fmt"
	"math"
	"sort"
	"strconv"
	"strings"
	"sync"
	"wuxing/internal/additive"
	"wuxing/internal/cvar"
	"wuxing/internal/dist"
	"wuxing/internal/dual"
	"wuxing/internal/entropic"
	"wuxing/internal/quad"
	"wuxing/internal/rng"
)

// LockedSeed is the deterministic PRNG seed locked in SPEC.md.
const LockedSeed uint64 = 2026121249

// Locked theta grids and CVaR parameters.
var (
	ThetaStandard = [24]float64{
		0.01, 0.02, 0.05, 0.1, 0.15, 0.2, 0.3, 0.4,
		0.5, 0.75, 1.0, 1.25, 1.5, 1.75, 2.0, 2.5,
		3.0, 3.5, 4.0, 5.0, 6.0, 7.0, 8.0, 10.0,
	}
	ThetaGauss2 = [24]float64{
		0.01, 0.02, 0.05, 0.08, 0.1, 0.15, 0.2, 0.25,
		0.3, 0.4, 0.5, 0.6, 0.75, 0.9, 1.0, 1.25,
		1.5, 1.75, 2.0, 2.25, 2.5, 2.75, 2.9, 3.0,
	}
	ThetaLow = [24]float64{
		0.01, 0.02, 0.03, 0.04, 0.05, 0.06, 0.08, 0.10,
		0.12, 0.15, 0.18, 0.20, 0.25, 0.30, 0.35, 0.40,
		0.45, 0.50, 0.55, 0.60, 0.65, 0.70, 0.75, 0.80,
	}
	ThetaAddStd = [12]float64{0.05, 0.1, 0.2, 0.3, 0.4, 0.5, 0.6, 0.75, 1.0, 1.5, 2.0, 3.0}
	ThetaAddGam = [12]float64{0.05, 0.08, 0.10, 0.15, 0.20, 0.25, 0.30, 0.40, 0.50, 0.60, 0.70, 0.75}
	AddDistKeys = [8]string{"gauss_10", "gauss_20", "unif_1", "unif_4", "bern_005", "bern_030", "gamma_2", "const_3"}
	CVarSigmas  = [3]float64{0.5, 1.0, 2.0}
	CVarAlphas  = [3]float64{0.90, 0.95, 0.99}
	TailBounds  = [3]float64{10.0, 20.0, 40.0}
)

// CellKind identifies base, additive, cvar_cross, or heavy_tail cells.
type CellKind string

const (
	KindBase      CellKind = "base"
	KindAdditive  CellKind = "additive"
	KindCVarCross CellKind = "cvar_cross"
	KindHeavyTail CellKind = "heavy_tail"
)

// CellSpec defines one cell in the 756-cell Wuxing grid.
type CellSpec struct {
	CellID    string
	CellIdx   int
	Kind      CellKind
	DistIdx   int
	DistSpec  dist.Spec
	PairIdx   int
	PairSpec1 dist.Spec
	PairSpec2 dist.Spec
	ThetaIdx  int
	Theta     float64
	Sigma     float64
	Alpha     float64
	TailB     float64
}

// CellResult holds evaluated metrics for one CellSpec.
type CellResult struct {
	CellID          string
	CellIdx         int
	Kind            CellKind
	DistKey         string
	Family          dist.Family
	PairKey         string
	ThetaIdx        int
	Theta           float64
	Rho             float64
	MeanLoss        float64
	Excess          float64
	ClosedForm      float64
	ClosedErr       float64
	TiltedMean      float64
	KLTerm          float64
	DualGap         float64
	DualRandomMax   float64
	WeightSumErr    float64
	Rho1            float64
	Rho2            float64
	AddErr          float64
	CVarClosed      float64
	CVarNum         float64
	ThetaStarBisect float64
	ThetaStarClosed float64
	Sigma           float64
	Alpha           float64
	TailB           float64
	HasClosed       bool
	HasEssSup       bool
	EssSup          float64
	HasNaNInf       bool
}

func thetaListForGroup(grp string) [24]float64 {
	switch grp {
	case "gauss2":
		return ThetaGauss2
	case "low":
		return ThetaLow
	default:
		return ThetaStandard
	}
}

// BuildFullSpecs constructs all 756 locked cells (408 base + 336 additive + 9 cvar_cross + 3 heavy_tail).
func BuildFullSpecs() []CellSpec {
	all17 := dist.All17()
	byKey := make(map[string]dist.Spec, len(all17))
	for _, s := range all17 {
		byKey[s.Key] = s
	}

	specs := make([]CellSpec, 0, 756)
	idx := 0

	// 408 base cells
	for di, sp := range all17 {
		thList := thetaListForGroup(sp.ThetaGroup)
		for ti, th := range thList {
			specs = append(specs, CellSpec{
				CellID:   fmt.Sprintf("WX_B_D%02d_T%02d", di, ti),
				CellIdx:  idx,
				Kind:     KindBase,
				DistIdx:  di,
				DistSpec: sp,
				ThetaIdx: ti,
				Theta:    th,
			})
			idx++
		}
	}

	// 336 additive cells (28 pairs x 12 theta)
	pairIdx := 0
	for i := 0; i < len(AddDistKeys); i++ {
		for j := i + 1; j < len(AddDistKeys); j++ {
			s1 := byKey[AddDistKeys[i]]
			s2 := byKey[AddDistKeys[j]]
			thList := ThetaAddStd
			if s1.Family == dist.FamGamma || s2.Family == dist.FamGamma {
				thList = ThetaAddGam
			}
			for ti, th := range thList {
				specs = append(specs, CellSpec{
					CellID:    fmt.Sprintf("WX_A_P%02d_T%02d", pairIdx, ti),
					CellIdx:   idx,
					Kind:      KindAdditive,
					PairIdx:   pairIdx,
					PairSpec1: s1,
					PairSpec2: s2,
					ThetaIdx:  ti,
					Theta:     th,
				})
				idx++
			}
			pairIdx++
		}
	}

	// 9 Gaussian CVaR crossing cells
	for si, sig := range CVarSigmas {
		for ai, alp := range CVarAlphas {
			specs = append(specs, CellSpec{
				CellID:  fmt.Sprintf("WX_C_S%d_A%d", si, ai),
				CellIdx: idx,
				Kind:    KindCVarCross,
				Sigma:   sig,
				Alpha:   alp,
			})
			idx++
		}
	}

	// 3 heavy-tail truncated-t cells at theta = 0.5
	for bi, bVal := range TailBounds {
		sp := byKey[fmt.Sprintf("t3_%d", int(bVal))]
		specs = append(specs, CellSpec{
			CellID:   fmt.Sprintf("WX_T_B%d", bi),
			CellIdx:  idx,
			Kind:     KindHeavyTail,
			DistSpec: sp,
			Theta:    0.5,
			TailB:    bVal,
		})
		idx++
	}

	return specs
}

// BuildMiniSpecs returns an 18-cell subset for small mode, parity checks, and A10.
func BuildMiniSpecs() []CellSpec {
	full := BuildFullSpecs()
	indices := []int{0, 23, 24, 72, 144, 216, 312, 336, 408, 450, 520, 620, 744, 748, 752, 753, 754, 755}
	mini := make([]CellSpec, 0, len(indices))
	for _, idx := range indices {
		mini = append(mini, full[idx])
	}
	return mini
}

// FormatFloatDet formats a float64 deterministically (9 significant digits).
func FormatFloatDet(v float64) string {
	if math.IsNaN(v) {
		return "NaN"
	}
	if math.IsInf(v, 1) {
		return "Inf"
	}
	if math.IsInf(v, -1) {
		return "-Inf"
	}
	if v == 0.0 {
		return "0.000000000e+00"
	}
	return strconv.FormatFloat(v, 'e', 9, 64)
}

func evalCell(sp CellSpec) CellResult {
	cr := CellResult{
		CellID:    sp.CellID,
		CellIdx:   sp.CellIdx,
		Kind:      sp.Kind,
		ThetaIdx:  sp.ThetaIdx,
		Theta:     sp.Theta,
		Sigma:     sp.Sigma,
		Alpha:     sp.Alpha,
		TailB:     sp.TailB,
	}

	switch sp.Kind {
	case KindBase, KindHeavyTail:
		cr.DistKey = sp.DistSpec.Key
		cr.Family = sp.DistSpec.Family
		cr.HasClosed = sp.DistSpec.HasClosed
		cr.HasEssSup = sp.DistSpec.HasEssSup
		cr.EssSup = sp.DistSpec.EssSup

		m, wErr := quad.BuildMeasure(sp.DistSpec, sp.Theta, quad.NumSimpsonNodes)
		rho, meanLoss, tiltedMean, hasNaN := entropic.Eval(m, sp.Theta)
		dualVal, klTerm := dual.EvalOptimal(m, sp.Theta)
		cr.WeightSumErr = wErr
		cr.Rho = rho
		cr.MeanLoss = meanLoss
		cr.Excess = rho - meanLoss
		cr.TiltedMean = tiltedMean
		cr.KLTerm = klTerm
		cr.DualGap = math.Abs(dualVal - rho)
		cr.HasNaNInf = hasNaN

		if sp.DistSpec.HasClosed {
			cf, ok := dist.ClosedFormRho(sp.DistSpec, sp.Theta)
			if ok {
				cr.ClosedForm = cf
				cr.ClosedErr = math.Abs(rho - cf)
			}
		}
		if sp.Kind == KindBase && sp.CellIdx%4 == 0 {
			rDual := rng.New(LockedSeed ^ uint64(sp.CellIdx+1)*0x9e3779b97f4a7c15)
			cr.DualRandomMax = dual.RandomDualMax(m, sp.Theta, 500, rDual)
		}

	case KindAdditive:
		cr.PairKey = sp.PairSpec1.Key + "+" + sp.PairSpec2.Key
		rhoSum, r1, r2, addErr, hasNaN := additive.EvalPairConvolution(sp.PairSpec1, sp.PairSpec2, sp.Theta)
		cr.Rho = rhoSum
		cr.Rho1 = r1
		cr.Rho2 = r2
		cr.AddErr = addErr
		cr.HasNaNInf = hasNaN

	case KindCVarCross:
		thBis, thCls, cvCls := cvar.SolveGaussianThetaStar(sp.Sigma, sp.Alpha)
		// Trapezoidal Gaussian grid avoids Simpson [4,2] weight oscillation at the VaR_alpha cutoff
		const nTrap = 32001
		xMin, xMax := -8.5*sp.Sigma, 8.5*sp.Sigma
		h := (xMax - xMin) / float64(nTrap-1)
		xs := make([]float64, nTrap)
		ws := make([]float64, nTrap)
		wSum := 0.0
		gSpec := dist.Spec{Family: dist.FamGauss, Param1: sp.Sigma}
		for j := 0; j < nTrap; j++ {
			x := xMin + float64(j)*h
			xs[j] = x
			wt := h * dist.PDF(gSpec, x)
			if j == 0 || j == nTrap-1 {
				wt *= 0.5
			}
			ws[j] = wt
			wSum += wt
		}
		for j := 0; j < nTrap; j++ {
			ws[j] /= wSum
		}
		cvNum := cvar.NumericalFromSorted(quad.DiscreteMeasure{X: xs, W: ws}, sp.Alpha)
		cr.CVarClosed = cvCls
		cr.CVarNum = cvNum
		cr.ThetaStarBisect = thBis
		cr.ThetaStarClosed = thCls
	}

	return cr
}

// RunGrid executes cells in parallel with static worker partitioning and sorts by CellID.
func RunGrid(specs []CellSpec, workers int) []CellResult {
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
			for i := wid; i < len(specs); i += workers {
				results[i] = evalCell(specs[i])
			}
		}(w)
	}
	wg.Wait()

	sort.Slice(results, func(i, j int) bool {
		return results[i].CellID < results[j].CellID
	})
	return results
}

// ComputeGridChecksum computes a canonical 64-bit FNV-1a checksum over ID-sorted cell results.
func ComputeGridChecksum(cells []CellResult) string {
	sorted := make([]CellResult, len(cells))
	copy(sorted, cells)
	sort.Slice(sorted, func(i, j int) bool {
		return sorted[i].CellID < sorted[j].CellID
	})

	const offset64 uint64 = 14695981039346656037
	const prime64 uint64 = 1099511628211
	h := offset64
	writeStr := func(s string) {
		for i := 0; i < len(s); i++ {
			h ^= uint64(s[i])
			h *= prime64
		}
		h ^= uint64('\n')
		h *= prime64
	}

	var sb strings.Builder
	for _, c := range sorted {
		sb.Reset()
		sb.WriteString(c.CellID)
		sb.WriteByte('|')
		switch c.Kind {
		case KindBase, KindHeavyTail:
			sb.WriteString(FormatFloatDet(c.Rho))
			sb.WriteByte('|')
			sb.WriteString(FormatFloatDet(c.MeanLoss))
			sb.WriteByte('|')
			sb.WriteString(FormatFloatDet(c.DualGap))
			sb.WriteByte('|')
			sb.WriteString(FormatFloatDet(c.DualRandomMax))
		case KindAdditive:
			sb.WriteString(FormatFloatDet(c.Rho))
			sb.WriteByte('|')
			sb.WriteString(FormatFloatDet(c.Rho1))
			sb.WriteByte('|')
			sb.WriteString(FormatFloatDet(c.Rho2))
		case KindCVarCross:
			sb.WriteString(FormatFloatDet(c.CVarClosed))
			sb.WriteByte('|')
			sb.WriteString(FormatFloatDet(c.ThetaStarBisect))
		}
		writeStr(sb.String())
	}
	return fmt.Sprintf("%016x", h)
}
