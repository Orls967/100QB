package linalg

import "math"

// Cholesky computes the lower-triangular factor L such that L L^T = A for a symmetric p x p matrix.
// Returns (nil, false) if A is not strictly positive definite.
func Cholesky(a []float64, p int) ([]float64, bool) {
	L := make([]float64, p*p)
	for i := 0; i < p; i++ {
		for j := 0; j <= i; j++ {
			sum := a[i*p+j]
			for k := 0; k < j; k++ {
				sum -= L[i*p+k] * L[j*p+k]
			}
			if i == j {
				if sum <= 1e-15 {
					return nil, false
				}
				L[i*p+j] = math.Sqrt(sum)
			} else {
				L[i*p+j] = sum / L[j*p+j]
			}
		}
	}
	return L, true
}

// CholeskySolve solves L L^T x = b given the lower-triangular Cholesky factor L.
func CholeskySolve(L, b []float64, p int) []float64 {
	y := make([]float64, p)
	for i := 0; i < p; i++ {
		sum := b[i]
		for k := 0; k < i; k++ {
			sum -= L[i*p+k] * y[k]
		}
		y[i] = sum / L[i*p+i]
	}
	x := make([]float64, p)
	for i := p - 1; i >= 0; i-- {
		sum := y[i]
		for k := i + 1; k < p; k++ {
			sum -= L[k*p+i] * x[k]
		}
		x[i] = sum / L[i*p+i]
	}
	return x
}

// GMVWeights computes global minimum-variance portfolio weights w = Sigma^{-1} 1 / (1^T Sigma^{-1} 1).
func GMVWeights(cov []float64, p int) ([]float64, bool) {
	L, ok := Cholesky(cov, p)
	if !ok {
		return nil, false
	}
	ones := make([]float64, p)
	for i := range ones {
		ones[i] = 1.0
	}
	invOnes := CholeskySolve(L, ones, p)
	denom := 0.0
	for _, v := range invOnes {
		denom += v
	}
	if denom <= 0.0 || math.IsNaN(denom) || math.IsInf(denom, 0) {
		return nil, false
	}
	w := make([]float64, p)
	for i, v := range invOnes {
		w[i] = v / denom
	}
	return w, true
}

// PortfolioVariance computes w^T Sigma w.
func PortfolioVariance(w, sigma []float64, p int) float64 {
	total := 0.0
	for i := 0; i < p; i++ {
		row := sigma[i*p : (i+1)*p]
		s := 0.0
		for j := 0; j < p; j++ {
			s += row[j] * w[j]
		}
		total += w[i] * s
	}
	return total
}

// JacobiEigen computes all eigenvalues (descending) and eigenvectors Q (columns) of a symmetric p x p matrix.
func JacobiEigen(aIn []float64, p int) (eigvals []float64, eigvecs []float64) {
	a := make([]float64, p*p)
	copy(a, aIn)
	v := make([]float64, p*p)
	for i := 0; i < p; i++ {
		v[i*p+i] = 1.0
	}

	const maxSweeps = 100
	const tol = 1e-15
	for sweep := 0; sweep < maxSweeps; sweep++ {
		offMax := 0.0
		for i := 0; i < p-1; i++ {
			for j := i + 1; j < p; j++ {
				if val := math.Abs(a[i*p+j]); val > offMax {
					offMax = val
				}
			}
		}
		if offMax < tol {
			break
		}
		for i := 0; i < p-1; i++ {
			for j := i + 1; j < p; j++ {
				aij := a[i*p+j]
				if math.Abs(aij) < tol {
					continue
				}
				aii := a[i*p+i]
				ajj := a[j*p+j]
				tau := (ajj - aii) / (2.0 * aij)
				var t float64
				if tau >= 0 {
					t = 1.0 / (tau + math.Sqrt(1.0+tau*tau))
				} else {
					t = -1.0 / (-tau + math.Sqrt(1.0+tau*tau))
				}
				c := 1.0 / math.Sqrt(1.0+t*t)
				s := t * c

				a[i*p+i] = aii - t*aij
				a[j*p+j] = ajj + t*aij
				a[i*p+j] = 0.0
				a[j*p+i] = 0.0

				for r := 0; r < p; r++ {
					if r == i || r == j {
						continue
					}
					ari := a[r*p+i]
					arj := a[r*p+j]
					a[r*p+i] = c*ari - s*arj
					a[i*p+r] = a[r*p+i]
					a[r*p+j] = s*ari + c*arj
					a[j*p+r] = a[r*p+j]
				}
				for r := 0; r < p; r++ {
					vri := v[r*p+i]
					vrj := v[r*p+j]
					v[r*p+i] = c*vri - s*vrj
					v[r*p+j] = s*vri + c*vrj
				}
			}
		}
	}

	eigvals = make([]float64, p)
	order := make([]int, p)
	for i := 0; i < p; i++ {
		eigvals[i] = a[i*p+i]
		order[i] = i
	}
	for i := 0; i < p-1; i++ {
		best := i
		for j := i + 1; j < p; j++ {
			if eigvals[order[j]] > eigvals[order[best]] {
				best = j
			}
		}
		order[i], order[best] = order[best], order[i]
	}

	sortedVals := make([]float64, p)
	eigvecs = make([]float64, p*p)
	for j := 0; j < p; j++ {
		col := order[j]
		sortedVals[j] = eigvals[col]
		for i := 0; i < p; i++ {
			eigvecs[i*p+j] = v[i*p+col]
		}
	}
	return sortedVals, eigvecs
}

// MaxCholeskyError computes max_{i,j} |(L L^T)_{ij} - Sigma_{ij}|.
func MaxCholeskyError(L, sigma []float64, p int) float64 {
	maxErr := 0.0
	for i := 0; i < p; i++ {
		for j := i; j < p; j++ {
			dot := 0.0
			for k := 0; k <= i && k <= j; k++ {
				dot += L[i*p+k] * L[j*p+k]
			}
			if e := math.Abs(dot - sigma[i*p+j]); e > maxErr {
				maxErr = e
			}
		}
	}
	return maxErr
}

// MaxJacobiError computes max_{i,j} |(Q Lambda Q^T)_{ij} - Sigma_{ij}|.
func MaxJacobiError(eigvals, Q, sigma []float64, p int) float64 {
	maxErr := 0.0
	for i := 0; i < p; i++ {
		for j := i; j < p; j++ {
			s := 0.0
			for k := 0; k < p; k++ {
				s += Q[i*p+k] * eigvals[k] * Q[j*p+k]
			}
			if e := math.Abs(s - sigma[i*p+j]); e > maxErr {
				maxErr = e
			}
		}
	}
	return maxErr
}
