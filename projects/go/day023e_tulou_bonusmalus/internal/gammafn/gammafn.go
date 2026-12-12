package gammafn

import "math"

// LogGamma computes ln(Gamma(x)) for x > 0 using math.Lgamma.
func LogGamma(x float64) float64 {
	v, _ := math.Lgamma(x)
	return v
}

// RegIncGammaP computes the regularized lower incomplete gamma function P(a, x) = gamma(a, x) / Gamma(a).
func RegIncGammaP(a, x float64) float64 {
	if x <= 0.0 {
		return 0.0
	}
	if x < a+1.0 {
		// Series expansion
		ap := a
		sum := 1.0 / a
		del := sum
		for n := 1; n <= 500; n++ {
			ap += 1.0
			del *= x / ap
			sum += del
			if math.Abs(del) <= math.Abs(sum)*1e-15 {
				break
			}
		}
		return sum * math.Exp(-x+a*math.Log(x)-LogGamma(a))
	}
	// Continued fraction for Q(a, x) via modified Lentz method
	const tiny = 1e-300
	b := x + 1.0 - a
	c := 1.0 / tiny
	d := 1.0 / b
	h := d
	for i := 1; i <= 500; i++ {
		an := -float64(i) * (float64(i) - a)
		b += 2.0
		d = an*d + b
		if math.Abs(d) < tiny {
			d = tiny
		}
		c = b + an/c
		if math.Abs(c) < tiny {
			c = tiny
		}
		d = 1.0 / d
		del := d * c
		h *= del
		if math.Abs(del-1.0) <= 1e-15 {
			break
		}
	}
	q := math.Exp(-x+a*math.Log(x)-LogGamma(a)) * h
	return 1.0 - q
}

// GammaQuantile finds lambda_max such that P(a, (a/m)*lambda_max) = targetProb via bisection.
func GammaQuantile(a, m, targetProb float64) float64 {
	beta := a / m
	lo := 0.0
	hi := m
	for RegIncGammaP(a, beta*hi) < targetProb {
		hi *= 2.0
	}
	for iter := 0; iter < 80; iter++ {
		mid := 0.5 * (lo + hi)
		if RegIncGammaP(a, beta*mid) < targetProb {
			lo = mid
		} else {
			hi = mid
		}
	}
	return 0.5 * (lo + hi)
}

// NegBinPMF computes the exact Poisson(lambda)-Gamma(a, mean=m) mixture probability
// P(N = n) = C(n + a - 1, n) * (beta/(beta+1))^a * (1/(beta+1))^n for Anchor A3.
func NegBinPMF(n int, a, m float64) float64 {
	beta := a / m
	p := beta / (beta + 1.0)
	logCoeff := LogGamma(float64(n)+a) - LogGamma(a) - LogGamma(float64(n)+1.0)
	return math.Exp(logCoeff + a*math.Log(p) + float64(n)*math.Log(1.0-p))
}
