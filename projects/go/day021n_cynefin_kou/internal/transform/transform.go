package transform

import (
	"cynefin/internal/kou"
	"math"
	"math/big"
	"math/cmplx"
)

// RouteUsed documents which Engine 1 route is active ("laplace_stehfest" or "gil_pelaez").
var RouteUsed = "laplace_stehfest"

func stehfestWeight(k, N int) *big.Float {
	prec := uint(160)
	sum := new(big.Float).SetPrec(prec).SetFloat64(0.0)
	halfN := N / 2
	jMin := (k + 1) / 2
	jMax := k
	if halfN < jMax {
		jMax = halfN
	}
	fact := func(m int) *big.Float {
		f := new(big.Int).MulRange(1, int64(m))
		return new(big.Float).SetPrec(prec).SetInt(f)
	}
	for j := jMin; j <= jMax; j++ {
		num := new(big.Float).SetPrec(prec).SetInt(new(big.Int).Exp(big.NewInt(int64(j)), big.NewInt(int64(halfN)), nil))
		num.Mul(num, fact(2*j))
		den := fact(halfN - j)
		den.Mul(den, fact(j))
		den.Mul(den, fact(j-1))
		den.Mul(den, fact(k-j))
		den.Mul(den, fact(2*j-k))
		term := new(big.Float).SetPrec(prec).Quo(num, den)
		sum.Add(sum, term)
	}
	if (k+halfN)%2 != 0 {
		sum.Neg(sum)
	}
	return sum
}

func solveBisect(f func(float64) float64, lo, hi float64) float64 {
	fLo := f(lo)
	for i := 0; i < 80; i++ {
		mid := 0.5 * (lo + hi)
		fMid := f(mid)
		if math.Abs(fMid) < 1e-14 || hi-lo < 1e-14 {
			return mid
		}
		if fLo*fMid <= 0 {
			hi = mid
		} else {
			lo = mid
			fLo = fMid
		}
	}
	return 0.5 * (lo + hi)
}

func solve4x4(A [4][4]float64, b [4]float64) [4]float64 {
	for col := 0; col < 4; col++ {
		piv := col
		for r := col + 1; r < 4; r++ {
			if math.Abs(A[r][col]) > math.Abs(A[piv][col]) {
				piv = r
			}
		}
		A[col], A[piv] = A[piv], A[col]
		b[col], b[piv] = b[piv], b[col]
		for r := col + 1; r < 4; r++ {
			f := A[r][col] / A[col][col]
			for c := col; c < 4; c++ {
				A[r][c] -= f * A[col][c]
			}
			b[r] -= f * b[col]
		}
	}
	var x [4]float64
	for r := 3; r >= 0; r-- {
		s := b[r]
		for c := r + 1; c < 4; c++ {
			s -= A[r][c] * x[c]
		}
		x[r] = s / A[r][r]
	}
	return x
}

func laplaceCallKou(p kou.Params, alpha float64) float64 {
	mu := p.Drift()
	sig2 := 0.5 * p.Sigma * p.Sigma

	if p.Lambda <= 0.0 {
		// 2-root Black-Scholes Laplace transform
		disc := math.Sqrt(mu*mu + 4.0*sig2*(p.R+alpha))
		bPos := (-mu + disc) / (2.0 * sig2)
		bNeg := (-mu - disc) / (2.0 * sig2)
		rhs1 := p.K/(alpha+p.Q) - p.K/(alpha+p.R)
		rhs2 := p.K / (alpha + p.Q)
		det := bPos - bNeg
		A1 := (rhs2 - bNeg*rhs1) / det
		B1 := (rhs2 - bPos*rhs1) / det
		if p.S0 < p.K {
			return A1 * math.Pow(p.S0/p.K, bPos)
		}
		return p.S0/(alpha+p.Q) - p.K/(alpha+p.R) + B1*math.Pow(p.S0/p.K, bNeg)
	}

	G := func(beta float64) float64 {
		return sig2*beta*beta + mu*beta - (p.R + alpha) +
			p.Lambda*(p.P*p.Eta1/(p.Eta1-beta)+(1.0-p.P)*p.Eta2/(p.Eta2+beta)-1.0)
	}

	// Bracket 4 real roots: beta4 < -eta2 < beta3 < 0 < beta2 < eta1 < beta1
	hi1 := p.Eta1 + 1.0
	for G(hi1) <= 0 {
		hi1 *= 2.0
	}
	b1 := solveBisect(G, p.Eta1+1e-9, hi1)
	b2 := solveBisect(G, 1e-9, p.Eta1-1e-9)
	b3 := solveBisect(G, -p.Eta2+1e-9, -1e-9)
	lo4 := -p.Eta2 - 1.0
	for G(lo4) <= 0 {
		lo4 *= 2.0
	}
	b4 := solveBisect(G, lo4, -p.Eta2-1e-9)

	var A [4][4]float64
	A[0] = [4]float64{1, 1, -1, -1}
	A[1] = [4]float64{b1, b2, -b3, -b4}
	A[2] = [4]float64{1 / (p.Eta1 - b1), 1 / (p.Eta1 - b2), -1 / (p.Eta1 - b3), -1 / (p.Eta1 - b4)}
	A[3] = [4]float64{1 / (p.Eta2 + b1), 1 / (p.Eta2 + b2), -1 / (p.Eta2 + b3), -1 / (p.Eta2 + b4)}

	rhs := [4]float64{
		p.K/(alpha+p.Q) - p.K/(alpha+p.R),
		p.K / (alpha + p.Q),
		p.K/((alpha+p.Q)*(p.Eta1-1.0)) - p.K/((alpha+p.R)*p.Eta1),
		p.K/((alpha+p.Q)*(p.Eta2+1.0)) - p.K/((alpha+p.R)*p.Eta2),
	}
	c := solve4x4(A, rhs)
	if p.S0 < p.K {
		return c[0]*math.Pow(p.S0/p.K, b1) + c[1]*math.Pow(p.S0/p.K, b2)
	}
	return p.S0/(alpha+p.Q) - p.K/(alpha+p.R) + c[2]*math.Pow(p.S0/p.K, b3) + c[3]*math.Pow(p.S0/p.K, b4)
}

// LaplaceStehfestCall inverts the Kou Laplace transform via Gaver-Stehfest with 160-bit math/big.
func LaplaceStehfestCall(p kou.Params, N int) float64 {
	prec := uint(160)
	ln2T := math.Ln2 / p.T
	acc := new(big.Float).SetPrec(prec).SetFloat64(0.0)
	for k := 1; k <= N; k++ {
		alpha := float64(k) * ln2T
		val := laplaceCallKou(p, alpha)
		wk := stehfestWeight(k, N)
		term := new(big.Float).SetPrec(prec).SetFloat64(val)
		term.Mul(term, wk)
		acc.Add(acc, term)
	}
	acc.Mul(acc, new(big.Float).SetPrec(prec).SetFloat64(ln2T))
	res, _ := acc.Float64()
	return math.Max(0.0, res)
}

// GilPelaezCall implements adaptive Simpson quadrature for Gil-Pelaez Fourier inversion (fallback route).
func GilPelaezCall(p kou.Params) float64 {
	lnK := math.Log(p.K / p.S0)
	// P1 under S-numeraire, P2 under risk-neutral measure
	phi1 := func(u float64) float64 {
		z := p.CharFunc(complex(u, -1.0)) / p.CharFunc(-1i)
		return real(cmplx.Exp(complex(0, -u*lnK)) * z / complex(0, u))
	}
	phi2 := func(u float64) float64 {
		z := p.CharFunc(complex(u, 0.0))
		return real(cmplx.Exp(complex(0, -u*lnK)) * z / complex(0, u))
	}

	uMax := 140.0
	if p.T <= 0.15 {
		uMax = 240.0
	}
	nGrid := 4096
	uMin := 1e-10
	h := (uMax - uMin) / float64(nGrid)

	var s1, s2 float64
	for i := 0; i <= nGrid; i++ {
		u := uMin + float64(i)*h
		w := 2.0
		if i == 0 || i == nGrid {
			w = 1.0
		} else if i%2 == 1 {
			w = 4.0
		}
		s1 += w * phi1(u)
		s2 += w * phi2(u)
	}
	p1 := 0.5 + (h/(3.0*math.Pi))*s1
	p2 := 0.5 + (h/(3.0*math.Pi))*s2
	return math.Max(0.0, p.S0*math.Exp(-p.Q*p.T)*p1-p.K*math.Exp(-p.R*p.T)*p2)
}

// PriceKouCall prices a Kou European Call using the active independent transform route.
func PriceKouCall(p kou.Params) float64 {
	if RouteUsed == "gil_pelaez" {
		return GilPelaezCall(p)
	}
	return LaplaceStehfestCall(p, 14)
}

func PriceKouOption(p kou.Params, isCall bool) float64 {
	c := PriceKouCall(p)
	if isCall {
		return c
	}
	return math.Max(0.0, c-p.S0*math.Exp(-p.Q*p.T)+p.K*math.Exp(-p.R*p.T))
}
