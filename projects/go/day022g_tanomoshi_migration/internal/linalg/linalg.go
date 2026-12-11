package linalg

import "math"

// SetIdentity sets dst to the n x n identity matrix.
func SetIdentity(dst []float64, n int) {
	for i := range dst[:n*n] {
		dst[i] = 0
	}
	for i := 0; i < n; i++ {
		dst[i*n+i] = 1.0
	}
}

// MulInto computes dst = a * b for n x n row-major matrices. dst must not alias a or b.
func MulInto(dst, a, b []float64, n int) {
	for i := 0; i < n; i++ {
		rowA := a[i*n : i*n+n]
		rowD := dst[i*n : i*n+n]
		for j := 0; j < n; j++ {
			rowD[j] = 0
		}
		for k := 0; k < n; k++ {
			aik := rowA[k]
			if aik == 0 {
				continue
			}
			rowB := b[k*n : k*n+n]
			for j := 0; j < n; j++ {
				rowD[j] += aik * rowB[j]
			}
		}
	}
}

// NormInf returns the infinity norm (max absolute row sum) of an n x n matrix.
func NormInf(a []float64, n int) float64 {
	maxSum := 0.0
	for i := 0; i < n; i++ {
		s := 0.0
		row := a[i*n : i*n+n]
		for j := 0; j < n; j++ {
			v := math.Abs(row[j])
			if math.IsNaN(v) || math.IsInf(v, 0) {
				return math.NaN()
			}
			s += v
		}
		if s > maxSum {
			maxSum = s
		}
	}
	return maxSum
}

// MaxAbsDiff returns max |a[i] - b[i]| over n*n elements.
func MaxAbsDiff(a, b []float64, n int) float64 {
	m := 0.0
	for i := 0; i < n*n; i++ {
		d := math.Abs(a[i] - b[i])
		if math.IsNaN(d) || math.IsInf(d, 0) {
			return math.NaN()
		}
		if d > m {
			m = d
		}
	}
	return m
}

// HasNaNInf returns true if any element is NaN or Inf.
func HasNaNInf(a []float64) bool {
	for _, v := range a {
		if math.IsNaN(v) || math.IsInf(v, 0) {
			return true
		}
	}
	return false
}

// DetLU computes the determinant of an n x n matrix via partial-pivoted LU.
// work must have length >= n*n.
func DetLU(a []float64, n int, work []float64) (float64, bool) {
	copy(work[:n*n], a[:n*n])
	det := 1.0
	for k := 0; k < n; k++ {
		piv := k
		maxV := math.Abs(work[k*n+k])
		for i := k + 1; i < n; i++ {
			v := math.Abs(work[i*n+k])
			if v > maxV {
				maxV = v
				piv = i
			}
		}
		if math.IsNaN(maxV) || maxV == 0 {
			return 0, false
		}
		if piv != k {
			for j := k; j < n; j++ {
				work[k*n+j], work[piv*n+j] = work[piv*n+j], work[k*n+j]
			}
			det = -det
		}
		akk := work[k*n+k]
		det *= akk
		for i := k + 1; i < n; i++ {
			f := work[i*n+k] / akk
			for j := k + 1; j < n; j++ {
				work[i*n+j] -= f * work[k*n+j]
			}
		}
	}
	return det, !math.IsNaN(det) && !math.IsInf(det, 0)
}

// InvertGJ computes inv = a^{-1} via Gauss-Jordan elimination with partial pivoting.
// work must have length >= n*n.
func InvertGJ(a, inv []float64, n int, work []float64) bool {
	copy(work[:n*n], a[:n*n])
	SetIdentity(inv, n)
	for k := 0; k < n; k++ {
		piv := k
		maxV := math.Abs(work[k*n+k])
		for i := k + 1; i < n; i++ {
			v := math.Abs(work[i*n+k])
			if v > maxV {
				maxV = v
				piv = i
			}
		}
		if math.IsNaN(maxV) || maxV < 1e-30 {
			return false
		}
		if piv != k {
			for j := 0; j < n; j++ {
				work[k*n+j], work[piv*n+j] = work[piv*n+j], work[k*n+j]
				inv[k*n+j], inv[piv*n+j] = inv[piv*n+j], inv[k*n+j]
			}
		}
		diag := work[k*n+k]
		invDiag := 1.0 / diag
		for j := 0; j < n; j++ {
			work[k*n+j] *= invDiag
			inv[k*n+j] *= invDiag
		}
		for i := 0; i < n; i++ {
			if i == k {
				continue
			}
			f := work[i*n+k]
			if f == 0 {
				continue
			}
			for j := 0; j < n; j++ {
				work[i*n+j] -= f * work[k*n+j]
				inv[i*n+j] -= f * inv[k*n+j]
			}
		}
	}
	return !HasNaNInf(inv[:n*n])
}
