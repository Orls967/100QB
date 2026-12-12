package restart

import (
	"math"
	"mesta/internal/beta"
)

// ComputeIndexKV computes the Gittins index at state (s, f) via the independent
// Katehakis-Veinott (1987) restart-in-state formulation:
// V(x) = max{ continue(x), continue(x0) } with value iteration until sup-norm <= 1e-13,
// and nu(x0) = (1 - beta) * V(x0). (Anchor A1 independent method).
func ComputeIndexKV(a, b float64, s, f int, disc float64, depth int) float64 {
	nStates := (depth + 1) * (depth + 2) / 2
	vCur := make([]float64, nStates)
	vNxt := make([]float64, nStates)

	// Map (i, j) with i+j <= depth to triangular index: row d=i+j has offset d*(d+1)/2 + i.
	triIdx := func(i, j int) int {
		d := i + j
		return d*(d+1)/2 + i
	}

	// Precompute posterior means for all triangular states
	means := make([]float64, nStates)
	for d := 0; d <= depth; d++ {
		off := d * (d + 1) / 2
		for i := 0; i <= d; i++ {
			j := d - i
			means[off+i] = beta.PosteriorMean(a, b, s+i, f+j)
		}
	}

	// Initialize V(x) = m(x) / (1 - beta)
	for k := 0; k < nStates; k++ {
		vCur[k] = means[k] / (1.0 - disc)
	}

	const maxIter = 5000
	const tol = 1e-13
	for it := 0; it < maxIter; it++ {
		// Value of continuing from restart state x0 = (0, 0)
		m0 := means[0]
		cont0 := m0*(1.0+disc*vCur[triIdx(1, 0)]) + (1.0-m0)*(disc*vCur[triIdx(0, 1)])

		maxDiff := 0.0
		// Interior states d < depth
		for d := 0; d < depth; d++ {
			off := d * (d + 1) / 2
			nxtOff := (d + 1) * (d + 2) / 2
			for i := 0; i <= d; i++ {
				m := means[off+i]
				contX := m*(1.0+disc*vCur[nxtOff+i+1]) + (1.0-m)*(disc*vCur[nxtOff+i])
				val := contX
				if cont0 > val {
					val = cont0
				}
				vNxt[off+i] = val
				if diff := math.Abs(val - vCur[off+i]); diff > maxDiff {
					maxDiff = diff
				}
			}
		}
		// Terminal boundary d = depth: known-arm continuation vs restart at x0
		offD := depth * (depth + 1) / 2
		for i := 0; i <= depth; i++ {
			val := means[offD+i] / (1.0 - disc)
			if cont0 > val {
				val = cont0
			}
			vNxt[offD+i] = val
			if diff := math.Abs(val - vCur[offD+i]); diff > maxDiff {
				maxDiff = diff
			}
		}

		vCur, vNxt = vNxt, vCur
		if maxDiff <= tol {
			break
		}
	}

	return (1.0 - disc) * vCur[0]
}
