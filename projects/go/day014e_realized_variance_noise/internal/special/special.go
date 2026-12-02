package special

import "math"

func NormPDF(x float64) float64 {
	const invSqrt2Pi = 0.39894228040143267793994605993438
	return invSqrt2Pi * math.Exp(-0.5*x*x)
}

func NormCDF(x float64) float64 {
	return 0.5 * math.Erfc(-x/math.Sqrt2)
}

// NormInv computes the inverse standard normal CDF via Acklam's rational approximation + 2 Halley steps.
func NormInv(p float64) float64 {
	if p <= 0.0 {
		return math.Inf(-1)
	}
	if p >= 1.0 {
		return math.Inf(1)
	}
	a := [6]float64{-3.969683028665376e+01, 2.209460984245205e+02, -2.759285104469687e+02, 1.383577518672690e+02, -3.066479806614716e+01, 2.506628277459239e+00}
	b := [5]float64{-5.447609879822406e+01, 1.615858368580409e+02, -1.556989798598866e+02, 6.680131188771972e+01, -1.328068155288572e+01}
	c := [6]float64{-7.784894002430293e-03, -3.223964580411365e-01, -2.400758277161838e+00, -2.549732539343734e+00, 4.374664141464968e+00, 2.938163982698783e+00}
	d := [4]float64{7.784695709041462e-03, 3.224671290700398e-01, 2.445134137142996e+00, 3.754408661907416e+00}

	const pLow = 0.02425
	const pHigh = 1.0 - pLow
	var x float64
	if p < pLow {
		q := math.Sqrt(-2.0 * math.Log(p))
		x = (((((c[0]*q+c[1])*q+c[2])*q+c[3])*q+c[4])*q + c[5]) / ((((d[0]*q+d[1])*q+d[2])*q+d[3])*q + 1.0)
	} else if p <= pHigh {
		q := p - 0.5
		r := q * q
		x = (((((a[0]*r+a[1])*r+a[2])*r+a[3])*r+a[4])*r + a[5]) * q / (((((b[0]*r+b[1])*r+b[2])*r+b[3])*r+b[4])*r + 1.0)
	} else {
		q := math.Sqrt(-2.0 * math.Log(1.0-p))
		x = -(((((c[0]*q+c[1])*q+c[2])*q+c[3])*q+c[4])*q + c[5]) / ((((d[0]*q+d[1])*q+d[2])*q+d[3])*q + 1.0)
	}
	for i := 0; i < 2; i++ {
		err := NormCDF(x) - p
		u := err / NormPDF(x)
		x -= u / (1.0 + 0.5*x*u)
	}
	return x
}

// GaussLegendre integrates f on [a, b] using n-point Gauss-Legendre quadrature.
func GaussLegendre(a, b float64, n int, f func(float64) float64) float64 {
	m := (n + 1) / 2
	xm := 0.5 * (b + a)
	xl := 0.5 * (b - a)
	sum := 0.0
	for i := 1; i <= m; i++ {
		z := math.Cos(math.Pi * (float64(i) - 0.25) / (float64(n) + 0.5))
		var pp float64
		for it := 0; it < 32; it++ {
			p1 := 1.0
			p2 := 0.0
			for j := 1; j <= n; j++ {
				p3 := p2
				p2 = p1
				p1 = (float64(2*j-1)*z*p2 - float64(j-1)*p3) / float64(j)
			}
			pp = float64(n) * (z*p1 - p2) / (z*z - 1.0)
			z1 := z
			z = z1 - p1/pp
			if math.Abs(z-z1) < 1e-15 {
				break
			}
		}
		w := 2.0 / ((1.0 - z*z) * pp * pp)
		x1 := xm - xl*z
		x2 := xm + xl*z
		if math.Abs(x1-x2) < 1e-15 {
			sum += w * f(x1)
		} else {
			sum += w * (f(x1) + f(x2))
		}
	}
	return xl * sum
}

// GoldenSectionInt finds the integer parameter in [lo, hi] minimizing f using
// discrete golden-section narrowing followed by exact local neighborhood sweep.
func GoldenSectionInt(lo, hi int, f func(int) float64) (int, float64) {
	if lo >= hi {
		return lo, f(lo)
	}
	if hi-lo <= 16 {
		bestK := lo
		bestV := f(lo)
		for k := lo + 1; k <= hi; k++ {
			v := f(k)
			if v < bestV {
				bestV = v
				bestK = k
			}
		}
		return bestK, bestV
	}
	const invPhi = 0.6180339887498949
	a, b := lo, hi
	for b-a > 8 {
		c := b - int(math.Round(invPhi*float64(b-a)))
		d := a + int(math.Round(invPhi*float64(b-a)))
		if c == d {
			if c > a {
				c--
			} else {
				d++
			}
		}
		if f(c) <= f(d) {
			b = d
		} else {
			a = c
		}
	}
	bestK := a
	bestV := f(a)
	for k := a + 1; k <= b; k++ {
		v := f(k)
		if v < bestV {
			bestV = v
			bestK = k
		}
	}
	return bestK, bestV
}
