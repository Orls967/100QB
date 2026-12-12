package dist

import "math"

// Family identifies one of the 6 loss distribution families.
type Family string

const (
	FamGauss Family = "gauss"
	FamGamma Family = "gamma"
	FamUnif  Family = "unif"
	FamBern  Family = "bern"
	FamConst Family = "const"
	FamTruncT Family = "trunc_t"
)

// Spec defines one of the 17 locked loss distributions.
type Spec struct {
	Key        string
	Family     Family
	Param1     float64 // sigma (gauss), k (gamma), c (unif/const), p (bern), B (trunc_t)
	Param2     float64 // a=5 for bern, nu=3 for trunc_t
	HasClosed  bool
	HasEssSup  bool
	EssSup     float64
	ThetaGroup string // "standard", "gauss2", "low"
}

// All17 returns the 17 locked loss distributions.
func All17() []Spec {
	return []Spec{
		{Key: "gauss_05", Family: FamGauss, Param1: 0.5, HasClosed: true, ThetaGroup: "standard"},
		{Key: "gauss_10", Family: FamGauss, Param1: 1.0, HasClosed: true, ThetaGroup: "standard"},
		{Key: "gauss_20", Family: FamGauss, Param1: 2.0, HasClosed: true, ThetaGroup: "gauss2"},
		{Key: "gamma_1", Family: FamGamma, Param1: 1.0, HasClosed: true, ThetaGroup: "low"},
		{Key: "gamma_2", Family: FamGamma, Param1: 2.0, HasClosed: true, ThetaGroup: "low"},
		{Key: "gamma_4", Family: FamGamma, Param1: 4.0, HasClosed: true, ThetaGroup: "low"},
		{Key: "unif_1", Family: FamUnif, Param1: 1.0, HasClosed: true, HasEssSup: true, EssSup: 1.0, ThetaGroup: "standard"},
		{Key: "unif_2", Family: FamUnif, Param1: 2.0, HasClosed: true, HasEssSup: true, EssSup: 2.0, ThetaGroup: "standard"},
		{Key: "unif_4", Family: FamUnif, Param1: 4.0, HasClosed: true, HasEssSup: true, EssSup: 4.0, ThetaGroup: "standard"},
		{Key: "bern_001", Family: FamBern, Param1: 0.01, Param2: 5.0, HasClosed: true, HasEssSup: true, EssSup: 5.0, ThetaGroup: "standard"},
		{Key: "bern_005", Family: FamBern, Param1: 0.05, Param2: 5.0, HasClosed: true, HasEssSup: true, EssSup: 5.0, ThetaGroup: "standard"},
		{Key: "bern_010", Family: FamBern, Param1: 0.10, Param2: 5.0, HasClosed: true, HasEssSup: true, EssSup: 5.0, ThetaGroup: "standard"},
		{Key: "bern_030", Family: FamBern, Param1: 0.30, Param2: 5.0, HasClosed: true, HasEssSup: true, EssSup: 5.0, ThetaGroup: "standard"},
		{Key: "const_3", Family: FamConst, Param1: 3.0, HasClosed: true, HasEssSup: true, EssSup: 3.0, ThetaGroup: "standard"},
		{Key: "t3_10", Family: FamTruncT, Param1: 10.0, Param2: 3.0, HasClosed: false, HasEssSup: true, EssSup: 10.0, ThetaGroup: "low"},
		{Key: "t3_20", Family: FamTruncT, Param1: 20.0, Param2: 3.0, HasClosed: false, HasEssSup: true, EssSup: 20.0, ThetaGroup: "low"},
		{Key: "t3_40", Family: FamTruncT, Param1: 40.0, Param2: 3.0, HasClosed: false, HasEssSup: true, EssSup: 40.0, ThetaGroup: "low"},
	}
}

// ClosedFormRho returns exact analytical rho_theta(L) for distributions with closed-form CGF.
func ClosedFormRho(sp Spec, theta float64) (float64, bool) {
	switch sp.Family {
	case FamGauss:
		return 0.5 * theta * sp.Param1 * sp.Param1, true
	case FamGamma:
		return -(sp.Param1 / theta) * math.Log(1.0-theta), true
	case FamUnif:
		c := sp.Param1
		tc := theta * c
		if tc < 1e-8 {
			return 0.5*c + (tc*c)/12.0, true
		}
		// (1/theta) * ln((exp(tc) - 1) / tc) computed overflow-safely
		if tc > 50.0 {
			return (tc + math.Log(1.0-math.Exp(-tc)) - math.Log(tc)) / theta, true
		}
		return math.Log(math.Expm1(tc)/tc) / theta, true
	case FamBern:
		p, a := sp.Param1, sp.Param2
		ta := theta * a
		if ta > 50.0 {
			return (ta + math.Log(p+(1.0-p)*math.Exp(-ta))) / theta, true
		}
		return math.Log((1.0-p)+p*math.Exp(ta)) / theta, true
	case FamConst:
		return sp.Param1, true
	default:
		return math.NaN(), false
	}
}

// PDF evaluates unnormalized or exact density at x for continuous distributions.
func PDF(sp Spec, x float64) float64 {
	switch sp.Family {
	case FamGauss:
		s := sp.Param1
		z := x / s
		return math.Exp(-0.5*z*z) / (s * math.Sqrt(2.0*math.Pi))
	case FamGamma:
		if x < 0.0 {
			return 0.0
		}
		k := sp.Param1
		if k == 1.0 {
			return math.Exp(-x)
		}
		if x == 0.0 {
			return 0.0
		}
		lg, _ := math.Lgamma(k)
		return math.Exp((k-1.0)*math.Log(x) - x - lg)
	case FamUnif:
		if x < 0.0 || x > sp.Param1 {
			return 0.0
		}
		return 1.0 / sp.Param1
	case FamTruncT:
		B := sp.Param1
		if x < -B || x > B {
			return 0.0
		}
		nu := sp.Param2 // 3.0
		return math.Pow(1.0+(x*x)/nu, -0.5*(nu+1.0))
	default:
		return 0.0
	}
}
