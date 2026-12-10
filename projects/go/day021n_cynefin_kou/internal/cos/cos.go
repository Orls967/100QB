package cos

import (
	"cynefin/internal/kou"
	"cynefin/internal/merton"
	"math"
	"math/cmplx"
)

type Greeks struct {
	Delta float64
	Gamma float64
	Vega  float64
}

func chi(k int, a, b, c, d float64) float64 {
	if k == 0 {
		return math.Exp(d) - math.Exp(c)
	}
	w := float64(k) * math.Pi / (b - a)
	num := math.Cos(w*(d-a))*math.Exp(d) - math.Cos(w*(c-a))*math.Exp(c) +
		w*math.Sin(w*(d-a))*math.Exp(d) - w*math.Sin(w*(c-a))*math.Exp(c)
	return num / (1.0 + w*w)
}

func psi(k int, a, b, c, d float64) float64 {
	if k == 0 {
		return d - c
	}
	w := float64(k) * math.Pi / (b - a)
	return (math.Sin(w*(d-a)) - math.Sin(w*(c-a))) / w
}

func truncationBounds(c1, c2, c4, L float64) (a, b float64) {
	half := L * math.Sqrt(math.Abs(c2)+math.Sqrt(math.Abs(c4)))
	return c1 - half, c1 + half
}

func priceFromCharFunc(
	S0, K, r, T float64,
	c1, c2, c4 float64,
	cf func(complex128) complex128,
	N int,
	L float64,
	optType string, // "call", "put", "digital_call"
) float64 {
	a, b := truncationBounds(c1, c2, c4, L)
	x0 := math.Log(S0 / K)
	// Center around x0 + c1
	a += x0
	b += x0
	// Ensure [0, b] or [a, 0] is covered for payoff integration
	if a > -0.5 {
		a = -0.5
	}
	if b < 0.5 {
		b = 0.5
	}

	disc := math.Exp(-r * T)
	sum := 0.0
	for k := 0; k < N; k++ {
		w := float64(k) * math.Pi / (b - a)
		u := complex(w, 0)
		phi := cf(u) * cmplx.Exp(complex(0, w*(x0-a)))
		var uk float64
		switch optType {
		case "call":
			uk = (2.0 / (b - a)) * (chi(k, a, b, 0.0, b) - psi(k, a, b, 0.0, b))
		case "put":
			uk = (2.0 / (b - a)) * (-chi(k, a, b, a, 0.0) + psi(k, a, b, a, 0.0))
		case "digital_call":
			uk = (2.0 / (b - a)) * psi(k, a, b, 0.0, b)
		}
		term := real(phi) * uk
		if k == 0 {
			term *= 0.5
		}
		sum += term
	}
	if optType == "digital_call" {
		return math.Max(0.0, disc*sum)
	}
	return math.Max(0.0, K*disc*sum)
}

func PriceKou(p kou.Params, N int, L float64, optType string) float64 {
	c1, c2, _, c4, _, _ := p.Cumulants()
	return priceFromCharFunc(p.S0, p.K, p.R, p.T, c1, c2, c4, p.CharFunc, N, L, optType)
}

func PriceMerton(p merton.Params, N int, L float64, optType string) float64 {
	c1, c2, _, c4, _, _ := p.Cumulants()
	return priceFromCharFunc(p.S0, p.K, p.R, p.T, c1, c2, c4, p.CharFunc, N, L, optType)
}

// GreeksKou computes analytical Delta, Gamma, and Vega from the COS expansion.
func GreeksKou(p kou.Params, N int, L float64, isCall bool) Greeks {
	c1, c2, _, c4, _, _ := p.Cumulants()
	a, b := truncationBounds(c1, c2, c4, L)
	x0 := math.Log(p.S0 / p.K)
	a += x0
	b += x0
	if a > -0.5 {
		a = -0.5
	}
	if b < 0.5 {
		b = 0.5
	}

	disc := math.Exp(-p.R * p.T)
	var sumDelta, sumGamma, sumVega float64
	for k := 0; k < N; k++ {
		w := float64(k) * math.Pi / (b - a)
		u := complex(w, 0)
		phi := p.CharFunc(u)
		rot := phi * cmplx.Exp(complex(0, w*(x0-a)))
		var uk float64
		if isCall {
			uk = (2.0 / (b - a)) * (chi(k, a, b, 0.0, b) - psi(k, a, b, 0.0, b))
		} else {
			uk = (2.0 / (b - a)) * (-chi(k, a, b, a, 0.0) + psi(k, a, b, a, 0.0))
		}
		// d(rot)/dx0 = i*w*rot ; d2(rot)/dx0^2 = -w^2*rot
		dRot := complex(0, w) * rot
		d2Rot := complex(-w*w, 0) * rot

		// d(phi)/d(sigma) = phi * T * (-sigma*u^2 - i*u*sigma)
		dPhiSig := phi * complex(p.T, 0) * (complex(-p.Sigma, 0)*u*u - 1i*u*complex(p.Sigma, 0))
		dRotSig := dPhiSig * cmplx.Exp(complex(0, w*(x0-a)))

		wt := 1.0
		if k == 0 {
			wt = 0.5
		}
		sumDelta += wt * real(dRot) * uk
		sumGamma += wt * real(d2Rot-dRot) * uk
		sumVega += wt * real(dRotSig) * uk
	}

	return Greeks{
		Delta: (p.K / p.S0) * disc * sumDelta,
		Gamma: (p.K / (p.S0 * p.S0)) * disc * sumGamma,
		Vega:  p.K * disc * sumVega,
	}
}
