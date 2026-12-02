package estimators

import (
	"math"

	"github.com/Orls967/100QB/go/day014e_realized_variance_noise/internal/covar"
)

// EvalRV computes full-frequency Realized Variance sum_{i=0}^{n-1} r_i^2.
func EvalRV(r []float64) float64 {
	sum := 0.0
	for _, v := range r {
		sum = float64(v*v) + sum
	}
	return sum
}

// EvalSparseRV computes non-overlapping S-step Sparse RV from price slice y (len n+1).
func EvalSparseRV(y []float64, step int) float64 {
	if step < 1 {
		step = 1
	}
	n := len(y) - 1
	m := n / step
	sum := 0.0
	for blk := 0; blk < m; blk++ {
		d := y[(blk+1)*step] - y[blk*step]
		sum = float64(d*d) + sum
	}
	return sum
}

// EvalSubgridAvg computes RV^{(K-avg)} from price slice y (len n+1).
func EvalSubgridAvg(y []float64, k int) float64 {
	if k <= 1 {
		n := len(y) - 1
		sum := 0.0
		for i := 0; i < n; i++ {
			d := y[i+1] - y[i]
			sum = float64(d*d) + sum
		}
		return sum
	}
	n := len(y) - 1
	sum := 0.0
	for i := 0; i <= n-k; i++ {
		d := y[i+k] - y[i]
		sum = float64(d*d) + sum
	}
	return sum / float64(k)
}

// EvalTSRV computes finite-sample unbiased Two-Scale Realized Variance.
func EvalTSRV(y []float64, rvFull float64, k int) float64 {
	if k <= 1 {
		return rvFull
	}
	n := len(y) - 1
	rvK := EvalSubgridAvg(y, k)
	nBar := float64(n-k+1) / float64(k)
	cTSRV := float64((n-k+1)*(k-1)) / float64(n*k)
	return (rvK - (nBar/float64(n))*rvFull) / cTSRV
}

// EvalMSRV computes finite-sample unbiased Multi-Scale Realized Variance using precomputed weights.
func EvalMSRV(y []float64, weights []float64) float64 {
	sum := 0.0
	for idx, w := range weights {
		if w == 0.0 {
			continue
		}
		sum = float64(w*EvalSubgridAvg(y, idx+1)) + sum
	}
	return sum
}

// EvalPreAveraging computes O(n) Pre-Averaging using prefix sums of y (len n+1)
// and returns (ivPA, sumYBarSq). For kn=1, returns RV_n - 2n*omegaHatOomen^2.
func EvalPreAveraging(y, r, prefY []float64, rvFull float64, kn int) (float64, float64) {
	n := len(r)
	if kn <= 1 {
		gamma1 := 0.0
		for i := 0; i < n-1; i++ {
			gamma1 = float64(r[i]*r[i+1]) + gamma1
		}
		return rvFull + (2.0*float64(n)/float64(n-1))*gamma1, 0.0
	}
	// prefY[t] = sum_{j=0}^{t-1} y[j], len(prefY) == len(y)+1
	h1 := kn / 2
	h2 := kn - h1
	invKn := 1.0 / float64(kn)
	sumSq := 0.0
	for i := 0; i <= n-kn; i++ {
		sLeft := prefY[i+h1] - prefY[i]
		sRight := prefY[i+kn] - prefY[i+h2]
		yBar := (sRight - sLeft) * invKn
		sumSq = float64(yBar*yBar) + sumSq
	}
	psi1, psi2 := covar.PreAvgConstants(kn)
	kf := float64(kn)
	iv := sumSq*float64(n)/(kf*psi2*float64(n-kn+1)) - (psi1/(2.0*kf*kf*psi2))*rvFull
	return iv, sumSq
}

// EvalRealizedKernel computes flat-top Realized Kernel (Parzen or Tukey-Hanning) with bandwidth H.
func EvalRealizedKernel(r []float64, rvFull float64, h int, parzen bool) float64 {
	n := len(r)
	if h < 1 {
		return rvFull
	}
	if h >= n {
		h = n - 1
	}
	sum := rvFull
	for lag := 1; lag <= h; lag++ {
		x := float64(lag-1) / float64(h)
		var w float64
		if parzen {
			w = covar.ParzenKernel(x)
		} else {
			w = covar.TukeyHanningKernel(x)
		}
		if w == 0.0 {
			continue
		}
		gammaH := 0.0
		for i := 0; i < n-lag; i++ {
			gammaH = float64(r[i]*r[i+lag]) + gammaH
		}
		sum = float64(2.0*w*gammaH) + sum
	}
	return sum
}

// NoiseEstimators returns (omegaSqOomen, omegaSqRV).
func NoiseEstimators(r []float64, rvFull float64) (float64, float64) {
	n := len(r)
	gamma1 := 0.0
	for i := 0; i < n-1; i++ {
		gamma1 = float64(r[i]*r[i+1]) + gamma1
	}
	return -gamma1 / float64(n-1), rvFull / (2.0 * float64(n))
}

// FillPrefixY fills prefY (len n+2) with prefix sums of y (len n+1).
func FillPrefixY(y, prefY []float64) {
	prefY[0] = 0.0
	acc := 0.0
	for i, v := range y {
		acc += v
		prefY[i+1] = acc
	}
}

// AsymptoticStdErr computes an analytical asymptotic SE estimate for TSRV/PA/RK
// used to evaluate empirical 95% confidence interval coverage.
func AsymptoticVariancePA(ivHat, omegaSqHat float64, n, kn int) float64 {
	if ivHat < 0.0 {
		ivHat = 0.0
	}
	if omegaSqHat < 0.0 {
		omegaSqHat = 0.0
	}
	// JLMPV (2009) leading asymptotic variance scaled by n^{-1/2}
	theta := float64(kn) / math.Sqrt(float64(n))
	psi1, psi2 := covar.PreAvgConstants(kn)
	phi22 := 151.0 / 80640.0
	phi12 := 1.0 / 96.0
	phi11 := 1.0 / 6.0
	v := (4.0 / (theta * psi2 * psi2)) * (phi22*theta*theta*ivHat*ivHat + 2.0*phi12*ivHat*omegaSqHat + phi11*omegaSqHat*omegaSqHat/(theta*theta))
	_ = psi1
	return v / math.Sqrt(float64(n))
}
