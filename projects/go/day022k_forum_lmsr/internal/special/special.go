package special

import (
	"math"
	"math/big"
)

const eulerMascheroni = 0.57721566490153286060651209008240243104215933593992

// Digamma computes psi(x) = d/dx ln Gamma(x) for x > 0 via upward recurrence + Bernoulli asymptotic expansion.
func Digamma(x float64) float64 {
	if x <= 0 || math.IsNaN(x) || math.IsInf(x, 0) {
		return math.NaN()
	}
	acc := 0.0
	for x < 12.0 {
		acc -= 1.0 / x
		x += 1.0
	}
	inv := 1.0 / x
	inv2 := inv * inv
	// Asymptotic expansion: ln(x) - 1/(2x) - sum_{k>=1} B_{2k}/(2k * x^{2k})
	asym := math.Log(x) - 0.5*inv - inv2*(1.0/12.0-inv2*(1.0/120.0-inv2*(1.0/252.0-inv2*(1.0/240.0-inv2*(1.0/132.0-inv2*(691.0/32760.0-inv2*(1.0/12.0)))))))
	return acc + asym
}

// DigammaSeries computes psi(x) independently via Euler-Mascheroni series with Euler-Maclaurin tail
// acceleration for Anchor A6 verification (x > 0).
func DigammaSeries(x float64) float64 {
	if x <= 0 || math.IsNaN(x) || math.IsInf(x, 0) {
		return math.NaN()
	}
	// psi(x) = -gamma + sum_{k=0}^{M-1} (1/(k+1) - 1/(k+x)) + tail(M, x)
	// Exact tail: sum_{k=M}^inf (1/(k+1) - 1/(k+x)) = ln((M+x)/(M+1)) + 1/2*(1/(M+1) - 1/(M+x))
	//             + 1/12*(1/(M+1)^2 - 1/(M+x)^2) - 1/120*(1/(M+1)^4 - 1/(M+x)^4)
	const M = 2500
	sum := -eulerMascheroni
	for k := 0; k < M; k++ {
		kf := float64(k)
		sum += 1.0/(kf+1.0) - 1.0/(kf+x)
	}
	a := float64(M + 1)
	b := float64(M) + x
	ia := 1.0 / a
	ib := 1.0 / b
	ia2 := ia * ia
	ib2 := ib * ib
	tail := math.Log(b/a) + 0.5*(ia-ib) + (1.0/12.0)*(ia2-ib2) - (1.0/120.0)*(ia2*ia2-ib2*ib2)
	return sum + tail
}

// LogSumExpStable computes log(sum_i exp(x_i)) without overflow/underflow by subtracting max_i x_i.
func LogSumExpStable(xs []float64) float64 {
	if len(xs) == 0 {
		return math.NaN()
	}
	m := xs[0]
	for i := 1; i < len(xs); i++ {
		if xs[i] > m {
			m = xs[i]
		}
	}
	if math.IsInf(m, 0) || math.IsNaN(m) {
		return m
	}
	sum := 0.0
	for _, x := range xs {
		sum += math.Exp(x - m)
	}
	return m + math.Log(sum)
}

// bigExp computes exp(x) at 256-bit precision via halving argument reduction and Taylor series.
func bigExp(x *big.Float, prec uint) *big.Float {
	// Reduce |x| <= 0.5 by dividing by 2^k, then square k times.
	xf := new(big.Float).SetPrec(prec).Set(x)
	k := 0
	half := new(big.Float).SetPrec(prec).SetFloat64(0.5)
	absX := new(big.Float).SetPrec(prec).Abs(xf)
	for absX.Cmp(half) > 0 && k < 60 {
		xf.Mul(xf, half)
		absX.Abs(xf)
		k++
	}
	sum := new(big.Float).SetPrec(prec).SetFloat64(1.0)
	term := new(big.Float).SetPrec(prec).SetFloat64(1.0)
	tmp := new(big.Float).SetPrec(prec)
	for n := 1; n <= 90; n++ {
		term.Mul(term, xf)
		tmp.SetInt64(int64(n))
		term.Quo(term, tmp)
		sum.Add(sum, term)
	}
	for i := 0; i < k; i++ {
		sum.Mul(sum, sum)
	}
	return sum
}

// bigLn computes ln(y) for y > 0 at 256-bit precision via binary exponent reduction + atanh rational series.
func bigLn(y *big.Float, prec uint) *big.Float {
	// Write y = mant * 2^exp with mant in [0.5, 1), then ln(y) = exp*ln(2) + ln(mant).
	mant := new(big.Float).SetPrec(prec)
	exp2 := y.MantExp(mant)
	// ln(m) = 2 * sum_{k>=0} ((m-1)/(m+1))^{2k+1} / (2k+1)
	one := new(big.Float).SetPrec(prec).SetFloat64(1.0)
	two := new(big.Float).SetPrec(prec).SetFloat64(2.0)

	lnSeries := func(m *big.Float) *big.Float {
		num := new(big.Float).SetPrec(prec).Sub(m, one)
		den := new(big.Float).SetPrec(prec).Add(m, one)
		z := new(big.Float).SetPrec(prec).Quo(num, den)
		z2 := new(big.Float).SetPrec(prec).Mul(z, z)
		pow := new(big.Float).SetPrec(prec).Set(z)
		acc := new(big.Float).SetPrec(prec).Set(z)
		denom := new(big.Float).SetPrec(prec)
		term := new(big.Float).SetPrec(prec)
		for k := 1; k <= 120; k++ {
			pow.Mul(pow, z2)
			denom.SetInt64(int64(2*k + 1))
			term.Quo(pow, denom)
			acc.Add(acc, term)
		}
		return acc.Mul(acc, two)
	}

	lnM := lnSeries(mant)
	if exp2 == 0 {
		return lnM
	}
	ln2 := lnSeries(two)
	ef := new(big.Float).SetPrec(prec).SetInt64(int64(exp2))
	ef.Mul(ef, ln2)
	return lnM.Add(lnM, ef)
}

// LogSumExpHighPrec computes log(sum_i exp(x_i)) independently at 256-bit precision
// using pure rational/Taylor series (Anchor A1).
func LogSumExpHighPrec(xs []float64) float64 {
	const prec uint = 256
	if len(xs) == 0 {
		return math.NaN()
	}
	m := xs[0]
	for i := 1; i < len(xs); i++ {
		if xs[i] > m {
			m = xs[i]
		}
	}
	bm := new(big.Float).SetPrec(prec).SetFloat64(m)
	sum := new(big.Float).SetPrec(prec).SetFloat64(0.0)
	diff := new(big.Float).SetPrec(prec)
	bx := new(big.Float).SetPrec(prec)
	for _, x := range xs {
		bx.SetFloat64(x)
		diff.Sub(bx, bm)
		sum.Add(sum, bigExp(diff, prec))
	}
	lnSum := bigLn(sum, prec)
	res := new(big.Float).SetPrec(prec).Add(bm, lnSum)
	out, _ := res.Float64()
	return out
}
