package bne

import (
	"math"
	"pnyx/internal/values"
)

// Kappa returns the closed-form BNE shading factor kappa = (n-1)*alpha / ((n-1)*alpha + 1).
func Kappa(n int, alpha float64) float64 {
	m := float64(n-1) * alpha
	return m / (m + 1.0)
}

// BidClosed returns the symmetric Bayes-Nash equilibrium bid b(v) = kappa * v.
func BidClosed(v float64, n int, alpha float64) float64 {
	return Kappa(n, alpha) * v
}

// ExpectedV1Closed returns E[V_(1)] = n*alpha / (n*alpha + 1).
func ExpectedV1Closed(n int, alpha float64) float64 {
	na := float64(n) * alpha
	return na / (na + 1.0)
}

// ExpectedV2Closed returns E[V_(2)] = rev_BNE = kappa * n*alpha / (n*alpha + 1).
func ExpectedV2Closed(n int, alpha float64) float64 {
	return Kappa(n, alpha) * ExpectedV1Closed(n, alpha)
}

// ExpectedPayoffClosed returns the BNE interim expected payoff (1 - kappa) * v * F(v)^(n-1).
func ExpectedPayoffClosed(v float64, n int, alpha float64) float64 {
	k := Kappa(n, alpha)
	return (1.0 - k) * v * math.Pow(values.CDF(v, alpha), float64(n-1))
}

// GoldenSectionBestBid maximizes U(b; v) = (v - b) * F(b / kappa)^(n-1) over b in [0, kappa]
// via golden-section search (Anchor A1 independent optimization method).
func GoldenSectionBestBid(v float64, n int, alpha float64) float64 {
	k := Kappa(n, alpha)
	a := 0.0
	b := k
	if v < k {
		// Bidding above v yields negative payoff, restrict search safely to [0, min(v, k)]
		// while still testing the full profitable region.
		b = v
	}
	invPhi := 0.5 * (math.Sqrt(5.0) - 1.0) // ~0.6180339887498949
	invPhi2 := 1.0 - invPhi               // ~0.3819660112501051

	evalU := func(bid float64) float64 {
		x := bid / k
		if x > 1.0 {
			x = 1.0
		}
		if x <= 0.0 {
			return 0.0
		}
		return (v - bid) * math.Pow(values.CDF(x, alpha), float64(n-1))
	}

	c := a + invPhi2*(b-a)
	d := a + invPhi*(b-a)
	fc := evalU(c)
	fd := evalU(d)
	for iter := 0; iter < 120; iter++ {
		if b-a <= 1e-15 {
			break
		}
		if fc < fd {
			a = c
			c = d
			fc = fd
			d = a + invPhi*(b-a)
			fd = evalU(d)
		} else {
			b = d
			d = c
			fd = fc
			c = a + invPhi2*(b-a)
			fc = evalU(c)
		}
	}
	return 0.5 * (a + b)
}

// simpsonUnit integrates g(t) on [0, 1] using composite Simpson's rule with panels (must be even).
func simpsonUnit(panels int, g func(float64) float64) float64 {
	if panels%2 != 0 {
		panels++
	}
	h := 1.0 / float64(panels)
	sum := g(0.0) + g(1.0)
	for i := 1; i < panels; i++ {
		t := float64(i) * h
		if i%2 == 1 {
			sum += 4.0 * g(t)
		} else {
			sum += 2.0 * g(t)
		}
	}
	return sum * (h / 3.0)
}

// QuadSimpsonV2 computes E[V_(2)] via composite Simpson's rule with 4,000 intervals.
// Uses exact change of variable v = t^2 for (n-1)*alpha < 10 (eliminating alpha=0.5
// endpoint singularity) and quantile change of variable u = F(v) = v^alpha for
// (n-1)*alpha >= 10 (keeping boundary derivative bounded for large n*alpha).
func QuadSimpsonV2(n int, alpha float64, panels int) float64 {
	nf := float64(n)
	if float64(n-1)*alpha >= 10.0 {
		coeff := nf * float64(n-1)
		expU := float64(n-2) + 1.0/alpha
		return simpsonUnit(panels, func(u float64) float64 {
			if u <= 0.0 || u >= 1.0 {
				return 0.0
			}
			return coeff * math.Pow(u, expU) * (1.0 - u)
		})
	}
	coeff := 2.0 * nf * float64(n-1) * alpha
	exp1 := 2.0*float64(n-1)*alpha + 1.0
	exp2 := 2.0 * alpha
	return simpsonUnit(panels, func(t float64) float64 {
		if t == 0.0 {
			return 0.0
		}
		return coeff * math.Pow(t, exp1) * (1.0 - math.Pow(t, exp2))
	})
}

// QuadSimpsonV1 computes E[V_(1)] = integral_0^1 v * n*alpha*v^(n*alpha-1) dv via
// composite Simpson's rule with 4,000 intervals (Anchor A5).
func QuadSimpsonV1(n int, alpha float64, panels int) float64 {
	na := float64(n) * alpha
	if na >= 10.0 {
		// Exact quantile substitution u = F(v) = v^alpha: E[V_(1)] = n * int_0^1 u^(n-1+1/alpha) du
		nf := float64(n)
		expU := float64(n-1) + 1.0/alpha
		return simpsonUnit(panels, func(u float64) float64 {
			if u <= 0.0 {
				return 0.0
			}
			return nf * math.Pow(u, expU)
		})
	}
	coeff := 2.0 * na
	exp := 2.0*na + 1.0
	return simpsonUnit(panels, func(t float64) float64 {
		if t == 0.0 {
			return 0.0
		}
		return coeff * math.Pow(t, exp)
	})
}

// QuadSimpsonPayoff computes the BNE interim expected payoff from the envelope/definition
// integral U(v) = integral_0^v F(y)^(n-1) dy via composite Simpson's rule (Anchor A6).
func QuadSimpsonPayoff(v float64, n int, alpha float64, panels int) float64 {
	if v <= 0 {
		return 0.0
	}
	m := float64(n-1) * alpha
	if m >= 10.0 {
		// Exact substitution u = (y/v)^alpha: int_0^v y^m dy = (v^(m+1)/alpha) * int_0^1 u^(n-2+1/alpha) du
		scale := math.Pow(v, m+1.0) / alpha
		expU := float64(n-2) + 1.0/alpha
		return simpsonUnit(panels, func(u float64) float64 {
			if u <= 0.0 {
				return 0.0
			}
			return scale * math.Pow(u, expU)
		})
	}
	exp := 2.0*m + 1.0
	vScale := 2.0 * math.Pow(v, m+1.0)
	return simpsonUnit(panels, func(t float64) float64 {
		if t == 0.0 {
			return 0.0
		}
		return vScale * math.Pow(t, exp)
	})
}
