package dirichlet

import (
	"forum/internal/rng"
	"math"
)

// SampleGammaMT samples Gamma(shape, scale=1) via Marsaglia-Tsang (2000).
// For shape < 1, uses exact boost Gamma(shape) = Gamma(shape+1) * U^(1/shape).
func SampleGammaMT(shape float64, r *rng.Xoshiro256PP) float64 {
	if shape < 1.0 {
		g := SampleGammaMT(shape+1.0, r)
		u := r.Float64()
		return g * math.Pow(u, 1.0/shape)
	}
	d := shape - 1.0/3.0
	c := 1.0 / math.Sqrt(9.0*d)
	for {
		var x, v float64
		for {
			z1, _ := r.NormPair()
			x = z1
			v = 1.0 + c*x
			if v > 0 {
				break
			}
		}
		v = v * v * v
		u := r.Float64()
		x2 := x * x
		if u < 1.0-0.0331*x2*x2 {
			return d * v
		}
		if math.Log(u) < 0.5*x2+d*(1.0-v+math.Log(v)) {
			return d * v
		}
	}
}

// SampleSymmetric draws p ~ Dirichlet(alpha, ..., alpha) into dst[:n] (zero heap allocations).
// Guards against extreme subnormal underflow for small alpha (0.3) by clamping tiny weights >= 1e-300.
func SampleSymmetric(alpha float64, n int, r *rng.Xoshiro256PP, dst []float64) {
	sum := 0.0
	for i := 0; i < n; i++ {
		g := SampleGammaMT(alpha, r)
		if g < 1e-300 {
			g = 1e-300
		}
		dst[i] = g
		sum += g
	}
	inv := 1.0 / sum
	for i := 0; i < n; i++ {
		v := dst[i] * inv
		if v < 1e-300 {
			v = 1e-300
		}
		dst[i] = v
	}
	// Re-normalize strictly to sum == 1
	s2 := 0.0
	for i := 0; i < n; i++ {
		s2 += dst[i]
	}
	inv2 := 1.0 / s2
	for i := 0; i < n; i++ {
		dst[i] *= inv2
	}
}

// SampleCategorical draws an outcome index i* in [0, n-1] from probability vector p.
func SampleCategorical(p []float64, r *rng.Xoshiro256PP) int {
	u := r.Float64()
	cdf := 0.0
	for i := 0; i < len(p)-1; i++ {
		cdf += p[i]
		if u < cdf {
			return i
		}
	}
	return len(p) - 1
}
