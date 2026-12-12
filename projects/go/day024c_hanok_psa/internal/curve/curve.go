package curve

import "math"

// Nelson–Siegel base curve parameters locked in SPEC.md.
const (
	Beta0          = 0.045
	Beta1          = -0.01
	Beta2          = 0.01
	Tau            = 2.0
	MortgageSpread = 0.015
)

// ForwardRate evaluates the shifted Nelson–Siegel instantaneous forward rate f(0, t; L).
func ForwardRate(t, levelShift float64) float64 {
	x := t / Tau
	e := math.Exp(-x)
	return (Beta0 + levelShift) + Beta1*e + Beta2*x*e
}

// NegLogP0 evaluates -ln P(0, t; L) = integral_0^t f(0, u; L) du in closed form.
func NegLogP0(t, levelShift float64) float64 {
	if t == 0.0 {
		return 0.0
	}
	e := math.Exp(-t / Tau)
	return (Beta0+levelShift)*t + (Beta1+Beta2)*Tau*(1.0-e) - Beta2*t*e
}

// DiscountP0 evaluates the initial zero-coupon bond price P(0, t; L).
func DiscountP0(t, levelShift float64) float64 {
	if t == 0.0 {
		return 1.0
	}
	return math.Exp(-NegLogP0(t, levelShift))
}

// ZeroYield evaluates the continuously compounded zero yield -ln P(0, t; L) / t.
func ZeroYield(t, levelShift float64) float64 {
	if t <= 0.0 {
		return Beta0 + levelShift + Beta1
	}
	return NegLogP0(t, levelShift) / t
}

// ParSwap10Y computes the 10-year annual par swap rate from discount factors P(t, t+k), k=1..10.
func ParSwap10Y(pk [10]float64) float64 {
	sum := pk[0] + pk[1] + pk[2] + pk[3] + pk[4] + pk[5] + pk[6] + pk[7] + pk[8] + pk[9]
	return (1.0 - pk[9]) / sum
}

// InitialMortgageRate computes m(0; L) = S_10(0; L) + 1.5%.
func InitialMortgageRate(levelShift float64) float64 {
	var pk [10]float64
	for k := 1; k <= 10; k++ {
		pk[k-1] = DiscountP0(float64(k), levelShift)
	}
	return ParSwap10Y(pk) + MortgageSpread
}
