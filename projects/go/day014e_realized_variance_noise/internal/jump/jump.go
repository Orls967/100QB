package jump

import (
	"math"

	"github.com/Orls967/100QB/go/day014e_realized_variance_noise/internal/special"
)

// BipowerVariation computes BV_n = (pi/2) * (n/(n-1)) * sum_{i=1}^{n-1} |r_i| |r_{i-1}|.
func BipowerVariation(r []float64) float64 {
	n := len(r)
	if n < 2 {
		return 0.0
	}
	sum := 0.0
	for i := 1; i < n; i++ {
		sum = float64(math.Abs(r[i])*math.Abs(r[i-1])) + sum
	}
	return (0.5 * math.Pi) * (float64(n) / float64(n-1)) * sum
}

// ThresholdRV computes TRV_n = sum r_i^2 * 1(|r_i| <= thresh).
func ThresholdRV(r []float64, bv, tHorizon float64) float64 {
	n := len(r)
	if bv <= 0.0 {
		bv = 1e-12
	}
	dt := tHorizon / float64(n)
	// Mancini (2009) threshold: 3.5 * sqrt(BV) * dt^{0.49}
	thresh := 3.5 * math.Sqrt(bv) * math.Pow(dt, 0.49)
	sum := 0.0
	for _, v := range r {
		if math.Abs(v) <= thresh {
			sum = float64(v*v) + sum
		}
	}
	return sum
}

// TriPowerQuarticity computes TP_n for BNS jump test variance normalization.
func TriPowerQuarticity(r []float64) float64 {
	n := len(r)
	if n < 3 {
		return 0.0
	}
	const mu43 = 0.8308609018432356 // E[|Z|^{4/3}] = 2^{2/3} * Gamma(7/6) / sqrt(pi)
	const coeff = 1.0 / (mu43 * mu43 * mu43)
	sum := 0.0
	for i := 2; i < n; i++ {
		p := math.Pow(math.Abs(r[i])*math.Abs(r[i-1])*math.Abs(r[i-2]), 4.0/3.0)
		sum += p
	}
	return float64(n) * coeff * (float64(n) / float64(n-2)) * sum
}

// BNSJumpTestRaw computes the Barndorff-Nielsen-Shephard z-statistic on raw returns
// and returns (zStat, rejectedAt5Pct).
func BNSJumpTestRaw(r []float64, rv float64) (float64, bool) {
	n := len(r)
	if n < 4 || rv <= 0.0 {
		return 0.0, false
	}
	bv := BipowerVariation(r)
	tp := TriPowerQuarticity(r)
	const theta = (math.Pi*math.Pi)/4.0 + math.Pi - 5.0 // ~ 0.6090
	ratio := tp / (bv * bv)
	if ratio < 1.0 {
		ratio = 1.0
	}
	denom := math.Sqrt(theta * ratio / float64(n))
	if denom <= 1e-15 {
		return 0.0, false
	}
	z := (1.0 - bv/rv) / denom
	// Two-sided 5% critical value Phi^{-1}(0.975) = 1.959964
	return z, math.Abs(z) > special.NormInv(0.975)
}

// BNSJumpTestPreAveraged computes BNS on non-overlapping pre-averaged blocks of length kn
// to remove microstructure noise before jump detection.
func BNSJumpTestPreAveraged(prefY []float64, n, kn int) (float64, bool) {
	if kn < 2 {
		kn = 2
	}
	m := n / kn
	if m < 4 {
		return 0.0, false
	}
	h1 := kn / 2
	h2 := kn - h1
	invKn := 1.0 / float64(kn)
	blocks := make([]float64, m)
	for b := 0; b < m; b++ {
		i := b * kn
		sLeft := prefY[i+h1] - prefY[i]
		sRight := prefY[i+kn] - prefY[i+h2]
		blocks[b] = (sRight - sLeft) * invKn
	}
	rvB := 0.0
	for _, v := range blocks {
		rvB = float64(v*v) + rvB
	}
	if rvB <= 0.0 {
		return 0.0, false
	}
	return BNSJumpTestRaw(blocks, rvB)
}
