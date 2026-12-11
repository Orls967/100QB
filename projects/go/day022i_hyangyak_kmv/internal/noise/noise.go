package noise

import (
	"hyangyak/internal/fixedpoint"
	"hyangyak/internal/merton"
	"hyangyak/internal/rng"
	"math"
	"sort"
)

// NuValues lists the 6 noise levels (0 = noiseless, plus 5 multiplicative lognormal levels).
var NuValues = [6]float64{0, 0.005, 0.01, 0.02, 0.05, 0.10}

// NuMetrics holds aggregated metrics for one (set, nu) pair.
type NuMetrics struct {
	Nu         float64
	Reps       int
	IterMedian float64
	IterP90    float64
	IterMax    int
	FailCount  int
	FailFrac   float64
	DDErrMean  float64
	DDErrSD    float64
	DDErrRMSE  float64
	SigVErrSD  float64
	VErrSD     float64
	PDErrSD    float64
}

// Scratch holds pre-allocated slices per worker goroutine (zero allocations in hot loop).
type Scratch struct {
	Iters    []float64
	DDErrs   []float64
	SigVErrs []float64
	VErrs    []float64
	PDErrs   []float64
}

// NewScratch allocates buffers for up to maxReps replications.
func NewScratch(maxReps int) *Scratch {
	return &Scratch{
		Iters:    make([]float64, maxReps),
		DDErrs:   make([]float64, maxReps),
		SigVErrs: make([]float64, maxReps),
		VErrs:    make([]float64, maxReps),
		PDErrs:   make([]float64, maxReps),
	}
}

func quantileSorted(sorted []float64, p float64) float64 {
	n := len(sorted)
	if n == 0 {
		return 0
	}
	if n == 1 {
		return sorted[0]
	}
	pos := p * float64(n-1)
	lo := int(math.Floor(pos))
	hi := int(math.Ceil(pos))
	if lo == hi {
		return sorted[lo]
	}
	w := pos - float64(lo)
	return sorted[lo]*(1.0-w) + sorted[hi]*w
}

func meanAndSD(vals []float64) (mean, sd, rmse float64) {
	n := len(vals)
	if n == 0 {
		return 0, 0, 0
	}
	var sum, sum2 float64
	for _, v := range vals {
		sum += v
		sum2 += v * v
	}
	nf := float64(n)
	mean = sum / nf
	rmse = math.Sqrt(sum2 / nf)
	if n > 1 {
		v := (sum2 - sum*sum/nf) / float64(n-1)
		if v < 0 {
			v = 0
		}
		sd = math.Sqrt(v)
	}
	return mean, sd, rmse
}

// EvalNu runs reps noisy KMV solves for a given (set, nuIdx) using pre-allocated scratch.
func EvalNu(setIdx, nuIdx int, nu float64, reps int, seed uint64, eTrue, sigETrue, d, r, t, vTrue, sigVTrue, ddTrue, pdTrue float64, sc *Scratch) NuMetrics {
	var failCount, convCount, iterMax int
	df := math.Exp(-r * t)
	sqrtT := math.Sqrt(t)
	for rep := 0; rep < reps; rep++ {
		prng := rng.SeedFrom4(seed, setIdx, nuIdx, rep)
		z1, z2 := prng.NormPair()
		eObs := eTrue * math.Exp(nu*z1)
		sigEObs := sigETrue * math.Exp(nu*z2)

		res := fixedpoint.SolvePrecomp(eObs, sigEObs, d, r, t, df, sqrtT, 1000)
		sc.Iters[rep] = float64(res.Iters)
		if res.Iters > iterMax {
			iterMax = res.Iters
		}
		if !res.Converged || math.IsNaN(res.DD) {
			failCount++
		} else {
			sc.DDErrs[convCount] = res.DD - ddTrue
			sc.SigVErrs[convCount] = res.SigV - sigVTrue
			sc.VErrs[convCount] = res.V - vTrue
			sc.PDErrs[convCount] = res.PD - pdTrue
			convCount++
		}
	}

	sort.Float64s(sc.Iters[:reps])
	ddMean, ddSD, ddRMSE := meanAndSD(sc.DDErrs[:convCount])
	_, sigSD, _ := meanAndSD(sc.SigVErrs[:convCount])
	_, vSD, _ := meanAndSD(sc.VErrs[:convCount])
	_, pdSD, _ := meanAndSD(sc.PDErrs[:convCount])

	_ = merton.Forward // keep dependency explicit if needed
	return NuMetrics{
		Nu:         nu,
		Reps:       reps,
		IterMedian: quantileSorted(sc.Iters[:reps], 0.50),
		IterP90:    quantileSorted(sc.Iters[:reps], 0.90),
		IterMax:    iterMax,
		FailCount:  failCount,
		FailFrac:   float64(failCount) / float64(reps),
		DDErrMean:  ddMean,
		DDErrSD:    ddSD,
		DDErrRMSE:  ddRMSE,
		SigVErrSD:  sigSD,
		VErrSD:     vSD,
		PDErrSD:    pdSD,
	}
}
