package special

import "math"

const (
	invSqrt2   = 0.70710678118654752440
	invSqrt2Pi = 0.39894228040143267794
)

func NormPDF(x float64) float64 {
	return invSqrt2Pi * math.Exp(-0.5*x*x)
}

func NormCDF(x float64) float64 {
	return 0.5 * math.Erfc(-x*invSqrt2)
}

// InvNormCDF implements Acklam's rational approximation + 1 Halley refinement step.
func InvNormCDF(p float64) float64 {
	if p <= 0.0 {
		return math.Inf(-1)
	}
	if p >= 1.0 {
		return math.Inf(1)
	}
	if p == 0.5 {
		return 0.0
	}
	a := [6]float64{
		-3.969683028665376e+01, 2.209460984245205e+02, -2.759285104469687e+02,
		1.383577518672690e+02, -3.066479806614716e+01, 2.506628277459239e+00,
	}
	b := [5]float64{
		-5.447609879822406e+01, 1.615858368580409e+02, -1.556989798598866e+02,
		6.680131188771972e+01, -1.328068155288572e+01,
	}
	c := [6]float64{
		-7.784894002430293e-03, -3.223964580411365e-01, -2.400758277161838e+00,
		-2.549732539343734e+00, 4.374664141464968e+00, 2.938163982698783e+00,
	}
	d := [4]float64{
		7.784695709041462e-03, 3.224671290700398e-01, 2.445134137142996e+00, 3.754408661907416e+00,
	}
	const pLow = 0.02425
	const pHigh = 1.0 - pLow

	var x float64
	if p < pLow {
		q := math.Sqrt(-2.0 * math.Log(p))
		x = (((((c[0]*q+c[1])*q+c[2])*q+c[3])*q+c[4])*q + c[5]) /
			((((d[0]*q+d[1])*q+d[2])*q+d[3])*q + 1.0)
	} else if p <= pHigh {
		q := p - 0.5
		r := q * q
		x = (((((a[0]*r+a[1])*r+a[2])*r+a[3])*r+a[4])*r + a[5]) * q /
			(((((b[0]*r+b[1])*r+b[2])*r+b[3])*r+b[4])*r + 1.0)
	} else {
		q := math.Sqrt(-2.0 * math.Log(1.0-p))
		x = -(((((c[0]*q+c[1])*q+c[2])*q+c[3])*q+c[4])*q + c[5]) /
			((((d[0]*q+d[1])*q+d[2])*q+d[3])*q + 1.0)
	}
	err := NormCDF(x) - p
	pdf := NormPDF(x)
	if pdf > 1e-16 {
		u := err / pdf
		x -= u / (1.0 + 0.5*x*u)
	}
	return x
}

func BSCall(S0, K, r, q, sigma, T float64) float64 {
	if T <= 0.0 {
		return math.Max(S0-K, 0.0)
	}
	if sigma <= 0.0 {
		return math.Max(S0*math.Exp(-q*T)-K*math.Exp(-r*T), 0.0)
	}
	vol := sigma * math.Sqrt(T)
	d1 := (math.Log(S0/K) + (r-q+0.5*sigma*sigma)*T) / vol
	d2 := d1 - vol
	return S0*math.Exp(-q*T)*NormCDF(d1) - K*math.Exp(-r*T)*NormCDF(d2)
}

func BSPut(S0, K, r, q, sigma, T float64) float64 {
	if T <= 0.0 {
		return math.Max(K-S0, 0.0)
	}
	if sigma <= 0.0 {
		return math.Max(K*math.Exp(-r*T)-S0*math.Exp(-q*T), 0.0)
	}
	vol := sigma * math.Sqrt(T)
	d1 := (math.Log(S0/K) + (r-q+0.5*sigma*sigma)*T) / vol
	d2 := d1 - vol
	return K*math.Exp(-r*T)*NormCDF(-d2) - S0*math.Exp(-q*T)*NormCDF(-d1)
}

func BSDigitalCall(S0, K, r, q, sigma, T float64) float64 {
	if T <= 0.0 {
		if S0 > K {
			return 1.0
		}
		return 0.0
	}
	vol := sigma * math.Sqrt(T)
	d2 := (math.Log(S0/K) + (r-q-0.5*sigma*sigma)*T) / vol
	return math.Exp(-r*T) * NormCDF(d2)
}

func BSVega(S0, K, r, q, sigma, T float64) float64 {
	if T <= 0.0 || sigma <= 0.0 {
		return 0.0
	}
	sqrtT := math.Sqrt(T)
	vol := sigma * sqrtT
	d1 := (math.Log(S0/K) + (r-q+0.5*sigma*sigma)*T) / vol
	return S0 * math.Exp(-q*T) * NormPDF(d1) * sqrtT
}
