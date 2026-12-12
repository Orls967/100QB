package hmm

import (
	"dougong/internal/rng"
	"math"
)

// KStates and MSymbols define the locked K=2, M=3 discrete HMM dimensions.
const (
	KStates  = 2
	MSymbols = 3
)

// Params represents a discrete HMM with K hidden states and M observation symbols.
type Params struct {
	K  int
	M  int
	Pi []float64
	A  [][]float64
	B  [][]float64
}

// NewParams allocates an HMM parameter struct for K states and M symbols.
func NewParams(k, m int) Params {
	pi := make([]float64, k)
	a := make([][]float64, k)
	b := make([][]float64, k)
	for i := 0; i < k; i++ {
		a[i] = make([]float64, k)
		b[i] = make([]float64, m)
	}
	return Params{K: k, M: m, Pi: pi, A: a, B: b}
}

// Clone returns a deep copy of Params.
func (p Params) Clone() Params {
	out := NewParams(p.K, p.M)
	copy(out.Pi, p.Pi)
	for i := 0; i < p.K; i++ {
		copy(out.A[i], p.A[i])
		copy(out.B[i], p.B[i])
	}
	return out
}

// EmissionMatrix returns the locked 2x3 emission matrix for separation "lemah", "sedang", or "kuat".
func EmissionMatrix(sep string) [][]float64 {
	switch sep {
	case "lemah":
		return [][]float64{{0.60, 0.30, 0.10}, {0.10, 0.30, 0.60}}
	case "sedang":
		return [][]float64{{0.70, 0.25, 0.05}, {0.05, 0.25, 0.70}}
	case "kuat":
		return [][]float64{{0.80, 0.15, 0.05}, {0.05, 0.15, 0.80}}
	default:
		panic("unknown separation: " + sep)
	}
}

// TrueParams constructs the locked true K=2, M=3 HMM for persistence rho and emission separation.
func TrueParams(rho float64, sep string) Params {
	p := NewParams(KStates, MSymbols)
	p.Pi[0], p.Pi[1] = 0.5, 0.5
	p.A[0][0], p.A[0][1] = rho, 1.0-rho
	p.A[1][0], p.A[1][1] = 1.0-rho, rho
	em := EmissionMatrix(sep)
	for i := 0; i < KStates; i++ {
		copy(p.B[i], em[i])
	}
	return p
}

// GenerateHMMSequence samples a length-T observation sequence from a discrete HMM.
func GenerateHMMSequence(p Params, T int, r *rng.RNG) []int {
	obs := make([]int, T)
	state := r.SampleDiscrete(p.Pi)
	obs[0] = r.SampleDiscrete(p.B[state])
	for t := 1; t < T; t++ {
		state = r.SampleDiscrete(p.A[state])
		obs[t] = r.SampleDiscrete(p.B[state])
	}
	return obs
}

// GenerateIIDSequence samples a length-T iid sequence from symbol probabilities probs.
func GenerateIIDSequence(probs []float64, T int, r *rng.RNG) []int {
	obs := make([]int, T)
	for t := 0; t < T; t++ {
		obs[t] = r.SampleDiscrete(probs)
	}
	return obs
}

// SwapStates swaps hidden state 0 and state 1 in a K=2 HMM (used for label alignment and H8).
func SwapStates(p Params) Params {
	out := p.Clone()
	if out.K != 2 {
		return out
	}
	out.Pi[0], out.Pi[1] = p.Pi[1], p.Pi[0]
	out.A[0][0], out.A[0][1] = p.A[1][1], p.A[1][0]
	out.A[1][0], out.A[1][1] = p.A[0][1], p.A[0][0]
	copy(out.B[0], p.B[1])
	copy(out.B[1], p.B[0])
	return out
}

// AlignAndErrA swaps states if B[0][0] < B[1][0] and computes max_{ij} |A_hat - A_true|.
func AlignAndErrA(est, truth Params) (Params, float64) {
	aligned := est
	if est.B[0][0] < est.B[1][0] {
		aligned = SwapStates(est)
	}
	maxErr := 0.0
	for i := 0; i < truth.K; i++ {
		for j := 0; j < truth.K; j++ {
			d := math.Abs(aligned.A[i][j] - truth.A[i][j])
			if d > maxErr {
				maxErr = d
			}
		}
	}
	return aligned, maxErr
}

// CheckStochastic verifies probabilities lie in [0,1], rows sum to 1 (tol), and 0 NaN/Inf.
func CheckStochastic(p Params, tol float64) bool {
	sumPi := 0.0
	for _, v := range p.Pi {
		if math.IsNaN(v) || math.IsInf(v, 0) || v < -tol || v > 1.0+tol {
			return false
		}
		sumPi += v
	}
	if math.Abs(sumPi-1.0) > tol {
		return false
	}
	for i := 0; i < p.K; i++ {
		sA := 0.0
		for j := 0; j < p.K; j++ {
			v := p.A[i][j]
			if math.IsNaN(v) || math.IsInf(v, 0) || v < -tol || v > 1.0+tol {
				return false
			}
			sA += v
		}
		if math.Abs(sA-1.0) > tol {
			return false
		}
		sB := 0.0
		for m := 0; m < p.M; m++ {
			v := p.B[i][m]
			if math.IsNaN(v) || math.IsInf(v, 0) || v < -tol || v > 1.0+tol {
				return false
			}
			sB += v
		}
		if math.Abs(sB-1.0) > tol {
			return false
		}
	}
	return true
}
