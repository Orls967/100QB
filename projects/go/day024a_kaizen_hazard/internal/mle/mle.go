package mle

import (
	"day024a_kaizen_hazard/internal/censor"
	"math"
)

// ExpMLE computes the closed-form exponential MLE lambda_hat = d / sum(t_i).
func ExpMLE(obs []censor.Obs) (float64, bool) {
	d := 0
	sumT := 0.0
	for _, o := range obs {
		if o.Delta == 1 {
			d++
		}
		sumT += o.T
	}
	if sumT <= 0 {
		return 0, false
	}
	return float64(d) / sumT, true
}

// ExpMLENewton solves d/lambda - sum(t_i) = 0 via Newton-Raphson on the log-likelihood (for A4).
func ExpMLENewton(obs []censor.Obs) (float64, bool) {
	d := 0
	sumT := 0.0
	for _, o := range obs {
		if o.Delta == 1 {
			d++
		}
		sumT += o.T
	}
	if d == 0 || sumT <= 0 {
		return 0, false
	}
	df := float64(d)
	lam := 1.0
	for it := 0; it < 60; it++ {
		g := df/lam - sumT
		gp := -df / (lam * lam)
		step := g / gp
		next := lam - step
		if next <= 0 {
			next = 0.5 * lam
		}
		if math.Abs(next-lam) <= 1e-14*math.Max(1.0, lam) {
			lam = next
			break
		}
		lam = next
	}
	return lam, true
}

// WeibullResult holds the Weibull MLE fit result.
type WeibullResult struct {
	K         float64
	Lambda    float64
	ScoreAbs  float64
	Iters     int
	Converged bool
}

// WeibullMLE solves the Weibull shape score equation via Newton-Raphson from k=1.
func WeibullMLE(obs []censor.Obs) WeibullResult {
	d := 0
	sumLogEvent := 0.0
	for _, o := range obs {
		if o.Delta == 1 {
			if o.T <= 0 {
				return WeibullResult{Converged: false}
			}
			d++
			sumLogEvent += math.Log(o.T)
		}
	}
	if d < 2 {
		return WeibullResult{Converged: false}
	}
	meanLogEvent := sumLogEvent / float64(d)

	k := 1.0
	const maxIter = 50
	const tol = 1e-10
	for it := 1; it <= maxIter; it++ {
		g, gp, ok := weibullScore(obs, k, meanLogEvent)
		if !ok {
			return WeibullResult{Converged: false, Iters: it}
		}
		if math.Abs(g) <= tol {
			lam := weibullRate(obs, d, k)
			return WeibullResult{K: k, Lambda: lam, ScoreAbs: math.Abs(g), Iters: it, Converged: true}
		}
		step := g / gp
		next := k - step
		if next <= 0.01 {
			next = 0.5 * k
		} else if next > 50.0 {
			next = 50.0
		}
		if math.Abs(next-k) <= tol {
			gNext, _, okNext := weibullScore(obs, next, meanLogEvent)
			if okNext && !math.IsNaN(gNext) && !math.IsInf(gNext, 0) {
				lam := weibullRate(obs, d, next)
				return WeibullResult{K: next, Lambda: lam, ScoreAbs: math.Abs(gNext), Iters: it, Converged: true}
			}
		}
		k = next
	}
	gFinal, _, okFinal := weibullScore(obs, k, meanLogEvent)
	if okFinal && math.Abs(gFinal) <= 1e-8 {
		lam := weibullRate(obs, d, k)
		return WeibullResult{K: k, Lambda: lam, ScoreAbs: math.Abs(gFinal), Iters: maxIter, Converged: true}
	}
	return WeibullResult{K: k, ScoreAbs: math.Abs(gFinal), Iters: maxIter, Converged: false}
}

func weibullScore(obs []censor.Obs, k, meanLogEvent float64) (float64, float64, bool) {
	var s0, s1, s2 float64
	for _, o := range obs {
		if o.T <= 0 {
			return 0, 0, false
		}
		lt := math.Log(o.T)
		tk := math.Pow(o.T, k)
		if math.IsInf(tk, 0) || math.IsNaN(tk) {
			return 0, 0, false
		}
		s0 += tk
		s1 += tk * lt
		s2 += tk * lt * lt
	}
	if s0 <= 0 || math.IsNaN(s0) || math.IsInf(s0, 0) {
		return 0, 0, false
	}
	ratio := s1 / s0
	g := 1.0/k + meanLogEvent - ratio
	gp := -1.0/(k*k) - (s2*s0-s1*s1)/(s0*s0)
	if gp >= 0 || math.IsNaN(g) || math.IsNaN(gp) {
		return 0, 0, false
	}
	return g, gp, true
}

func weibullRate(obs []censor.Obs, d int, k float64) float64 {
	s0 := 0.0
	for _, o := range obs {
		s0 += math.Pow(o.T, k)
	}
	if s0 <= 0 {
		return 0
	}
	return math.Pow(float64(d)/s0, 1.0/k)
}

// WeibullProfileGolden maximizes the Weibull profile log-likelihood over [0.1, 10.0] (for A5).
func WeibullProfileGolden(obs []censor.Obs) (float64, float64, bool) {
	d := 0
	sumLogEvent := 0.0
	for _, o := range obs {
		if o.Delta == 1 {
			if o.T <= 0 {
				return 0, 0, false
			}
			d++
			sumLogEvent += math.Log(o.T)
		}
	}
	if d < 2 {
		return 0, 0, false
	}
	df := float64(d)
	profileLL := func(k float64) float64 {
		s0 := 0.0
		for _, o := range obs {
			s0 += math.Pow(o.T, k)
		}
		return df*math.Log(k) + (k-1.0)*sumLogEvent - df*math.Log(s0/df) - df
	}

	const phi = 0.6180339887498949
	a, b := 0.1, 10.0
	x1 := b - phi*(b-a)
	x2 := a + phi*(b-a)
	f1 := profileLL(x1)
	f2 := profileLL(x2)
	for it := 0; it < 100 && (b-a) > 1e-11; it++ {
		if f1 < f2 {
			a = x1
			x1 = x2
			f1 = f2
			x2 = a + phi*(b-a)
			f2 = profileLL(x2)
		} else {
			b = x2
			x2 = x1
			f2 = f1
			x1 = b - phi*(b-a)
			f1 = profileLL(x1)
		}
	}
	kBest := 0.5 * (a + b)
	return kBest, profileLL(kBest), true
}
