package special

import "math"

const (
	invSqrt2Pi    = 0.39894228040143267793994605993438
	invSqrt2      = 1.0 / math.Sqrt2
	twoOverSqrtPi = 2.0 / math.SqrtPi
	sqrtTwoOverPi = 0.79788456080286535587989211986876
)

// NormCDF returns the standard normal CDF using math.Erfc.
func NormCDF(x float64) float64 {
	return 0.5 * math.Erfc(-x*invSqrt2)
}

// NormPDF returns the standard normal PDF.
func NormPDF(x float64) float64 {
	return invSqrt2Pi * math.Exp(-0.5*x*x)
}

// Erfcx returns exp(x^2) * erfc(x) without underflow/overflow for x >= 0.
func Erfcx(x float64) float64 {
	if x <= 20.0 {
		return math.Exp(x*x) * math.Erfc(x)
	}
	// Lentz continued fraction for exp(x^2)*erfc(x) = (1/sqrt(pi)) / (x + (1/2)/(x + (2/2)/(x + ...)))
	const tiny = 1e-300
	f := x
	c := f
	d := 0.0
	for n := 1; n <= 40; n++ {
		an := 0.5 * float64(n)
		d = x + an*d
		if math.Abs(d) < tiny {
			d = tiny
		}
		c = x + an/c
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
	return (0.5 * twoOverSqrtPi) / f
}

// InvMills returns the inverse Mills ratio h(x) = phi(x) / N(x) stably for all x.
func InvMills(x float64) float64 {
	if x >= -4.0 {
		return NormPDF(x) / NormCDF(x)
	}
	return sqrtTwoOverPi / Erfcx(-x*invSqrt2)
}

// NormCDFTaylorCF computes N(x) independently via Taylor series (|x|<=2.5)
// and Lentz continued fraction for erfc (|x|>2.5) (Anchor A1).
func NormCDFTaylorCF(x float64) float64 {
	if math.Abs(x) <= 2.5 {
		// erf(z) = (2/sqrt(pi)) * sum_{k=0}^inf (-1)^k z^{2k+1} / (k! (2k+1))
		z := x * invSqrt2
		z2 := z * z
		term := z
		sum := z
		for k := 1; k <= 50; k++ {
			term *= -z2 / float64(k)
			add := term / float64(2*k+1)
			sum += add
			if math.Abs(add) < 1e-16*math.Abs(sum) {
				break
			}
		}
		return 0.5 * (1.0 + twoOverSqrtPi*sum)
	}
	// Continued fraction for erfc(z) = (e^{-z^2}/sqrt(pi)) * 1/(z + 1/2/(z + 2/2/(z + ...)))
	ax := math.Abs(x)
	z := ax * invSqrt2
	const tiny = 1e-300
	f := z
	if f == 0 {
		f = tiny
	}
	c := f
	d := 0.0
	for n := 1; n <= 100; n++ {
		an := 0.5 * float64(n)
		d = z + an*d
		if math.Abs(d) < tiny {
			d = tiny
		}
		c = z + an/c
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
	erfcZ := math.Exp(-z*z) * (0.5 * twoOverSqrtPi) / f
	if x >= 0 {
		return 1.0 - 0.5*erfcZ
	}
	return 0.5 * erfcZ
}

// GaussLegendre10 returns 10-point Gauss-Legendre nodes and weights on [-1, 1].
func GaussLegendre10() ([10]float64, [10]float64) {
	nodes := [10]float64{
		-0.9739065285171717, -0.8650633666889845, -0.6794095682990244, -0.4333953941292472, -0.1488743389816312,
		0.1488743389816312, 0.4333953941292472, 0.6794095682990244, 0.8650633666889845, 0.9739065285171717,
	}
	weights := [10]float64{
		0.0666713443086881, 0.1494513491505806, 0.2190863625159820, 0.2692667193099963, 0.2955242247147529,
		0.2955242247147529, 0.2692667193099963, 0.2190863625159820, 0.1494513491505806, 0.0666713443086881,
	}
	return nodes, weights
}

// MertonLognormalQuad4000 computes E = e^{-rT} E_Q[(V_T - D)^+] via 400-panel x 10-pt
// Gauss-Legendre quadrature (4000 points) over z in [-10, 10] (Anchor A2).
func MertonLognormalQuad4000(v, sigV, d, r, t float64) float64 {
	nodes, weights := GaussLegendre10()
	const panels = 400
	sqrtT := math.Sqrt(t)
	drift := (r - 0.5*sigV*sigV) * t
	vol := sigV * sqrtT
	zStar := (math.Log(d/v) - drift) / vol
	a := math.Max(zStar, -10.0)
	b := 10.0
	if a >= b {
		return 0.0
	}
	h := (b - a) / float64(panels)
	halfH := 0.5 * h
	df := math.Exp(-r * t)

	sum := 0.0
	for p := 0; p < panels; p++ {
		mid := a + (float64(p)+0.5)*h
		for k := 0; k < 10; k++ {
			z := mid + halfH*nodes[k]
			vt := v * math.Exp(drift+vol*z)
			if vt > d {
				sum += weights[k] * (vt - d) * NormPDF(z)
			}
		}
	}
	return df * halfH * sum
}
