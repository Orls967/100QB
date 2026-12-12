package stationary

import "math"

// Scratch holds preallocated Gaussian elimination buffers for (S+1) x (S+2).
type Scratch struct {
	MaxDim int
	Aug    [][]float64
}

// NewScratch allocates elimination workspace for systems up to dimension maxS+1.
func NewScratch(maxS int) *Scratch {
	dim := maxS + 1
	aug := make([][]float64, dim)
	for i := range aug {
		aug[i] = make([]float64, dim+1)
	}
	return &Scratch{MaxDim: dim, Aug: aug}
}

// SolveGauss computes stationary distribution pi (pi * P = pi, sum(pi) = 1) using
// Gaussian elimination with partial pivoting, replacing the last equation with normalization.
func SolveGauss(P [][]float64, S int, pi []float64, sc *Scratch) bool {
	dim := S + 1
	aug := sc.Aug
	// Build (P^T - I) * pi = 0 for rows 0..dim-2
	for i := 0; i < dim-1; i++ {
		row := aug[i]
		for j := 0; j < dim; j++ {
			v := P[j][i]
			if j == i {
				v -= 1.0
			}
			row[j] = v
		}
		row[dim] = 0.0
	}
	// Replace last row with sum(pi) = 1
	last := aug[dim-1]
	for j := 0; j < dim; j++ {
		last[j] = 1.0
	}
	last[dim] = 1.0

	// Forward elimination with partial pivoting
	for col := 0; col < dim; col++ {
		piv := col
		maxAbs := math.Abs(aug[col][col])
		for r := col + 1; r < dim; r++ {
			if a := math.Abs(aug[r][col]); a > maxAbs {
				maxAbs = a
				piv = r
			}
		}
		if maxAbs < 1e-15 || math.IsNaN(maxAbs) {
			return false
		}
		if piv != col {
			aug[col], aug[piv] = aug[piv], aug[col]
		}
		invPiv := 1.0 / aug[col][col]
		pivRow := aug[col]
		for r := col + 1; r < dim; r++ {
			factor := aug[r][col] * invPiv
			if factor == 0.0 {
				continue
			}
			rRow := aug[r]
			rRow[col] = 0.0
			for j := col + 1; j <= dim; j++ {
				rRow[j] -= factor * pivRow[j]
			}
		}
	}

	// Back substitution
	for i := dim - 1; i >= 0; i-- {
		s := aug[i][dim]
		for j := i + 1; j < dim; j++ {
			s -= aug[i][j] * pi[j]
		}
		pi[i] = s / aug[i][i]
		if math.IsNaN(pi[i]) || math.IsInf(pi[i], 0) {
			return false
		}
	}
	return true
}

// ResidualInfNorm returns max( ||pi*P - pi||_inf, |sum(pi)-1| ).
func ResidualInfNorm(P [][]float64, pi []float64, S int) (resInf, sumErr, minPi float64) {
	dim := S + 1
	minPi = pi[0]
	for j := 0; j < dim; j++ {
		sumErr += pi[j]
		if pi[j] < minPi {
			minPi = pi[j]
		}
		dot := 0.0
		for i := 0; i < dim; i++ {
			dot += pi[i] * P[i][j]
		}
		if d := math.Abs(dot - pi[j]); d > resInf {
			resInf = d
		}
	}
	sumErr = math.Abs(sumErr - 1.0)
	return resInf, sumErr, minPi
}

// SolvePowerIteration computes stationary distribution independently via power iteration (Anchor A1).
func SolvePowerIteration(P [][]float64, S int, tol float64, maxSteps int) []float64 {
	dim := S + 1
	cur := make([]float64, dim)
	nxt := make([]float64, dim)
	inv := 1.0 / float64(dim)
	for i := 0; i < dim; i++ {
		cur[i] = inv
	}
	for step := 0; step < maxSteps; step++ {
		for j := 0; j < dim; j++ {
			nxt[j] = 0.0
		}
		for i := 0; i < dim; i++ {
			ci := cur[i]
			row := P[i]
			for j := 0; j < dim; j++ {
				nxt[j] += ci * row[j]
			}
		}
		diff := 0.0
		for j := 0; j < dim; j++ {
			if d := math.Abs(nxt[j] - cur[j]); d > diff {
				diff = d
			}
			cur[j] = nxt[j]
		}
		if diff < tol {
			break
		}
	}
	return cur
}

// ClosedFormS1 returns exact stationary [pi_0, pi_1] for S=1, k>=1 (Anchor A2).
func ClosedFormS1(lambda float64) [2]float64 {
	pi0 := math.Exp(-lambda)
	return [2]float64{pi0, 1.0 - pi0}
}
