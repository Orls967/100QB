package twoarm

import (
	"math"
	"mesta/internal/beta"
)

// TieTol is the locked tie-breaking tolerance (SPEC: 1e-12 chooses arm 0).
const TieTol = 1e-12

// EvalResult holds exact backward-DP policy values for one (prior1, prior2, beta, horizon) cell.
type EvalResult struct {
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

// Scratch holds pre-allocated two-layer flat buffers for zero-allocation backward DP
// up to horizon maxN (e.g. 36).
type Scratch struct {
	MaxN   int
	Off    [][]int // Off[t][n1] = starting flat index in layer t for s1+f1 == n1
	CurOpt []float64
	NxtOpt []float64
	CurGi  []float64
	NxtGi  []float64
	CurGr  []float64
	NxtGr  []float64
}

// NewScratch allocates layer offsets and two-layer DP arrays up to horizon maxN.
// At t = 35, layer size is C(35+3, 3)? No, sum_{n1=0}^{t} (n1+1)(t-n1+1) = C(t+3, 3) = C(38, 3) = 8,436 floats!
func NewScratch(maxN int) *Scratch {
	off := make([][]int, maxN+1)
	maxLayer := 0
	for t := 0; t <= maxN; t++ {
		off[t] = make([]int, t+1)
		cur := 0
		for n1 := 0; n1 <= t; n1++ {
			off[t][n1] = cur
			n2 := t - n1
			cur += (n1 + 1) * (n2 + 1)
		}
		if cur > maxLayer {
			maxLayer = cur
		}
	}
	return &Scratch{
		MaxN:   maxN,
		Off:    off,
		CurOpt: make([]float64, maxLayer),
		NxtOpt: make([]float64, maxLayer),
		CurGi:  make([]float64, maxLayer),
		NxtGi:  make([]float64, maxLayer),
		CurGr:  make([]float64, maxLayer),
		NxtGr:  make([]float64, maxLayer),
	}
}

// CountStates returns the exact number of reachable states sum_{t=0}^{N-1} |layer(t)| = C(N+3, 4).
func CountStates(horizon int) int {
	n := horizon
	return (n + 3) * (n + 2) * (n + 1) * n / 24
}

// EvaluateExact computes V*, V_Gi, and V_Gr simultaneously via cache-friendly layer-by-layer
// backward DP for horizon N, using precomputed Gittins index tables nu1, nu2 indexed by [s*(maxN+1) + f].
func EvaluateExact(p1, p2 beta.Prior, disc float64, horizon int, nu1, nu2 []float64, stride int, sc *Scratch) EvalResult {
	curOpt, nxtOpt := sc.CurOpt, sc.NxtOpt
	curGi, nxtGi := sc.CurGi, sc.NxtGi
	curGr, nxtGr := sc.CurGr, sc.NxtGr
	off := sc.Off

	// Layer t = horizon has terminal value 0
	termSize := 0
	for n1 := 0; n1 <= horizon; n1++ {
		termSize += (n1 + 1) * (horizon - n1 + 1)
	}
	for i := 0; i < termSize; i++ {
		nxtOpt[i] = 0.0
		nxtGi[i] = 0.0
		nxtGr[i] = 0.0
	}

	maxProbErr := 0.0
	hasNaN := false
	firstGi := 0
	firstGr := 0

	for t := horizon - 1; t >= 0; t-- {
		offT := off[t]
		offNxt := off[t+1]
		for n1 := 0; n1 <= t; n1++ {
			n2 := t - n1
			baseCur := offT[n1]
			baseNxt1 := offNxt[n1+1] // pull arm 0 -> (n1+1, n2)
			baseNxt2 := offNxt[n1]   // pull arm 1 -> (n1, n2+1)
			strideCur := n2 + 1
			strideNxt1 := n2 + 1
			strideNxt2 := n2 + 2

			for s1 := 0; s1 <= n1; s1++ {
				f1 := n1 - s1
				m1 := beta.PosteriorMean(p1.A, p1.B, s1, f1)
				nuArm1 := nu1[s1*stride+f1]
				rowCur := baseCur + s1*strideCur
				rowSucc1 := baseNxt1 + (s1+1)*strideNxt1
				rowFail1 := baseNxt1 + s1*strideNxt1
				rowArm2 := baseNxt2 + s1*strideNxt2

				for s2 := 0; s2 <= n2; s2++ {
					f2 := n2 - s2
					m2 := beta.PosteriorMean(p2.A, p2.B, s2, f2)
					nuArm2 := nu2[s2*stride+f2]

					if e := math.Abs((m1 + (1.0 - m1)) - 1.0); e > maxProbErr {
						maxProbErr = e
					}
					if e := math.Abs((m2 + (1.0 - m2)) - 1.0); e > maxProbErr {
						maxProbErr = e
					}

					idxCur := rowCur + s2
					i1S := rowSucc1 + s2
					i1F := rowFail1 + s2
					i2S := rowArm2 + (s2 + 1)
					i2F := rowArm2 + s2

					// Optimal Q-values
					q1Opt := m1*(1.0+disc*nxtOpt[i1S]) + (1.0-m1)*(disc*nxtOpt[i1F])
					q2Opt := m2*(1.0+disc*nxtOpt[i2S]) + (1.0-m2)*(disc*nxtOpt[i2F])
					if q1Opt >= q2Opt {
						curOpt[idxCur] = q1Opt
					} else {
						curOpt[idxCur] = q2Opt
					}

					// Gittins policy choice (tie within 1e-12 -> arm 0)
					pullGi := 0
					if nuArm2 > nuArm1+TieTol {
						pullGi = 1
					}
					if pullGi == 0 {
						curGi[idxCur] = m1*(1.0+disc*nxtGi[i1S]) + (1.0-m1)*(disc*nxtGi[i1F])
					} else {
						curGi[idxCur] = m2*(1.0+disc*nxtGi[i2S]) + (1.0-m2)*(disc*nxtGi[i2F])
					}

					// Greedy policy choice (tie within 1e-12 -> arm 0)
					pullGr := 0
					if m2 > m1+TieTol {
						pullGr = 1
					}
					if pullGr == 0 {
						curGr[idxCur] = m1*(1.0+disc*nxtGr[i1S]) + (1.0-m1)*(disc*nxtGr[i1F])
					} else {
						curGr[idxCur] = m2*(1.0+disc*nxtGr[i2S]) + (1.0-m2)*(disc*nxtGr[i2F])
					}

					if t == 0 {
						firstGi = pullGi
						firstGr = pullGr
					}
				}
			}
		}
		curOpt, nxtOpt = nxtOpt, curOpt
		curGi, nxtGi = nxtGi, curGi
		curGr, nxtGr = nxtGr, curGr
	}

	vOpt := nxtOpt[0]
	vGi := nxtGi[0]
	vGr := nxtGr[0]
	if math.IsNaN(vOpt) || math.IsNaN(vGi) || math.IsNaN(vGr) || math.IsInf(vOpt, 0) {
		hasNaN = true
	}

	return EvalResult{
		VOpt:        vOpt,
		VGittins:    vGi,
		VGreedy:     vGr,
		GapGi:       vOpt - vGi,
		GapGr:       vOpt - vGr,
		FirstPullGi: firstGi,
		FirstPullGr: firstGr,
		NStates:     CountStates(horizon),
		MaxProbErr:  maxProbErr,
		HasNaNInf:   hasNaN,
	}
}

// ForwardMemoOptimal computes V* independently using top-down memoized forward recursion
// (separate code path for Anchor A6).
func ForwardMemoOptimal(p1, p2 beta.Prior, disc float64, horizon int) float64 {
	type key struct {
		s1, f1, s2, f2 int
	}
	memo := make(map[key]float64, CountStates(horizon))
	var solve func(s1, f1, s2, f2 int) float64
	solve = func(s1, f1, s2, f2 int) float64 {
		if s1+f1+s2+f2 >= horizon {
			return 0.0
		}
		k := key{s1, f1, s2, f2}
		if v, ok := memo[k]; ok {
			return v
		}
		m1 := beta.PosteriorMean(p1.A, p1.B, s1, f1)
		m2 := beta.PosteriorMean(p2.A, p2.B, s2, f2)
		q1 := m1*(1.0+disc*solve(s1+1, f1, s2, f2)) + (1.0-m1)*(disc*solve(s1, f1+1, s2, f2))
		q2 := m2*(1.0+disc*solve(s1, f1, s2+1, f2)) + (1.0-m2)*(disc*solve(s1, f1, s2, f2+1))
		res := q1
		if q2 > res {
			res = q2
		}
		memo[k] = res
		return res
	}
	return solve(0, 0, 0, 0)
}
