package grid

import (
	"fmt"
	"math"
	"sort"
	"strconv"
	"strings"
	"sync"
	"tulou/internal/bms"
	"tulou/internal/mixing"
	"tulou/internal/portfolio"
	"tulou/internal/quad"
	"tulou/internal/stationary"
)

// LockedSeed is the deterministic PRNG seed locked in SPEC.md.
const LockedSeed uint64 = 2026121237

// Locked parameter grids.
var (
	AllS  = [3]int{5, 9, 14}
	AllK  = [4]int{1, 2, 3, 4}
	AllA  = [3]float64{0.5, 1.0, 3.0}
	AllM  = [2]float64{0.08, 0.15}
	NumLambda = 40
)

// LambdaAt returns lambda_i = 0.02 + 0.58 * i / 39 for i = 0..39.
func LambdaAt(i int) float64 {
	return 0.02 + 0.58*float64(i)/39.0
}

// CellKind identifies lambda, portfolio, or k=0 placebo cells.
type CellKind string

const (
	KindLambda    CellKind = "lambda"
	KindPortfolio CellKind = "portfolio"
	KindPlacebo   CellKind = "placebo"
)

// CellSpec defines one cell in the 570-cell Tulou grid.
type CellSpec struct {
	CellID    string
	CellIdx   int
	Kind      CellKind
	S         int
	K         int
	LambdaIdx int
	Lambda    float64
	AIdx      int
	MIdx      int
	A         float64
	M         float64
}

// CellResult holds evaluated outputs for one CellSpec.
type CellResult struct {
	CellID        string
	CellIdx       int
	Kind          CellKind
	S             int
	K             int
	LambdaIdx     int
	Lambda        float64
	A             float64
	M             float64
	MeanClass     float64
	PiTop         float64
	Eta           float64
	TMix          int
	MaxTVInc      float64
	RowStochErr   float64
	StatResInf    float64
	StatSumErr    float64
	StatMinPi     float64
	PC            []float64
	RC            []float64
	R2Explained   float64
	BalanceErr    float64
	ExpSqDiff     float64
	HasNaNInf     bool
}

// BuildFullSpecs constructs all 570 locked cells (480 lambda + 72 portfolio + 18 placebo).
func BuildFullSpecs() []CellSpec {
	specs := make([]CellSpec, 0, 570)
	idx := 0
	for si, s := range AllS {
		for ki, k := range AllK {
			for li := 0; li < NumLambda; li++ {
				specs = append(specs, CellSpec{
					CellID:    fmt.Sprintf("TL_L_S%d_K%d_I%02d", si, ki, li),
					CellIdx:   idx,
					Kind:      KindLambda,
					S:         s,
					K:         k,
					LambdaIdx: li,
					Lambda:    LambdaAt(li),
				})
				idx++
			}
		}
	}
	for ai, a := range AllA {
		for mi, m := range AllM {
			for si, s := range AllS {
				for ki, k := range AllK {
					specs = append(specs, CellSpec{
						CellID:  fmt.Sprintf("TL_P_A%d_M%d_S%d_K%d", ai, mi, si, ki),
						CellIdx: idx,
						Kind:    KindPortfolio,
						S:       s,
						K:       k,
						AIdx:    ai,
						MIdx:    mi,
						A:       a,
						M:       m,
					})
					idx++
				}
			}
		}
	}
	for ai, a := range AllA {
		for mi, m := range AllM {
			for si, s := range AllS {
				specs = append(specs, CellSpec{
					CellID:  fmt.Sprintf("TL_PLB_A%d_M%d_S%d", ai, mi, si),
					CellIdx: idx,
					Kind:    KindPlacebo,
					S:       s,
					K:       0,
					AIdx:    ai,
					MIdx:    mi,
					A:       a,
					M:       m,
				})
				idx++
			}
		}
	}
	return specs
}

// BuildMiniSpecs returns an 18-cell subset for small mode, parity checks, and A10.
func BuildMiniSpecs() []CellSpec {
	full := BuildFullSpecs()
	indices := []int{0, 19, 39, 160, 179, 199, 320, 339, 359, 480, 492, 515, 551, 552, 560, 569}
	mini := make([]CellSpec, 0, len(indices))
	for _, idx := range indices {
		mini = append(mini, full[idx])
	}
	return mini
}

// BuildQuadRules precomputes the 6 Gamma-Simpson quadrature rules once for read-only sharing.
func BuildQuadRules() [3][2]quad.Rule {
	var rules [3][2]quad.Rule
	for ai, a := range AllA {
		for mi, m := range AllM {
			rules[ai][mi] = quad.BuildGammaSimpsonRule(a, m)
		}
	}
	return rules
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

func evalCell(sp CellSpec, rules *[3][2]quad.Rule, bSc *bms.Scratch, stSc *stationary.Scratch, piBuf, mixCur, mixNxt []float64) CellResult {
	cr := CellResult{
		CellID:    sp.CellID,
		CellIdx:   sp.CellIdx,
		Kind:      sp.Kind,
		S:         sp.S,
		K:         sp.K,
		LambdaIdx: sp.LambdaIdx,
		Lambda:    sp.Lambda,
		A:         sp.A,
		M:         sp.M,
	}

	if sp.Kind == KindLambda {
		dim := sp.S + 1
		bms.BuildTransitionMatrix(sp.Lambda, sp.S, sp.K, bSc)
		rowErr, badP := bms.CheckRowStochastic(bSc.P, sp.S)
		cr.RowStochErr = rowErr
		if badP {
			cr.HasNaNInf = true
		}
		if !stationary.SolveGauss(bSc.P, sp.S, piBuf, stSc) {
			cr.HasNaNInf = true
			return cr
		}
		resInf, sumErr, minPi := stationary.ResidualInfNorm(bSc.P, piBuf, sp.S)
		cr.StatResInf = resInf
		cr.StatSumErr = sumErr
		cr.StatMinPi = minPi
		meanC := 0.0
		for c := 0; c < dim; c++ {
			meanC += float64(c) * piBuf[c]
		}
		cr.MeanClass = meanC
		cr.PiTop = piBuf[sp.S]

		tMix, maxTVInc := mixing.MixingTime(bSc.P, piBuf, sp.S, mixCur, mixNxt)
		cr.TMix = tMix
		cr.MaxTVInc = maxTVInc

		eta, okEta := portfolio.EvalLoimarantaEta(sp.Lambda, sp.S, sp.K, 1e-4, bSc, stSc, piBuf)
		if !okEta || math.IsNaN(eta) || math.IsInf(eta, 0) {
			cr.HasNaNInf = true
		}
		cr.Eta = eta
		return cr
	}

	// Portfolio or k=0 placebo
	rule := rules[sp.AIdx][sp.MIdx]
	res, ok := portfolio.Evaluate(rule, sp.S, sp.K, bSc, stSc, piBuf)
	if !ok || math.IsNaN(res.R2) || math.IsInf(res.R2, 0) {
		cr.HasNaNInf = true
		return cr
	}
	cr.PC = res.PC
	cr.RC = res.RC
	cr.R2Explained = res.R2
	cr.BalanceErr = res.BalanceErr
	cr.ExpSqDiff = res.ExpSqDiff
	return cr
}

// RunGrid executes cells in parallel with static worker partitioning and sorts by CellID.
func RunGrid(specs []CellSpec, rules *[3][2]quad.Rule, workers int) []CellResult {
	if workers < 1 {
		workers = 1
	}
	if workers > len(specs) && len(specs) > 0 {
		workers = len(specs)
	}
	results := make([]CellResult, len(specs))
	const maxS = 14

	var wg sync.WaitGroup
	for w := 0; w < workers; w++ {
		wg.Add(1)
		go func(wid int) {
			defer wg.Done()
			bSc := bms.NewScratch(maxS)
			stSc := stationary.NewScratch(maxS)
			piBuf := make([]float64, maxS+1)
			mixCur := make([]float64, maxS+1)
			mixNxt := make([]float64, maxS+1)
			for i := wid; i < len(specs); i += workers {
				results[i] = evalCell(specs[i], rules, bSc, stSc, piBuf, mixCur, mixNxt)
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
		if c.Kind == KindLambda {
			sb.WriteString(FormatFloatDet(c.MeanClass))
			sb.WriteByte('|')
			sb.WriteString(FormatFloatDet(c.PiTop))
			sb.WriteByte('|')
			sb.WriteString(FormatFloatDet(c.Eta))
			sb.WriteByte('|')
			sb.WriteString(strconv.Itoa(c.TMix))
		} else {
			sb.WriteString(FormatFloatDet(c.R2Explained))
			sb.WriteByte('|')
			sb.WriteString(FormatFloatDet(c.BalanceErr))
			for i := range c.PC {
				sb.WriteByte('|')
				sb.WriteString(FormatFloatDet(c.PC[i]))
				sb.WriteByte(',')
				sb.WriteString(FormatFloatDet(c.RC[i]))
			}
		}
		writeStr(sb.String())
	}
	return fmt.Sprintf("%016x", h)
}
