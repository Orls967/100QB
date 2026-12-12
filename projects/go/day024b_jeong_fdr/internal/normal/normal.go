package normal

import "math"

// CDF computes the standard normal CDF Phi(z) using math.Erfc.
func CDF(z float64) float64 {
	return 0.5 * math.Erfc(-z/math.Sqrt2)
}

// OneSidedP computes the one-sided p-value 1 - Phi(z) = 0.5 * erfc(z / sqrt(2)).
func OneSidedP(z float64) float64 {
	p := 0.5 * math.Erfc(z/math.Sqrt2)
	if p < 0 {
		return 0
	}
	if p > 1 {
		return 1
	}
	return p
}

// CDFSeriesCF computes Phi(z) independently via power series (|z| <= 2.5) or continued fraction (|z| > 2.5).
func CDFSeriesCF(z float64) float64 {
	if z < 0 {
		return 1.0 - CDFSeriesCF(-z)
	}
	if z == 0 {
		return 0.5
	}
	if z <= 2.5 {
		// Taylor series for erf(z / sqrt(2)).
		x := z / math.Sqrt2
		term := x
		sum := x
		x2 := x * x
		for n := 1; n < 80; n++ {
			term *= -x2 / float64(n)
			add := term / float64(2*n+1)
			sum += add
			if math.Abs(add) < 1e-16*math.Abs(sum) {
				break
			}
		}
		return 0.5 + sum/math.SqrtPi
	}
	// Continued fraction for upper tail erfc(x)/2 = exp(-x^2) / (sqrt(pi) * (x + 1/(2x + ...))).
	// Equivalently, Lentz's method on Q(z) = phi(z) / (z + 1/(z + 2/(z + 3/(z + ...)))).
	b := z
	const tiny = 1e-30
	f := b
	if f == 0 {
		f = tiny
	}
	c := f
	d := 0.0
	for i := 1; i < 200; i++ {
		a := float64(i)
		d = z + a*d
		if math.Abs(d) < tiny {
			d = tiny
		}
		c = z + a/c
		if math.Abs(c) < tiny {
			c = tiny
		}
		d = 1.0 / d
		delta := c * d
		f *= delta
		if math.Abs(delta-1.0) < 1e-15 {
			break
		}
	}
	phi := math.Exp(-0.5*z*z) / math.Sqrt(2.0*math.Pi)
	return 1.0 - phi/f
}
