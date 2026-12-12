package spread

import (
	"day024c_hanok_psa/internal/hullwhite"
	"math"
)

const (
	// BrentTol is the locked root-finding tolerance for OAS and Z-spread.
	BrentTol = 1e-12
	// BrentMaxIter is the maximum iterations allowed for Brent root-finding.
	BrentMaxIter = 120
	// OASBump is the ±1 bp finite difference step for ∂price/∂OAS.
	OASBump = 1e-4
)

// PriceFromDCF computes sum_i meanDCF[i] * exp(-spread * (i+1)/12).
func PriceFromDCF(meanDCF []float64, sp float64) float64 {
	sum := 0.0
	for i, dcf := range meanDCF {
		sum += dcf * math.Exp(-sp*float64(i+1)*hullwhite.DT)
	}
	return sum
}

// PriceStatic computes sum_i staticCF[i] * P0[i] * exp(-z * (i+1)/12).
func PriceStatic(staticCF, p0 []float64, z float64) float64 {
	sum := 0.0
	for i, cf := range staticCF {
		sum += cf * p0[i] * math.Exp(-z*float64(i+1)*hullwhite.DT)
	}
	return sum
}

// Brent finds a root of f in [lo, hi] using Brent's method to tolerance tol.
func Brent(f func(float64) float64, lo, hi, tol float64, maxIter int) (float64, bool) {
	a, b := lo, hi
	fa, fb := f(a), f(b)
	if math.IsNaN(fa) || math.IsNaN(fb) {
		return math.NaN(), false
	}
	// Expand bracket if needed.
	for expand := 0; expand < 8 && fa*fb > 0.0; expand++ {
		width := b - a
		a -= width
		b += width
		fa, fb = f(a), f(b)
		if math.IsNaN(fa) || math.IsNaN(fb) {
			return math.NaN(), false
		}
	}
	if fa*fb > 0.0 {
		return math.NaN(), false
	}
	if math.Abs(fa) < math.Abs(fb) {
		a, b = b, a
		fa, fb = fb, fa
	}
	c, fc := a, fa
	d, e := b-a, b-a
	const eps = 2.220446049250313e-16

	for iter := 0; iter < maxIter; iter++ {
		if (fb > 0.0 && fc > 0.0) || (fb < 0.0 && fc < 0.0) {
			c, fc = a, fa
			d, e = b-a, b-a
		}
		if math.Abs(fc) < math.Abs(fb) {
			a, b, c = b, c, b
			fa, fb, fc = fb, fc, fb
		}
		tol1 := 2.0*eps*math.Abs(b) + 0.5*tol
		xm := 0.5 * (c - b)
		if math.Abs(xm) <= tol1 || fb == 0.0 {
			return b, true
		}
		if math.Abs(e) >= tol1 && math.Abs(fa) > math.Abs(fb) {
			s := fb / fa
			var p, q float64
			if a == c {
				p = 2.0 * xm * s
				q = 1.0 - s
			} else {
				q = fa / fc
				r := fb / fc
				p = s * (2.0*xm*q*(q-r) - (b-a)*(r-1.0))
				q = (q - 1.0) * (r - 1.0) * (s - 1.0)
			}
			if p > 0.0 {
				q = -q
			} else {
				p = -p
			}
			min1 := 3.0*xm*q - math.Abs(tol1*q)
			min2 := math.Abs(e * q)
			if 2.0*p < math.Min(min1, min2) {
				e = d
				d = p / q
			} else {
				d = xm
				e = d
			}
		} else {
			d = xm
			e = d
		}
		a, fa = b, fb
		if math.Abs(d) > tol1 {
			b += d
		} else if xm >= 0.0 {
			b += tol1
		} else {
			b -= tol1
		}
		fb = f(b)
		if math.IsNaN(fb) {
			return math.NaN(), false
		}
	}
	return b, math.Abs(fb) <= 1e-9
}

// SolveOAS solves PriceFromDCF(meanDCF, oas) == targetPrice via Brent (asymmetric bracket around 50 bp).
func SolveOAS(meanDCF []float64, targetPrice float64) (float64, bool) {
	return Brent(func(sp float64) float64 {
		return PriceFromDCF(meanDCF, sp) - targetPrice
	}, -0.25, 0.50, BrentTol, BrentMaxIter)
}

// SolveZSpread solves PriceStatic(staticCF, p0, z) == targetPrice via Brent.
func SolveZSpread(staticCF, p0 []float64, targetPrice float64) (float64, float64, bool) {
	z, ok := Brent(func(sp float64) float64 {
		return PriceStatic(staticCF, p0, sp) - targetPrice
	}, -0.25, 0.50, BrentTol, BrentMaxIter)
	if !ok {
		return z, math.NaN(), false
	}
	res := math.Abs(PriceStatic(staticCF, p0, z) - targetPrice)
	return z, res, true
}

// SpreadSE computes se_spread = se_price / |dPrice/dOAS| using ±1 bp central difference on OAS.
func SpreadSE(meanDCF []float64, oas0, sePrice float64) float64 {
	pUp := PriceFromDCF(meanDCF, oas0+OASBump)
	pDn := PriceFromDCF(meanDCF, oas0-OASBump)
	deriv := (pUp - pDn) / (2.0 * OASBump)
	if deriv == 0.0 || math.IsNaN(deriv) {
		return math.NaN()
	}
	return sePrice / math.Abs(deriv)
}
