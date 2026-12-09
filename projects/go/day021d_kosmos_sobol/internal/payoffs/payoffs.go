package payoffs

import (
	"math"

	"github.com/Orls967/100QB/go/day021d_kosmos_sobol/internal/normal"
	"github.com/Orls967/100QB/go/day021d_kosmos_sobol/internal/paths"
	"github.com/Orls967/100QB/go/day021d_kosmos_sobol/internal/rng"
)

// OptionParams holds the synthetic option parameters (not market-calibrated).
type OptionParams struct {
	S0    float64
	K     float64
	R     float64
	Sigma float64
	T     float64
}

// DefaultOptionParams returns S0=100, K=100, r=0.05, sigma=0.2, T=1.
func DefaultOptionParams() OptionParams {
	return OptionParams{
		S0:    100.0,
		K:     100.0,
		R:     0.05,
		Sigma: 0.20,
		T:     1.0,
	}
}

// GeoExact returns the exact closed-form price of a discrete geometric Asian call option.
// For d=1, this reduces identically to the Black-Scholes call price.
func GeoExact(d int, p OptionParams) float64 {
	df := float64(d)
	m := math.Log(p.S0) + (p.R-0.5*p.Sigma*p.Sigma)*p.T*(df+1.0)/(2.0*df)
	v := p.Sigma * p.Sigma * p.T * (df + 1.0) * (2.0*df + 1.0) / (6.0 * df * df)
	sqrtV := math.Sqrt(v)
	d1 := (m + v - math.Log(p.K)) / sqrtV
	d2 := d1 - sqrtV
	return math.Exp(-p.R*p.T) * (math.Exp(m+0.5*v)*normal.CDF(d1) - p.K*normal.CDF(d2))
}

// BlackScholesCall returns the exact European call price for verification against GeoExact(1, p).
func BlackScholesCall(p OptionParams) float64 {
	sqrtT := math.Sqrt(p.T)
	d1 := (math.Log(p.S0/p.K) + (p.R+0.5*p.Sigma*p.Sigma)*p.T) / (p.Sigma * sqrtT)
	d2 := d1 - p.Sigma*sqrtT
	return p.S0*normal.CDF(d1) - p.K*math.Exp(-p.R*p.T)*normal.CDF(d2)
}

// AsianPayoffs computes both the discounted geometric Asian call (geo) and
// discounted arithmetic Asian call (ari) from a Brownian path w[0..d-1].
func AsianPayoffs(w []float64, p OptionParams) (geo, ari float64) {
	d := len(w)
	dt := p.T / float64(d)
	drift := p.R - 0.5*p.Sigma*p.Sigma
	disc := math.Exp(-p.R * p.T)

	sumLog := 0.0
	sumS := 0.0
	for i := 0; i < d; i++ {
		ti := float64(i+1) * dt
		logS := math.Log(p.S0) + drift*ti + p.Sigma*w[i]
		sumLog += logS
		sumS += math.Exp(logS)
	}
	invD := 1.0 / float64(d)
	gMean := math.Exp(sumLog * invD)
	aMean := sumS * invD
	if gMean > p.K {
		geo = disc * (gMean - p.K)
	}
	if aMean > p.K {
		ari = disc * (aMean - p.K)
	}
	return geo, ari
}

// ARICVEstimate computes an independent benchmark price and SE for the discrete arithmetic Asian call
// using Monte Carlo with the exact geometric Asian call as a control variate.
func ARICVEstimate(d int, p OptionParams, nPaths int, seed uint64) (estimate, se float64) {
	b, _ := paths.NewBuilder(d, p.T, paths.KindStandard)
	gen := rng.NewXoshiro256PP(seed)
	z := make([]float64, d)
	w := make([]float64, d)
	geoExact := GeoExact(d, p)

	var sumA, sumG, sumAA, sumGG, sumAG float64
	for i := 0; i < nPaths; i++ {
		for j := 0; j < d; j++ {
			z[j] = normal.InvCDF(gen.NextFloat64())
		}
		b.Generate(z, w)
		g, a := AsianPayoffs(w, p)
		sumA += a
		sumG += g
		sumAA += a * a
		sumGG += g * g
		sumAG += a * g
	}
	fn := float64(nPaths)
	meanA := sumA / fn
	meanG := sumG / fn
	varA := (sumAA - fn*meanA*meanA) / (fn - 1.0)
	varG := (sumGG - fn*meanG*meanG) / (fn - 1.0)
	covAG := (sumAG - fn*meanA*meanG) / (fn - 1.0)

	cStar := 1.0
	if varG > 0 {
		cStar = covAG / varG
	}
	estimate = meanA - cStar*(meanG-geoExact)
	varCV := varA - 2.0*cStar*covAG + cStar*cStar*varG
	if varCV < 0 {
		varCV = 0
	}
	se = math.Sqrt(varCV / fn)
	return estimate, se
}

// PRD evaluates the product integrand f(u) = prod_{j=1}^d (1 + c_j (u_j - 0.5)),
// where c_j = sqrt(12 * a0) * j^(-gamma).
func PRD(u []float64, gamma, a0 float64) float64 {
	cScale := math.Sqrt(12.0 * a0)
	prod := 1.0
	for j, uj := range u {
		cj := cScale * math.Pow(float64(j+1), -gamma)
		prod *= 1.0 + cj*(uj-0.5)
	}
	return prod
}

// PRDExactVar returns the exact variance prod_{j=1}^d (1 + a_j) - 1, where a_j = a0 * j^(-2*gamma).
func PRDExactVar(d int, gamma, a0 float64) float64 {
	p := 1.0
	for j := 1; j <= d; j++ {
		aj := a0 * math.Pow(float64(j), -2.0*gamma)
		p *= 1.0 + aj
	}
	return p - 1.0
}

// PRDEffectiveDim returns the analytic truncation effective dimension d_eff:
// smallest k <= d such that (prod_{j<=k}(1+a_j) - 1) / (prod_{j<=d}(1+a_j) - 1) >= threshold.
func PRDEffectiveDim(d int, gamma, a0, threshold float64) int {
	totalVar := PRDExactVar(d, gamma, a0)
	if totalVar <= 0 {
		return 1
	}
	p := 1.0
	for k := 1; k <= d; k++ {
		ak := a0 * math.Pow(float64(k), -2.0*gamma)
		p *= 1.0 + ak
		if (p-1.0)/totalVar >= threshold {
			return k
		}
	}
	return d
}

// ODD evaluates the odd negative-control integrand g(z) = sum_{j=1}^d z_j on standard normal variates.
func ODD(z []float64) float64 {
	sum := 0.0
	for _, zi := range z {
		sum += zi
	}
	return sum
}
