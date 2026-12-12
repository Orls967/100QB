package dual

import (
	"math"
	"wuxing/internal/quad"
	"wuxing/internal/rng"
)

// EvalOptimal evaluates the variational dual objective E_{Q*}[L] - KL(Q*||P)/theta at Q* proportional to w_i * exp(theta*x_i).
func EvalOptimal(m quad.DiscreteMeasure, theta float64) (dualVal, klTerm float64) {
	mStar := math.Inf(-1)
	for i := range m.X {
		if m.W[i] > 0 {
			tx := theta * m.X[i]
			if tx > mStar {
				mStar = tx
			}
		}
	}
	sumExp := 0.0
	for i := range m.X {
		if m.W[i] > 0 {
			sumExp += m.W[i] * math.Exp(theta*m.X[i]-mStar)
		}
	}
	logZ := mStar + math.Log(sumExp)

	eQ := 0.0
	kl := 0.0
	for i := range m.X {
		if m.W[i] <= 0.0 {
			continue
		}
		logRatio := theta*m.X[i] - logZ
		q := m.W[i] * math.Exp(logRatio)
		if q > 0.0 {
			eQ += q * m.X[i]
			kl += q * logRatio
		}
	}
	klTerm = kl / theta
	return eQ - klTerm, klTerm
}

// RandomDualMax samples nDraws random distributions Q << P using Dirichlet(1) exponential weights
// and returns max_Q (E_Q[L] - KL(Q||P)/theta) for H5 verification.
func RandomDualMax(m quad.DiscreteMeasure, theta float64, nDraws int, r *rng.RNG) float64 {
	n := len(m.X)
	if n == 1 {
		v, _ := EvalOptimal(m, theta)
		return v
	}
	q := make([]float64, n)
	best := math.Inf(-1)
	for d := 0; d < nDraws; d++ {
		sumQ := 0.0
		for i := 0; i < n; i++ {
			if m.W[i] <= 0.0 {
				q[i] = 0.0
				continue
			}
			// Sample weights concentrated around P via Exp(1) * W[i]
			val := r.Exp1() * m.W[i]
			q[i] = val
			sumQ += val
		}
		inv := 1.0 / sumQ
		eQ := 0.0
		kl := 0.0
		for i := 0; i < n; i++ {
			if q[i] <= 0.0 || m.W[i] <= 0.0 {
				continue
			}
			qi := q[i] * inv
			eQ += qi * m.X[i]
			kl += qi * math.Log(qi/m.W[i])
		}
		obj := eQ - kl/theta
		if obj > best {
			best = obj
		}
	}
	return best
}
