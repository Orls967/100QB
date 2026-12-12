package hullwhite

import (
	"day024c_hanok_psa/internal/curve"
	"day024c_hanok_psa/internal/rng"
	"math"
)

const (
	// MonthsPerYear is the monthly simulation step denominator.
	MonthsPerYear = 12
	// DT is the monthly time step 1/12 year.
	DT = 1.0 / 12.0
)

// GSmall evaluates g(u) = u - 2(1 - exp(-u)) + 0.5(1 - exp(-2u)) without cancellation for small u.
func GSmall(u float64) float64 {
	if u <= 0.0 {
		return 0.0
	}
	if u < 0.05 {
		sum := 0.0
		p2 := 4.0 // 2^(k-1) for k=3
		fact := 6.0
		uk := u * u * u
		sign := 1.0
		for k := 3; k <= 14; k++ {
			sum += sign * (p2 - 2.0) / fact * uk
			p2 *= 2.0
			fact *= float64(k + 1)
			uk *= u
			sign = -sign
		}
		return sum
	}
	return u - 2.0*(1.0-math.Exp(-u)) + 0.5*(1.0-math.Exp(-2.0*u))
}

// V evaluates the integrated OU variance V(t, T) = (sigma^2 / a^3) * g(a*(T - t)).
func V(t, T, a, sigma float64) float64 {
	dt := T - t
	if dt <= 0.0 {
		return 0.0
	}
	return (sigma * sigma / (a * a * a)) * GSmall(a*dt)
}

// B evaluates the Hull–White affine loading B(t, T) = (1 - exp(-a*(T - t))) / a.
func B(t, T, a float64) float64 {
	dt := T - t
	if dt <= 0.0 {
		return 0.0
	}
	u := a * dt
	if u < 1e-6 {
		return dt * (1.0 - 0.5*u + u*u/6.0)
	}
	return -math.Expm1(-u) / a
}

// StepParams holds the exact Gaussian transition and 2x2 Cholesky parameters for (x_{t+dt}, dI).
type StepParams struct {
	A          float64
	Sigma      float64
	DT         float64
	E1         float64
	MeanDICoef float64
	VarX       float64
	VarDI      float64
	CovXDI     float64
	L11        float64
	L21        float64
	L22        float64
}

// NewStepParams computes exact closed-form transition moments and 2x2 Cholesky factors.
func NewStepParams(a, sigma, dt float64) StepParams {
	e1 := math.Exp(-a * dt)
	oneMinusE1 := -math.Expm1(-a * dt)
	oneMinusE2 := -math.Expm1(-2.0 * a * dt)
	varX := (sigma * sigma * oneMinusE2) / (2.0 * a)
	varDI := V(0.0, dt, a, sigma)
	cov := (sigma * sigma * oneMinusE1 * oneMinusE1) / (2.0 * a * a)
	l11 := math.Sqrt(varX)
	l21 := 0.0
	if l11 > 0.0 {
		l21 = cov / l11
	}
	rem := varDI - l21*l21
	if rem < 0.0 {
		rem = 0.0
	}
	l22 := math.Sqrt(rem)
	return StepParams{
		A:          a,
		Sigma:      sigma,
		DT:         dt,
		E1:         e1,
		MeanDICoef: oneMinusE1 / a,
		VarX:       varX,
		VarDI:      varDI,
		CovXDI:     cov,
		L11:        l11,
		L21:        l21,
		L22:        l22,
	}
}

// Step advances (x, I) by one exact Gaussian step using standard normals (z1, z2).
func (sp StepParams) Step(x, integ, z1, z2 float64) (float64, float64) {
	xNext := x*sp.E1 + sp.L11*z1
	iNext := integ + x*sp.MeanDICoef + sp.L21*z1 + sp.L22*z2
	return xNext, iNext
}

// AffineTable holds precomputed affine bond coefficients and integrated phi for fixed (a, sigma, L).
type AffineTable struct {
	A          float64
	Sigma      float64
	LevelShift float64
	Months     int
	Bk         [10]float64
	Ak         [][10]float64 // [months][10], indexed by month m=0..months-1 (t_m = m/12)
	IntPhi     []float64     // [months], integral_0^{(i+1)/12} phi(u) du
	P0         []float64     // [months], P(0, (i+1)/12; L)
	M0         float64
}

// NewAffineTable precomputes all time-dependent affine coefficients once per (a, sigma, L).
func NewAffineTable(a, sigma, levelShift float64, months int) *AffineTable {
	tbl := &AffineTable{
		A:          a,
		Sigma:      sigma,
		LevelShift: levelShift,
		Months:     months,
		Ak:         make([][10]float64, months),
		IntPhi:     make([]float64, months),
		P0:         make([]float64, months),
	}
	for k := 1; k <= 10; k++ {
		tbl.Bk[k-1] = B(0.0, float64(k), a)
	}
	for m := 0; m < months; m++ {
		t := float64(m) * DT
		p0t := curve.DiscountP0(t, levelShift)
		v0t := V(0.0, t, a, sigma)
		for k := 1; k <= 10; k++ {
			T := t + float64(k)
			p0T := curve.DiscountP0(T, levelShift)
			v0T := V(0.0, T, a, sigma)
			vtT := V(t, T, a, sigma)
			tbl.Ak[m][k-1] = (p0T / p0t) * math.Exp(0.5*(vtT-v0T+v0t))
		}
		ti := float64(m+1) * DT
		negLogP0 := curve.NegLogP0(ti, levelShift)
		tbl.P0[m] = math.Exp(-negLogP0)
		tbl.IntPhi[m] = negLogP0 + 0.5*V(0.0, ti, a, sigma)
	}
	tbl.M0 = curve.ParSwap10Y(tbl.Ak[0]) + curve.MortgageSpread
	return tbl
}

// BondPriceAt evaluates the affine bond price P(t, T; x) directly (used for A5 anchor and selftest).
func BondPriceAt(t, T, x, a, sigma, levelShift float64) float64 {
	p0t := curve.DiscountP0(t, levelShift)
	p0T := curve.DiscountP0(T, levelShift)
	v0t := V(0.0, t, a, sigma)
	v0T := V(0.0, T, a, sigma)
	vtT := V(t, T, a, sigma)
	btT := B(t, T, a)
	return (p0T / p0t) * math.Exp(0.5*(vtT-v0T+v0t)-btT*x)
}

// NormalTable holds CRN standard normal pairs indexed by (pairIdx, month).
type NormalTable struct {
	Pairs  int
	Months int
	Data   []float64 // length Pairs * Months * 2
}

// BuildNormalTable builds the CRN normal table indexed strictly by (seed, pairIdx, month).
func BuildNormalTable(seed uint64, pairs, months int) *NormalTable {
	data := make([]float64, pairs*months*2)
	for p := 0; p < pairs; p++ {
		pMix := uint64(p+1) * 0x9e3779b97f4a7c15
		base := p * months * 2
		for m := 0; m < months; m++ {
			mMix := uint64(m+1) * 0xbf58476d1ce4e5b9
			r := rng.NewXoshiro256PP(seed ^ pMix ^ mMix)
			z1, z2 := r.NormPair()
			data[base+2*m] = z1
			data[base+2*m+1] = z2
		}
	}
	return &NormalTable{Pairs: pairs, Months: months, Data: data}
}

// PathBank holds simulated (X, I) and precomputed exp(-Bk * X) for one (a, sigma) across 2*Pairs paths.
type PathBank struct {
	Paths     int
	Pairs     int
	Months    int
	X         []float64     // [Paths * Months], X(t_m) for m=0..Months-1 (X(0)=0)
	I         []float64     // [Paths * Months], I(t_{m+1}) for m=0..Months-1
	ExpNegBkX [][10]float64 // [Paths * Months][10], exp(-Bk[k] * X(t_m))
}

// SimulatePathBank simulates 2*Pairs antithetic paths of (x, I) for one (a, sigma) and precomputes exp(-Bk*x).
func SimulatePathBank(nt *NormalTable, sp StepParams) *PathBank {
	pairs := nt.Pairs
	paths := 2 * pairs
	months := nt.Months
	pb := &PathBank{
		Paths:     paths,
		Pairs:     pairs,
		Months:    months,
		X:         make([]float64, paths*months),
		I:         make([]float64, paths*months),
		ExpNegBkX: make([][10]float64, paths*months),
	}
	var bk [10]float64
	for k := 1; k <= 10; k++ {
		bk[k-1] = B(0.0, float64(k), sp.A)
	}
	for p := 0; p < pairs; p++ {
		nBase := p * months * 2
		pPos := 2 * p
		pNeg := 2*p + 1
		offPos := pPos * months
		offNeg := pNeg * months
		xPos, iPos := 0.0, 0.0
		xNeg, iNeg := 0.0, 0.0
		for m := 0; m < months; m++ {
			pb.X[offPos+m] = xPos
			pb.X[offNeg+m] = xNeg
			if m == 0 {
				for k := 0; k < 10; k++ {
					pb.ExpNegBkX[offPos+m][k] = 1.0
					pb.ExpNegBkX[offNeg+m][k] = 1.0
				}
			} else {
				for k := 0; k < 10; k++ {
					pb.ExpNegBkX[offPos+m][k] = math.Exp(-bk[k] * xPos)
					pb.ExpNegBkX[offNeg+m][k] = math.Exp(-bk[k] * xNeg)
				}
			}
			z1 := nt.Data[nBase+2*m]
			z2 := nt.Data[nBase+2*m+1]
			xPos, iPos = sp.Step(xPos, iPos, z1, z2)
			xNeg, iNeg = sp.Step(xNeg, iNeg, -z1, -z2)
			pb.I[offPos+m] = iPos
			pb.I[offNeg+m] = iNeg
		}
	}
	return pb
}

// CurvePaths holds the pathwise discount factors D(t_i) and lagged mortgage rates m(t_{i-1}) for one (a, sigma, L).
type CurvePaths struct {
	Paths  int
	Months int
	D      []float64 // [Paths * Months], D(t_{m+1})
	M      []float64 // [Paths * Months], m(t_m)
}

// BuildCurvePaths materializes D(t_{m+1}) and m(t_m) for one (a, sigma, L) from the shared PathBank.
func BuildCurvePaths(pb *PathBank, tbl *AffineTable) *CurvePaths {
	paths := pb.Paths
	months := pb.Months
	cp := &CurvePaths{
		Paths:  paths,
		Months: months,
		D:      make([]float64, paths*months),
		M:      make([]float64, paths*months),
	}
	for p := 0; p < paths; p++ {
		off := p * months
		for m := 0; m < months; m++ {
			idx := off + m
			cp.D[idx] = math.Exp(-tbl.IntPhi[m] - pb.I[idx])
			ak := &tbl.Ak[m]
			ek := &pb.ExpNegBkX[idx]
			p0 := ak[0] * ek[0]
			p1 := ak[1] * ek[1]
			p2 := ak[2] * ek[2]
			p3 := ak[3] * ek[3]
			p4 := ak[4] * ek[4]
			p5 := ak[5] * ek[5]
			p6 := ak[6] * ek[6]
			p7 := ak[7] * ek[7]
			p8 := ak[8] * ek[8]
			p9 := ak[9] * ek[9]
			sum := p0 + p1 + p2 + p3 + p4 + p5 + p6 + p7 + p8 + p9
			cp.M[idx] = (1.0-p9)/sum + curve.MortgageSpread
		}
	}
	return cp
}
