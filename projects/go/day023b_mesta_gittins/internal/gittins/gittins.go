package gittins

import (
	"math"
	"mesta/internal/beta"
)

// BisectionIters is the locked bisection iteration count (width 2^-50 <= 1e-15).
const BisectionIters = 50

// LockedBetas and LockedDepths satisfy beta^D <= 1e-10 (locked in SPEC.md).
var (
	LockedBetas  = [4]float64{0.3, 0.5, 0.7, 0.8}
	LockedDepths = [4]int{20, 34, 65, 104}
)

// DepthForBeta returns the locked truncation depth D such that beta^D <= 1e-10.
func DepthForBeta(b float64) int {
	for i, lb := range LockedBetas {
		if math.Abs(b-lb) < 1e-12 {
			return LockedDepths[i]
		}
	}
	d := int(math.Ceil(math.Log(1e-10) / math.Log(b)))
	if d < 1 {
		d = 1
	}
	return d
}

// Scratch holds pre-allocated DP buffers for zero-allocation calibration bisection.
type Scratch struct {
	W0 []float64 // length maxD + 2
	W1 []float64 // length maxD + 2
}

// NewScratch allocates buffers sufficient for depth up to maxD.
func NewScratch(maxD int) *Scratch {
	return &Scratch{
		W0: make([]float64, maxD+2),
		W1: make([]float64, maxD+2),
	}
}

// EvalRetirementDP evaluates W_M(s, f) via backward DP of depth D from (s, f)
// using retirement reward R = M / (1 - beta).
func EvalRetirementDP(a, b float64, s, f int, disc, mVal float64, depth int, sc *Scratch) float64 {
	rVal := mVal / (1.0 - disc)
	cur := sc.W0
	nxt := sc.W1

	// Terminal layer d = depth: state (s + i, f + (depth - i))
	for i := 0; i <= depth; i++ {
		j := depth - i
		mPost := beta.PosteriorMean(a, b, s+i, f+j)
		v := mPost / (1.0 - disc)
		if rVal > v {
			v = rVal
		}
		nxt[i] = v
	}

	// Backward induction d = depth-1 down to 0
	for d := depth - 1; d >= 0; d-- {
		for i := 0; i <= d; i++ {
			j := d - i
			mPost := beta.PosteriorMean(a, b, s+i, f+j)
			cont := mPost*(1.0+disc*nxt[i+1]) + (1.0-mPost)*(disc*nxt[i])
			if rVal > cont {
				cur[i] = rVal
			} else {
				cur[i] = cont
			}
		}
		cur, nxt = nxt, cur
	}
	return nxt[0]
}

// CalibrateIndex computes the Gittins index nu(s, f) as the smallest M in [0, 1]
// where retiring is optimal (W_M(s, f) == M / (1 - beta)), via 50-step bisection.
func CalibrateIndex(a, b float64, s, f int, disc float64, depth int, sc *Scratch) float64 {
	lo := 0.0
	hi := 1.0
	for it := 0; it < BisectionIters; it++ {
		mid := 0.5 * (lo + hi)
		w := EvalRetirementDP(a, b, s, f, disc, mid, depth, sc)
		rVal := mid / (1.0 - disc)
		// If continuing strictly beats retiring, true index > mid
		if w > rVal {
			lo = mid
		} else {
			hi = mid
		}
	}
	return hi
}

// ForwardMemoW evaluates W_M(s, f) via an independent top-down memoized forward recursion
// (used for Anchor A2 independent verification).
func ForwardMemoW(a, b float64, s, f int, disc, mVal float64, depth int) float64 {
	rVal := mVal / (1.0 - disc)
	stride := depth + 1
	memo := make([]float64, stride*stride)
	seen := make([]bool, stride*stride)

	var solve func(i, j int) float64
	solve = func(i, j int) float64 {
		idx := i*stride + j
		if seen[idx] {
			return memo[idx]
		}
		d := i + j
		mPost := beta.PosteriorMean(a, b, s+i, f+j)
		var res float64
		if d == depth {
			v := mPost / (1.0 - disc)
			if rVal > v {
				res = rVal
			} else {
				res = v
			}
		} else {
			cont := mPost*(1.0+disc*solve(i+1, j)) + (1.0-mPost)*(disc*solve(i, j+1))
			if rVal > cont {
				res = rVal
			} else {
				res = cont
			}
		}
		seen[idx] = true
		memo[idx] = res
		return res
	}
	return solve(0, 0)
}
