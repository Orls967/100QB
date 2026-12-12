package viterbi

import (
	"dougong/internal/hmm"
	"math"
)

// Scratch holds preallocated Viterbi DP buffers.
type Scratch struct {
	MaxT int
	K    int
	Prev []float64
	Cur  []float64
	Back []int // T * K
}

// NewScratch allocates Viterbi buffers for sequences up to maxT and K states.
func NewScratch(maxT, k int) *Scratch {
	return &Scratch{
		MaxT: maxT,
		K:    k,
		Prev: make([]float64, k),
		Cur:  make([]float64, k),
		Back: make([]int, maxT*k),
	}
}

// Decode computes the most probable hidden state path and its log joint probability log P(X, Z | p).
// Tie-breaking strictly chooses the smallest state index.
func Decode(p hmm.Params, obs []int, sc *Scratch) (logProb float64, path []int) {
	T := len(obs)
	K := p.K
	x0 := obs[0]
	for i := 0; i < K; i++ {
		sc.Prev[i] = math.Log(p.Pi[i]) + math.Log(p.B[i][x0])
		sc.Back[i] = 0
	}
	for t := 1; t < T; t++ {
		xt := obs[t]
		row := sc.Back[t*K : (t+1)*K]
		for j := 0; j < K; j++ {
			bestVal := math.Inf(-1)
			bestIdx := 0
			for i := 0; i < K; i++ {
				v := sc.Prev[i] + math.Log(p.A[i][j])
				if v > bestVal {
					bestVal = v
					bestIdx = i
				}
			}
			sc.Cur[j] = bestVal + math.Log(p.B[j][xt])
			row[j] = bestIdx
		}
		copy(sc.Prev, sc.Cur)
	}
	bestLog := math.Inf(-1)
	bestLast := 0
	for i := 0; i < K; i++ {
		if sc.Prev[i] > bestLog {
			bestLog = sc.Prev[i]
			bestLast = i
		}
	}
	path = make([]int, T)
	path[T-1] = bestLast
	for t := T - 1; t >= 1; t-- {
		path[t-1] = sc.Back[t*K+path[t]]
	}
	return bestLog, path
}

// BruteForceBestPath enumerates all K^T state paths for Anchor A3 (T <= 10).
func BruteForceBestPath(p hmm.Params, obs []int) (bestLog float64, bestPath []int) {
	T := len(obs)
	K := p.K
	total := 1
	for t := 0; t < T; t++ {
		total *= K
	}
	bestLog = math.Inf(-1)
	bestPath = make([]int, T)
	cur := make([]int, T)
	for idx := 0; idx < total; idx++ {
		rem := idx
		for t := T - 1; t >= 0; t-- {
			cur[t] = rem % K
			rem /= K
		}
		lp := math.Log(p.Pi[cur[0]]) + math.Log(p.B[cur[0]][obs[0]])
		for t := 1; t < T; t++ {
			lp += math.Log(p.A[cur[t-1]][cur[t]]) + math.Log(p.B[cur[t]][obs[t]])
		}
		if lp > bestLog {
			bestLog = lp
			copy(bestPath, cur)
		}
	}
	return bestLog, bestPath
}
