package covar

import (
	"math"

	"github.com/Orls967/100QB/go/day014e_realized_variance_noise/internal/linalg"
)

// TridiagSigma returns (d0, d1) of the return covariance matrix Sigma for constant sigma and iid noise.
func TridiagSigma(n int, sigma, tHorizon, omega float64) (float64, float64) {
	dt := tHorizon / float64(n)
	d0 := float64(sigma*sigma*dt) + float64(2.0*omega*omega)
	d1 := -float64(omega * omega)
	return d0, d1
}

// BuildRV builds A = I_n for full-frequency Realized Variance.
func BuildRV(n int) *linalg.SymBand {
	a := linalg.NewSymBand(n, 0)
	for i := 0; i < n; i++ {
		a.Add(i, i, 1.0)
	}
	return a
}

// BuildSparseRV builds A for non-overlapping S-step Sparse RV.
func BuildSparseRV(n, step int) *linalg.SymBand {
	if step < 1 {
		step = 1
	}
	a := linalg.NewSymBand(n, step-1)
	m := n / step
	for blk := 0; blk < m; blk++ {
		start := blk * step
		for i := start; i < start+step; i++ {
			for j := i; j < start+step; j++ {
				if i == j {
					a.Add(i, j, 1.0)
				} else {
					a.Add(i, j, 1.0)
				}
			}
		}
	}
	return a
}

// addSubgridAvg adds c * RV^{(K-avg)} into SymBand A in O(n * k) using exact window-overlap counts.
func addSubgridAvg(a *linalg.SymBand, n, k int, coeff float64) {
	invK := coeff / float64(k)
	maxStart := n - k
	for i := 0; i < n; i++ {
		jMax := i + k - 1
		if jMax >= n {
			jMax = n - 1
		}
		for j := i; j <= jMax; j++ {
			lo := j - k + 1
			if lo < 0 {
				lo = 0
			}
			hi := i
			if hi > maxStart {
				hi = maxStart
			}
			if hi >= lo {
				a.Add(i, j, float64(hi-lo+1)*invK)
			}
		}
	}
}

// BuildTSRV builds A for finite-sample unbiased Two-Scale Realized Variance (K >= 2; K=1 => RV).
func BuildTSRV(n, k int) *linalg.SymBand {
	if k <= 1 {
		return BuildRV(n)
	}
	a := linalg.NewSymBand(n, k-1)
	nBar := float64(n-k+1) / float64(k)
	cTSRV := float64((n-k+1)*(k-1)) / float64(n*k)
	invC := 1.0 / cTSRV
	addSubgridAvg(a, n, k, invC)
	rvWeight := -invC * (nBar / float64(n))
	for i := 0; i < n; i++ {
		a.Add(i, i, rvWeight)
	}
	return a
}

// MSRVWeights computes exact finite-sample unbiased weights for scales K = 1..M.
// Projects Zhang's (2006) asymptotic weights onto exact unbiasedness for both sigma^2*T and omega^2.
func MSRVWeights(n, mMax int) []float64 {
	if mMax < 2 {
		mMax = 2
	}
	w := make([]float64, mMax)
	mf := float64(mMax)
	// Base Zhang weights for k = 1..mMax
	for idx := 0; idx < mMax; idx++ {
		k := float64(idx + 1)
		w[idx] = 12.0 * (k / (mf * mf)) * ((k/mf - 0.5 - 0.5/mf) / (1.0 - 1.0/(mf*mf)))
	}
	// Exact 2-constraint projection: sum w_k * c1_k = 1, sum w_k * c2_k = 0
	// where c1_k = (n - k + 1)/n, c2_k = (n - k + 1)/k.
	c1 := make([]float64, mMax)
	c2 := make([]float64, mMax)
	var g11, g12, g22, r1, r2 float64
	for idx := 0; idx < mMax; idx++ {
		k := float64(idx + 1)
		c1[idx] = float64(n-idx) / float64(n)
		c2[idx] = float64(n-idx) / k
		g11 += c1[idx] * c1[idx]
		g12 += c1[idx] * c2[idx]
		g22 += c2[idx] * c2[idx]
		r1 += w[idx] * c1[idx]
		r2 += w[idx] * c2[idx]
	}
	d1 := 1.0 - r1
	d2 := 0.0 - r2
	det := g11*g22 - g12*g12
	lam1 := (g22*d1 - g12*d2) / det
	lam2 := (-g12*d1 + g11*d2) / det
	for idx := 0; idx < mMax; idx++ {
		w[idx] += lam1*c1[idx] + lam2*c2[idx]
	}
	return w
}

// BuildMSRV builds A for Multi-Scale Realized Variance with scales 1..mMax.
func BuildMSRV(n, mMax int) *linalg.SymBand {
	if mMax < 2 {
		return BuildRV(n)
	}
	a := linalg.NewSymBand(n, mMax-1)
	w := MSRVWeights(n, mMax)
	for idx, wk := range w {
		addSubgridAvg(a, n, idx+1, wk)
	}
	return a
}

// PreAvgWeight returns g(x) = min(x, 1-x).
func PreAvgWeight(x float64) float64 {
	if x < 0.0 || x > 1.0 {
		return 0.0
	}
	if x <= 0.5 {
		return x
	}
	return 1.0 - x
}

// PreAvgConstants returns discrete (psi1_kn, psi2_kn) for window kn >= 2.
func PreAvgConstants(kn int) (float64, float64) {
	if kn <= 1 {
		return 1.0, 1.0 / 12.0
	}
	kf := float64(kn)
	psi1 := 0.0
	for j := 1; j <= kn; j++ {
		diff := PreAvgWeight(float64(j)/kf) - PreAvgWeight(float64(j-1)/kf)
		psi1 += diff * diff
	}
	psi1 *= kf
	psi2 := 0.0
	for j := 1; j < kn; j++ {
		g := PreAvgWeight(float64(j) / kf)
		psi2 += g * g
	}
	psi2 /= kf
	return psi1, psi2
}

// BuildPreAveraging builds A for Pre-Averaging (kn=1 => bias-corrected RV using Oomen omega^2).
func BuildPreAveraging(n, kn int) *linalg.SymBand {
	if kn <= 1 {
		// RV_n - 2n * (-gamma1 / (n-1)) = sum r_i^2 + (2n/(n-1)) sum r_i r_{i+1}
		a := linalg.NewSymBand(n, 1)
		for i := 0; i < n; i++ {
			a.Add(i, i, 1.0)
			if i+1 < n {
				a.Add(i, i+1, float64(n)/float64(n-1))
			}
		}
		return a
	}
	a := linalg.NewSymBand(n, kn-2)
	psi1, psi2 := PreAvgConstants(kn)
	kf := float64(kn)
	scale := float64(n) / (kf * psi2 * float64(n-kn+1))
	g := make([]float64, kn-1)
	for j := 1; j < kn; j++ {
		g[j-1] = PreAvgWeight(float64(j) / kf)
	}
	// Precompute interior Toeplitz row: for d = 0..kn-2, sum_{p=0}^{kn-2-d} g[p]*g[p+d]
	mLen := kn - 1
	interior := make([]float64, mLen)
	for d := 0; d < mLen; d++ {
		s := 0.0
		for p := 0; p < mLen-d; p++ {
			s += g[p] * g[p+d]
		}
		interior[d] = scale * s
	}
	maxI := n - kn
	for u := 0; u < n; u++ {
		dMax := mLen - 1
		if u+dMax >= n {
			dMax = n - 1 - u
		}
		if u >= mLen-1 && u <= maxI {
			for d := 0; d <= dMax; d++ {
				a.Add(u, u+d, interior[d])
			}
		} else {
			for d := 0; d <= dMax; d++ {
				s := 0.0
				for p := 0; p < mLen-d; p++ {
					win := u - p
					if win >= 0 && win <= maxI {
						s += g[p] * g[p+d]
					}
				}
				if s != 0.0 {
					a.Add(u, u+d, scale*s)
				}
			}
		}
	}
	rvAdj := -psi1 / (2.0 * kf * kf * psi2)
	for i := 0; i < n; i++ {
		a.Add(i, i, rvAdj)
	}
	return a
}

// ParzenKernel evaluates the Parzen kernel on x in [0, 1].
func ParzenKernel(x float64) float64 {
	ax := math.Abs(x)
	if ax <= 0.5 {
		return 1.0 - 6.0*ax*ax + 6.0*ax*ax*ax
	}
	if ax <= 1.0 {
		t := 1.0 - ax
		return 2.0 * t * t * t
	}
	return 0.0
}

// TukeyHanningKernel evaluates the Tukey-Hanning (TH2) kernel on x in [0, 1].
func TukeyHanningKernel(x float64) float64 {
	ax := math.Abs(x)
	if ax >= 1.0 {
		return 0.0
	}
	t := math.Sin(0.5 * math.Pi * (1.0 - ax) * (1.0 - ax))
	return t * t
}

// BuildRealizedKernel builds A for flat-top Realized Kernel with bandwidth H >= 1.
func BuildRealizedKernel(n, h int, parzen bool) *linalg.SymBand {
	if h < 1 {
		h = 1
	}
	if h >= n {
		h = n - 1
	}
	a := linalg.NewSymBand(n, h)
	for i := 0; i < n; i++ {
		a.Add(i, i, 1.0)
	}
	for lag := 1; lag <= h; lag++ {
		x := float64(lag-1) / float64(h)
		var w float64
		if parzen {
			w = ParzenKernel(x)
		} else {
			w = TukeyHanningKernel(x)
		}
		if w == 0.0 {
			continue
		}
		for i := 0; i < n-lag; i++ {
			a.Add(i, i+lag, w)
		}
	}
	return a
}
