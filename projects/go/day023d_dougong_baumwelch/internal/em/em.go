package em

import (
	"dougong/internal/forward"
	"dougong/internal/hmm"
	"dougong/internal/rng"
)

// MaxIters is the locked EM forward-evaluation cap and Tol is the convergence threshold.
const (
	MaxIters = 300
	Tol      = 1e-9
)

// Result holds the outcome of one Baum-Welch EM run from one initialization.
type Result struct {
	Params    hmm.Params
	LogL      float64
	Iters     int
	MonoViol  int
	HasNaNInf bool
}

// InitRandomDirichlet3 initializes pi=(0.5,0.5) and rows of A, B from Dirichlet(3) using r.
func InitRandomDirichlet3(k, m int, r *rng.RNG) hmm.Params {
	p := hmm.NewParams(k, m)
	invK := 1.0 / float64(k)
	for i := 0; i < k; i++ {
		p.Pi[i] = invK
		r.SampleDirichlet3(p.A[i])
		r.SampleDirichlet3(p.B[i])
	}
	return p
}

// MStep updates dst in-place from accumulated gamma_0, XiSum, XDen, BNum, GDen in sc.
func MStep(dst hmm.Params, sc *forward.Scratch) {
	K := dst.K
	M := dst.M
	for i := 0; i < K; i++ {
		dst.Pi[i] = sc.Gamma[i]
		if sc.XDen[i] > 0.0 {
			invX := 1.0 / sc.XDen[i]
			for j := 0; j < K; j++ {
				dst.A[i][j] = sc.XiSum[i*K+j] * invX
			}
		}
		if sc.GDen[i] > 0.0 {
			invG := 1.0 / sc.GDen[i]
			for m := 0; m < M; m++ {
				dst.B[i][m] = sc.BNum[i*M+m] * invG
			}
		}
	}
}

// RunBaumWelch runs scaled Baum-Welch EM up to MaxIters forward evaluations with zero per-iteration allocations.
func RunBaumWelch(init hmm.Params, obs []int, sc *forward.Scratch) Result {
	cur := init.Clone()
	llPrev, ok := forward.ScaledForward(cur, obs, sc)
	if !ok {
		return Result{Params: cur, LogL: llPrev, Iters: 1, HasNaNInf: true}
	}
	iters := 1
	monoViol := 0

	for iters < MaxIters {
		forward.ScaledBackwardAndAccumulate(cur, obs, sc)
		MStep(cur, sc)
		llNew, ok := forward.ScaledForward(cur, obs, sc)
		iters++
		if !ok {
			return Result{Params: cur, LogL: llNew, Iters: iters, MonoViol: monoViol, HasNaNInf: true}
		}
		diff := llNew - llPrev
		if diff < -Tol {
			monoViol++
		}
		llPrev = llNew
		if diff < Tol {
			break
		}
	}

	return Result{
		Params:   cur,
		LogL:     llPrev,
		Iters:    iters,
		MonoViol: monoViol,
	}
}
