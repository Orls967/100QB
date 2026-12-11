package winprob

import "math"

// PrecomputeBinomDiv fills coeffs[m] = C(n-1, m) / (m + 1) for m = 0..n-1.
// Using this coefficient table avoids all catastrophic cancellation when pb[k] is tiny.
func PrecomputeBinomDiv(n int, coeffs []float64) {
	c := 1.0
	for m := 0; m < n; m++ {
		coeffs[m] = c / float64(m+1)
		c = c * float64(n-1-m) / float64(m+1)
	}
}

// WinProbSum computes w[k] = sum_{m=0}^{n-1} C(n-1, m) pb[k]^m cdfm[k]^{n-1-m} / (m+1)
// into pre-allocated w[:B], given opponent bid distribution pb[:B] and precomputed coeffs[:n].
// Also fills cdf[:B] and cdfm[:B]. Zero heap allocations.
func WinProbSum(n int, pb, coeffs, cdf, cdfm, w []float64) {
	bCount := len(pb)
	running := 0.0
	for k := 0; k < bCount; k++ {
		p := pb[k]
		if p < 0 {
			p = 0
		}
		cm := running
		running += p
		if k == bCount-1 && running > 1.0 {
			running = 1.0
		}
		cdfm[k] = cm
		cdf[k] = running

		if p == 0 {
			w[k] = math.Pow(cm, float64(n-1))
			continue
		}
		// Evaluate sum_{m=0}^{n-1} coeffs[m] * p^m * cm^(n-1-m) via Horner in p and powers of cm.
		// For small n (<=15), direct power accumulation is exact and branch-free.
		var cmPow [16]float64
		cmPow[0] = 1.0
		for m := 1; m < n; m++ {
			cmPow[m] = cmPow[m-1] * cm
		}
		sum := 0.0
		pPow := 1.0
		for m := 0; m < n; m++ {
			sum += coeffs[m] * pPow * cmPow[n-1-m]
			pPow *= p
		}
		w[k] = sum
	}
}

// WinProbPowerDiff computes the closed-form power-difference formula:
// w[k] = (cdf[k]^n - cdfm[k]^n) / (n * pb[k]) when pb[k] > 0, else cdfm[k]^(n-1).
// Used as the independent verification method for Anchor A2.
func WinProbPowerDiff(n int, pb, w []float64) {
	bCount := len(pb)
	nf := float64(n)
	running := 0.0
	for k := 0; k < bCount; k++ {
		p := pb[k]
		cm := running
		running += p
		c := running
		if p > 0 {
			w[k] = (math.Pow(c, nf) - math.Pow(cm, nf)) / (nf * p)
		} else {
			w[k] = math.Pow(cm, float64(n-1))
		}
	}
}
