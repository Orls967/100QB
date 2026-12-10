package pide

import "math"

// Note: pide does NOT import cos or transform (verified by go list -deps).

func solveThomas(a, b, c, rhs, sol, cp, dp []float64) {
	n := len(b)
	cp[0] = c[0] / b[0]
	dp[0] = rhs[0] / b[0]
	for i := 1; i < n; i++ {
		denom := b[i] - a[i]*cp[i-1]
		if i < n-1 {
			cp[i] = c[i] / denom
		}
		dp[i] = (rhs[i] - a[i]*dp[i-1]) / denom
	}
	sol[n-1] = dp[n-1]
	for i := n - 2; i >= 0; i-- {
		sol[i] = dp[i] - cp[i]*sol[i+1]
	}
}

// PriceKouPIDE prices a Kou European Call/Put via 1D IMEX Crank-Nicolson with Rannacher startup,
// payoff cell-averaging, 2nd-order jump predictor-corrector, and O(Nx) recursive jump integral.
func PriceKouPIDE(
	S0, K, r, q, sigma, lambda, pUp, eta1, eta2, T float64,
	isCall bool,
	nx, nt int,
) float64 {
	const xMin = -2.5
	const xMax = 2.5
	dx := (xMax - xMin) / float64(nx-1)
	dt := T / float64(nt)

	x := make([]float64, nx)
	v := make([]float64, nx)
	vPred := make([]float64, nx)
	vNext := make([]float64, nx)
	jumpCur := make([]float64, nx)
	jumpPred := make([]float64, nx)
	iPlus := make([]float64, nx)
	iMinus := make([]float64, nx)

	xk := math.Log(K / S0)
	for i := 0; i < nx; i++ {
		x[i] = xMin + float64(i)*dx
		xa := x[i] - 0.5*dx
		xb := x[i] + 0.5*dx
		if isCall {
			if xb <= xk {
				v[i] = 0.0
			} else if xa >= xk {
				v[i] = (S0*(math.Exp(xb)-math.Exp(xa))/dx - K)
			} else {
				v[i] = (S0*(math.Exp(xb)-math.Exp(xk)) - K*(xb-xk)) / dx
			}
		} else {
			if xa >= xk {
				v[i] = 0.0
			} else if xb <= xk {
				v[i] = (K - S0*(math.Exp(xb)-math.Exp(xa))/dx)
			} else {
				v[i] = (K*(xk-xa) - S0*(math.Exp(xk)-math.Exp(xa))) / dx
			}
		}
	}

	zeta := 0.0
	if lambda > 0 {
		zeta = pUp*eta1/(eta1-1.0) + (1.0-pUp)*eta2/(eta2+1.0) - 1.0
	}
	mu := r - q - 0.5*sigma*sigma - lambda*zeta
	diff := 0.5 * sigma * sigma

	lLow := diff/(dx*dx) - mu/(2.0*dx)
	lMid := -2.0*diff/(dx*dx) - r - lambda
	lUp := diff/(dx*dx) + mu/(2.0*dx)

	nInt := nx - 2
	aCN := make([]float64, nInt)
	bCN := make([]float64, nInt)
	cCN := make([]float64, nInt)
	aIE := make([]float64, nInt)
	bIE := make([]float64, nInt)
	cIE := make([]float64, nInt)
	rhs := make([]float64, nInt)
	sol := make([]float64, nInt)
	cp := make([]float64, nInt)
	dp := make([]float64, nInt)

	for i := 0; i < nInt; i++ {
		aCN[i] = -0.5 * dt * lLow
		bCN[i] = 1.0 - 0.5*dt*lMid
		cCN[i] = -0.5 * dt * lUp
		aIE[i] = -0.5 * dt * lLow
		bIE[i] = 1.0 - 0.5*dt*lMid
		cIE[i] = -0.5 * dt * lUp
	}

	decayPlus := math.Exp(-eta1 * dx)
	decayMinus := math.Exp(-eta2 * dx)
	hPlus := eta1 * dx
	hMinus := eta2 * dx
	w1Plus := pUp * ((1.0-decayPlus)/hPlus - decayPlus)
	w0Plus := pUp*(1.0-decayPlus) - w1Plus
	w1Minus := (1.0 - pUp) * ((1.0-decayMinus)/hMinus - decayMinus)
	w0Minus := (1.0-pUp)*(1.0-decayMinus) - w1Minus

	computeJumpIntegral := func(arr, out []float64, tau float64) {
		if lambda <= 0 {
			for i := 0; i < nx; i++ {
				out[i] = 0.0
			}
			return
		}
		// Rightward exponential tail with exact asymptotic boundary at xMax
		if isCall {
			sHi := S0 * math.Exp(xMax)
			iPlus[nx-1] = pUp * eta1 * (sHi*math.Exp(-q*tau)/(eta1-1.0) - K*math.Exp(-r*tau)/eta1)
		} else {
			iPlus[nx-1] = 0.0
		}
		for i := nx - 2; i >= 0; i-- {
			iPlus[i] = decayPlus*iPlus[i+1] + w0Plus*arr[i] + w1Plus*arr[i+1]
		}
		// Leftward exponential tail with exact asymptotic boundary at xMin
		if !isCall {
			sLo := S0 * math.Exp(xMin)
			iMinus[0] = (1.0 - pUp) * eta2 * (K*math.Exp(-r*tau)/eta2 - sLo*math.Exp(-q*tau)/(eta2+1.0))
		} else {
			iMinus[0] = 0.0
		}
		for i := 1; i < nx; i++ {
			iMinus[i] = decayMinus*iMinus[i-1] + w0Minus*arr[i] + w1Minus*arr[i-1]
		}
		for i := 0; i < nx; i++ {
			out[i] = lambda * (iPlus[i] + iMinus[i])
		}
	}

	sLo := S0 * math.Exp(xMin)
	sHi := S0 * math.Exp(xMax)
	boundaryVals := func(tau float64) (float64, float64) {
		if isCall {
			return 0.0, sHi*math.Exp(-q*tau) - K*math.Exp(-r*tau)
		}
		return K*math.Exp(-r*tau) - sLo*math.Exp(-q*tau), 0.0
	}

	for step := 0; step < nt; step++ {
		tauCur := float64(step) * dt
		if step < 2 {
			// Rannacher startup: two Implicit Euler half-steps of size dt/2
			halfDt := 0.5 * dt
			for h := 0; h < 2; h++ {
				t0 := tauCur + float64(h)*halfDt
				t1 := t0 + halfDt
				computeJumpIntegral(v, jumpCur, t0)
				bcLo, bcHi := boundaryVals(t1)
				for ii := 0; ii < nInt; ii++ {
					i := ii + 1
					rhs[ii] = v[i] + halfDt*jumpCur[i]
				}
				rhs[0] += halfDt * lLow * bcLo
				rhs[nInt-1] += halfDt * lUp * bcHi
				solveThomas(aIE, bIE, cIE, rhs, sol, cp, dp)
				vNext[0] = bcLo
				vNext[nx-1] = bcHi
				for ii := 0; ii < nInt; ii++ {
					vNext[ii+1] = sol[ii]
				}
				copy(v, vNext)
			}
			continue
		}

		tauNext := float64(step+1) * dt
		computeJumpIntegral(v, jumpCur, tauCur)
		bcLo, bcHi := boundaryVals(tauNext)

		// Predictor step with explicit jump integral at tauCur
		for ii := 0; ii < nInt; ii++ {
			i := ii + 1
			expl := lLow*v[i-1] + lMid*v[i] + lUp*v[i+1]
			rhs[ii] = v[i] + 0.5*dt*expl + dt*jumpCur[i]
		}
		rhs[0] += 0.5 * dt * lLow * bcLo
		rhs[nInt-1] += 0.5 * dt * lUp * bcHi
		solveThomas(aCN, bCN, cCN, rhs, sol, cp, dp)
		vPred[0] = bcLo
		vPred[nx-1] = bcHi
		for ii := 0; ii < nInt; ii++ {
			vPred[ii+1] = sol[ii]
		}

		if lambda > 0 {
			// Corrector step with midpoint jump integral
			computeJumpIntegral(vPred, jumpPred, tauNext)
			for ii := 0; ii < nInt; ii++ {
				i := ii + 1
				expl := lLow*v[i-1] + lMid*v[i] + lUp*v[i+1]
				rhs[ii] = v[i] + 0.5*dt*expl + 0.5*dt*(jumpCur[i]+jumpPred[i])
			}
			rhs[0] += 0.5 * dt * lLow * bcLo
			rhs[nInt-1] += 0.5 * dt * lUp * bcHi
			solveThomas(aCN, bCN, cCN, rhs, sol, cp, dp)
			vNext[0] = bcLo
			vNext[nx-1] = bcHi
			for ii := 0; ii < nInt; ii++ {
				vNext[ii+1] = sol[ii]
			}
			copy(v, vNext)
		} else {
			copy(v, vPred)
		}
	}

	// x = 0 corresponds to S0
	idx := (0.0 - xMin) / dx
	i0 := int(math.Floor(idx))
	frac := idx - float64(i0)
	if i0 < 0 {
		return v[0]
	}
	if i0 >= nx-1 {
		return v[nx-1]
	}
	return v[i0]*(1.0-frac) + v[i0+1]*frac
}
