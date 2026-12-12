package forward

import (
	"dougong/internal/hmm"
	"math"
)

// Scratch holds preallocated forward-backward buffers for zero-allocation EM iterations.
type Scratch struct {
	MaxT int
	K    int
	M    int
	C    []float64
	Alpha []float64 // T * K
	Beta  []float64 // T * K
	Gamma []float64 // T * K
	XiSum []float64 // K * K
	BNum  []float64 // K * M
	GDen  []float64 // K
	XDen  []float64 // K
	MaxExpectConsErr float64
}

// NewScratch allocates buffers for sequences up to maxT and K states, M symbols.
func NewScratch(maxT, k, m int) *Scratch {
	return &Scratch{
		MaxT:  maxT,
		K:     k,
		M:     m,
		C:     make([]float64, maxT),
		Alpha: make([]float64, maxT*k),
		Beta:  make([]float64, maxT*k),
		Gamma: make([]float64, maxT*k),
		XiSum: make([]float64, k*k),
		BNum:  make([]float64, k*m),
		GDen:  make([]float64, k),
		XDen:  make([]float64, k),
	}
}

// ScaledForward computes scaled forward probabilities alpha_t, scaling factors c_t, and log L.
// Returns (logL, ok) where ok is false if any c_t <= 0 or NaN/Inf occurs.
func ScaledForward(p hmm.Params, obs []int, sc *Scratch) (float64, bool) {
	T := len(obs)
	K := p.K
	x0 := obs[0]
	c0 := 0.0
	for i := 0; i < K; i++ {
		v := p.Pi[i] * p.B[i][x0]
		sc.Alpha[i] = v
		c0 += v
	}
	if c0 <= 0.0 || math.IsNaN(c0) || math.IsInf(c0, 0) {
		return math.NaN(), false
	}
	inv0 := 1.0 / c0
	for i := 0; i < K; i++ {
		sc.Alpha[i] *= inv0
	}
	sc.C[0] = c0
	logL := math.Log(c0)

	for t := 1; t < T; t++ {
		xt := obs[t]
		prev := sc.Alpha[(t-1)*K : t*K]
		cur := sc.Alpha[t*K : (t+1)*K]
		ct := 0.0
		for j := 0; j < K; j++ {
			s := 0.0
			for i := 0; i < K; i++ {
				s += prev[i] * p.A[i][j]
			}
			v := s * p.B[j][xt]
			cur[j] = v
			ct += v
		}
		if ct <= 0.0 || math.IsNaN(ct) || math.IsInf(ct, 0) {
			return math.NaN(), false
		}
		inv := 1.0 / ct
		for j := 0; j < K; j++ {
			cur[j] *= inv
		}
		sc.C[t] = ct
		logL += math.Log(ct)
	}
	return logL, true
}

// ScaledBackwardAndAccumulate computes beta_t, gamma_t, and accumulated xi/gamma numerators
// for the M-step without heap allocations. Also checks sum_i gamma_t(i) == 1 and sum_j xi_t(i,j) == gamma_t(i).
func ScaledBackwardAndAccumulate(p hmm.Params, obs []int, sc *Scratch) {
	T := len(obs)
	K := p.K
	M := p.M

	for i := range sc.XiSum {
		sc.XiSum[i] = 0.0
	}
	for i := range sc.BNum {
		sc.BNum[i] = 0.0
	}
	for i := 0; i < K; i++ {
		sc.GDen[i] = 0.0
		sc.XDen[i] = 0.0
	}

	// t = T-1: beta_{T-1}(i) = 1
	last := (T - 1) * K
	sumG := 0.0
	xLast := obs[T-1]
	for i := 0; i < K; i++ {
		sc.Beta[last+i] = 1.0
		g := sc.Alpha[last+i]
		sc.Gamma[last+i] = g
		sumG += g
		sc.GDen[i] += g
		sc.BNum[i*M+xLast] += g
	}
	if e := math.Abs(sumG - 1.0); e > sc.MaxExpectConsErr {
		sc.MaxExpectConsErr = e
	}

	for t := T - 2; t >= 0; t-- {
		xNext := obs[t+1]
		xt := obs[t]
		invCNext := 1.0 / sc.C[t+1]
		curA := sc.Alpha[t*K : (t+1)*K]
		curB := sc.Beta[t*K : (t+1)*K]
		nextB := sc.Beta[(t+1)*K : (t+2)*K]
		curG := sc.Gamma[t*K : (t+1)*K]

		sumG = 0.0
		for i := 0; i < K; i++ {
			bSum := 0.0
			xiRowSum := 0.0
			for j := 0; j < K; j++ {
				emitBeta := p.B[j][xNext] * nextB[j]
				bSum += p.A[i][j] * emitBeta
				xi := curA[i] * p.A[i][j] * emitBeta * invCNext
				sc.XiSum[i*K+j] += xi
				sc.XDen[i] += xi
				xiRowSum += xi
			}
			betaVal := bSum * invCNext
			curB[i] = betaVal
			g := curA[i] * betaVal
			curG[i] = g
			sumG += g
			sc.GDen[i] += g
			sc.BNum[i*M+xt] += g
			if e := math.Abs(xiRowSum - g); e > sc.MaxExpectConsErr {
				sc.MaxExpectConsErr = e
			}
		}
		if e := math.Abs(sumG - 1.0); e > sc.MaxExpectConsErr {
			sc.MaxExpectConsErr = e
		}
	}
}

func logSumExpSlice(vals []float64) float64 {
	mx := math.Inf(-1)
	for _, v := range vals {
		if v > mx {
			mx = v
		}
	}
	if math.IsInf(mx, -1) {
		return mx
	}
	sum := 0.0
	for _, v := range vals {
		sum += math.Exp(v - mx)
	}
	return mx + math.Log(sum)
}

// LogSpaceForward computes log P(obs | p) independently in log-sum-exp space (Anchor A2).
func LogSpaceForward(p hmm.Params, obs []int) float64 {
	T := len(obs)
	K := p.K
	prev := make([]float64, K)
	cur := make([]float64, K)
	tmp := make([]float64, K)
	x0 := obs[0]
	for i := 0; i < K; i++ {
		prev[i] = math.Log(p.Pi[i]) + math.Log(p.B[i][x0])
	}
	for t := 1; t < T; t++ {
		xt := obs[t]
		for j := 0; j < K; j++ {
			for i := 0; i < K; i++ {
				tmp[i] = prev[i] + math.Log(p.A[i][j])
			}
			cur[j] = logSumExpSlice(tmp) + math.Log(p.B[j][xt])
		}
		copy(prev, cur)
	}
	return logSumExpSlice(prev)
}

// BruteForceEnumerate computes exact log L and marginal gamma_t by enumerating all K^T state paths (Anchors A1, A4).
func BruteForceEnumerate(p hmm.Params, obs []int) (logL float64, gamma [][]float64) {
	T := len(obs)
	K := p.K
	totalPaths := 1
	for t := 0; t < T; t++ {
		totalPaths *= K
	}
	gamma = make([][]float64, T)
	for t := 0; t < T; t++ {
		gamma[t] = make([]float64, K)
	}
	states := make([]int, T)
	totalProb := 0.0
	for idx := 0; idx < totalPaths; idx++ {
		rem := idx
		for t := T - 1; t >= 0; t-- {
			states[t] = rem % K
			rem /= K
		}
		prob := p.Pi[states[0]] * p.B[states[0]][obs[0]]
		for t := 1; t < T; t++ {
			prob *= p.A[states[t-1]][states[t]] * p.B[states[t]][obs[t]]
		}
		totalProb += prob
		for t := 0; t < T; t++ {
			gamma[t][states[t]] += prob
		}
	}
	for t := 0; t < T; t++ {
		for i := 0; i < K; i++ {
			gamma[t][i] /= totalProb
		}
	}
	return math.Log(totalProb), gamma
}
