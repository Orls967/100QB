package metrics

import (
	"math"
	"sort"
	"strconv"
)

// Quantile returns the p-quantile (0 <= p <= 1) of a slice using linear interpolation.
func Quantile(vals []float64, p float64) float64 {
	if len(vals) == 0 {
		return math.NaN()
	}
	cp := make([]float64, len(vals))
	copy(cp, vals)
	sort.Float64s(cp)
	if len(cp) == 1 {
		return cp[0]
	}
	pos := p * float64(len(cp)-1)
	lo := int(math.Floor(pos))
	hi := int(math.Ceil(pos))
	if lo == hi {
		return cp[lo]
	}
	w := pos - float64(lo)
	return cp[lo]*(1.0-w) + cp[hi]*w
}

// WilsonInterval returns the Wilson score interval (lo, hi) for k successes in n trials at z.
func WilsonInterval(k, n int, z float64) (float64, float64) {
	if n <= 0 {
		return 0, 1
	}
	p := float64(k) / float64(n)
	nf := float64(n)
	z2 := z * z
	denom := 1.0 + z2/nf
	center := (p + z2/(2.0*nf)) / denom
	half := (z * math.Sqrt((p*(1.0-p)+z2/(4.0*nf))/nf)) / denom
	lo := center - half
	hi := center + half
	if lo < 0 {
		lo = 0
	}
	if hi > 1 {
		hi = 1
	}
	return lo, hi
}

// TwoPropPooledZ computes the pooled two-proportion z-statistic for p1 - p2.
// Returns (z, ok); ok is false if the pooled denominator is zero (both 0 or both 1).
func TwoPropPooledZ(k1, n1, k2, n2 int) (float64, bool) {
	if n1 <= 0 || n2 <= 0 {
		return 0, false
	}
	p1 := float64(k1) / float64(n1)
	p2 := float64(k2) / float64(n2)
	pPool := float64(k1+k2) / float64(n1+n2)
	se2 := pPool * (1.0 - pPool) * (1.0/float64(n1) + 1.0/float64(n2))
	if se2 <= 0 {
		return 0, false
	}
	return (p1 - p2) / math.Sqrt(se2), true
}

// FNV1a64 updates an FNV-1a 64-bit hash with b.
func FNV1a64(h uint64, b []byte) uint64 {
	const prime = 1099511628211
	for _, c := range b {
		h ^= uint64(c)
		h *= prime
	}
	return h
}

// FNVOffset64 is the FNV-1a 64-bit initial offset basis.
const FNVOffset64 uint64 = 14695981039346656037

// FormatFloatDet formats a float64 deterministically for CSV and checksums.
func FormatFloatDet(v float64) string {
	if math.IsNaN(v) {
		return "NaN"
	}
	if math.IsInf(v, 1) {
		return "Inf"
	}
	if math.IsInf(v, -1) {
		return "-Inf"
	}
	if v == 0 {
		return "0"
	}
	return strconv.FormatFloat(v, 'g', 12, 64)
}
