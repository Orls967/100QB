package dynamics

import (
	"math"
	"pnyx/internal/bne"
	"pnyx/internal/diagnose"
	"pnyx/internal/rng"
	"pnyx/internal/values"
	"pnyx/internal/winprob"
)

// DefaultRounds and checkpoint cadence locked in SPEC.
const (
	DefaultRounds = 1500
	RecordEvery   = 10
	TailWindowPts = 50 // last 500 rounds / 10 = 50 points
	TieTol        = 1e-12
)

// Scratch holds all pre-allocated buffers for one worker goroutine (zero allocations in hot loop).
type Scratch struct {
	Sigma    []float64 // V * B flat row-major
	VMid     []float64 // V
	VMass    []float64 // V
	BMid     []float64 // B
	PB       []float64 // B
	CDF      []float64 // B
	CDFM     []float64 // B
	W        []float64 // B
	BR       []int     // V
	MBids    []float64 // V
	Coeffs   []float64 // max N
	ErrHist  []float64 // DefaultRounds / RecordEvery
}

// NewScratch allocates workspace sized for maximum V, B, N, and rounds.
func NewScratch(maxV, maxB, maxN, maxRounds int) *Scratch {
	histLen := maxRounds/RecordEvery + 1
	return &Scratch{
		Sigma:   make([]float64, maxV*maxB),
		VMid:    make([]float64, maxV),
		VMass:   make([]float64, maxV),
		BMid:    make([]float64, maxB),
		PB:      make([]float64, maxB),
		CDF:     make([]float64, maxB),
		CDFM:    make([]float64, maxB),
		W:       make([]float64, maxB),
		BR:      make([]int, maxV),
		MBids:   make([]float64, maxV),
		Coeffs:  make([]float64, maxN),
		ErrHist: make([]float64, histLen),
	}
}

// InitUniform sets sigma[j][k] = 1/B for all j, k.
func InitUniform(vCount, bCount int, sigma []float64) {
	p := 1.0 / float64(bCount)
	tot := vCount * bCount
	for idx := 0; idx < tot; idx++ {
		sigma[idx] = p
	}
}

// InitDirichlet1 draws each row sigma[j] independently from Dirichlet(1,...,1) via Exp(1).
func InitDirichlet1(vCount, bCount int, sigma []float64, r *rng.Xoshiro256PP) {
	for j := 0; j < vCount; j++ {
		row := sigma[j*bCount : (j+1)*bCount]
		sum := 0.0
		for k := 0; k < bCount; k++ {
			e := r.Exp1()
			row[k] = e
			sum += e
		}
		inv := 1.0 / sum
		for k := 0; k < bCount; k++ {
			row[k] *= inv
		}
	}
}

// ComputeOpponentBidDist computes pb[k] = sum_j vMass[j] * sigma[j*B + k].
func ComputeOpponentBidDist(vCount, bCount int, vMass, sigma, pb []float64) {
	for k := 0; k < bCount; k++ {
		pb[k] = 0.0
	}
	for j := 0; j < vCount; j++ {
		mj := vMass[j]
		row := sigma[j*bCount : (j+1)*bCount]
		for k := 0; k < bCount; k++ {
			pb[k] += mj * row[k]
		}
	}
}

// BestResponseForRow computes the deterministic tie-broken best response bid index for one value v.
// Rule (SPEC): maximize u[k] = (v - b_k) * w[k]; if max u <= 0 return 0;
// else return smallest k with u_max - u[k] <= 1e-12.
func BestResponseForRow(v float64, bMid, w []float64) int {
	uMax := math.Inf(-1)
	bCount := len(bMid)
	for k := 0; k < bCount; k++ {
		u := (v - bMid[k]) * w[k]
		if u > uMax {
			uMax = u
		}
	}
	if uMax <= 0.0 {
		return 0
	}
	thresh := uMax - TieTol
	for k := 0; k < bCount; k++ {
		u := (v - bMid[k]) * w[k]
		if u >= thresh {
			return k
		}
	}
	return 0
}

// StepDamped applies one damped best-response iteration:
// 1) compute opponent bid distribution pb,
// 2) compute win probabilities w[k],
// 3) compute deterministic BR[j] for each j,
// 4) update sigma[j][k] = (1-lambda)*sigma[j][k] + lambda*1_{k==BR[j]}.
func StepDamped(n, vCount, bCount int, lambda float64, vMid, vMass, bMid, coeffs, sigma, pb, cdf, cdfm, w []float64, br []int) {
	ComputeOpponentBidDist(vCount, bCount, vMass, sigma, pb)
	winprob.WinProbSum(n, pb, coeffs, cdf, cdfm, w)
	for j := 0; j < vCount; j++ {
		br[j] = BestResponseForRow(vMid[j], bMid, w)
	}
	oneMinus := 1.0 - lambda
	if lambda == 1.0 {
		tot := vCount * bCount
		for idx := 0; idx < tot; idx++ {
			sigma[idx] = 0.0
		}
		for j := 0; j < vCount; j++ {
			sigma[j*bCount+br[j]] = 1.0
		}
		return
	}
	for j := 0; j < vCount; j++ {
		row := sigma[j*bCount : (j+1)*bCount]
		for k := 0; k < bCount; k++ {
			row[k] *= oneMinus
		}
		row[br[j]] += lambda
	}
}

// RunMetrics summarizes one full trajectory of T damped best-response rounds.
type RunMetrics struct {
	ErrFinal       float64
	ErrMin         float64
	Osc            float64
	Converged      bool
	RevDynamics    float64
	RevBNE         float64
	RevRelErr      float64
	MonoFrac       float64
	MaxRowMassErr  float64
	MinSigmaEntry  float64
	HasNaNInf      bool
}

// RunTrajectory executes T damped best-response rounds from startIdx (0=uniform, 1/2=Dirichlet(1)).
func RunTrajectory(n int, alpha, lambda float64, vCount, bCount, rounds, startIdx, cellIdx int, seed uint64, sc *Scratch) RunMetrics {
	vMid := sc.VMid[:vCount]
	vMass := sc.VMass[:vCount]
	bMid := sc.BMid[:bCount]
	pb := sc.PB[:bCount]
	cdf := sc.CDF[:bCount]
	cdfm := sc.CDFM[:bCount]
	w := sc.W[:bCount]
	br := sc.BR[:vCount]
	mBids := sc.MBids[:vCount]
	coeffs := sc.Coeffs[:n]
	sigma := sc.Sigma[:vCount*bCount]

	values.BuildValueGrid(vCount, alpha, vMid, vMass)
	values.BuildBidGrid(bCount, bMid)
	winprob.PrecomputeBinomDiv(n, coeffs)

	if startIdx == 0 {
		InitUniform(vCount, bCount, sigma)
	} else {
		r := rng.SeedFrom3(seed, cellIdx, startIdx)
		InitDirichlet1(vCount, bCount, sigma, r)
	}

	kappa := bne.Kappa(n, alpha)
	revBNE := bne.ExpectedV2Closed(n, alpha)
	errMin := math.Inf(1)
	maxRowErr := 0.0
	minSig := math.Inf(1)
	hasNaN := false
	histCount := 0

	for round := 1; round <= rounds; round++ {
		StepDamped(n, vCount, bCount, lambda, vMid, vMass, bMid, coeffs, sigma, pb, cdf, cdfm, w, br)
		if round%RecordEvery == 0 {
			diagnose.MeanBids(vCount, bCount, sigma, bMid, mBids)
			e := diagnose.StrategyError(vCount, mBids, vMid, kappa)
			if math.IsNaN(e) || math.IsInf(e, 0) {
				hasNaN = true
			}
			sc.ErrHist[histCount] = e
			histCount++
			if e < errMin {
				errMin = e
			}
			// Audit row mass conservation & non-negativity at every recorded round (A7)
			for j := 0; j < vCount; j++ {
				row := sigma[j*bCount : (j+1)*bCount]
				rs := 0.0
				for k := 0; k < bCount; k++ {
					val := row[k]
					if val < minSig {
						minSig = val
					}
					if math.IsNaN(val) || math.IsInf(val, 0) {
						hasNaN = true
					}
					rs += val
				}
				if d := math.Abs(rs - 1.0); d > maxRowErr {
					maxRowErr = d
				}
			}
		}
	}

	errFinal := sc.ErrHist[histCount-1]
	tailStart := histCount - TailWindowPts
	if tailStart < 0 {
		tailStart = 0
	}
	osc := diagnose.OscillationSD(sc.ErrHist[tailStart:histCount])
	conv := diagnose.IsConverged(osc, errMin, errFinal)

	// Final seller revenue & monotonicity under final sigma
	ComputeOpponentBidDist(vCount, bCount, vMass, sigma, pb)
	winprob.WinProbSum(n, pb, coeffs, cdf, cdfm, w)
	revDyn := diagnose.SellerRevenue(n, bMid, pb, w)
	revRelErr := math.Abs(revDyn-revBNE) / revBNE
	diagnose.MeanBids(vCount, bCount, sigma, bMid, mBids)
	monoFrac := diagnose.MonotoneFraction(mBids)

	if math.IsNaN(revDyn) || math.IsInf(revDyn, 0) || math.IsNaN(osc) || math.IsInf(osc, 0) || math.IsNaN(monoFrac) {
		hasNaN = true
	}

	return RunMetrics{
		ErrFinal:      errFinal,
		ErrMin:        errMin,
		Osc:           osc,
		Converged:     conv,
		RevDynamics:   revDyn,
		RevBNE:        revBNE,
		RevRelErr:     revRelErr,
		MonoFrac:      monoFrac,
		MaxRowMassErr: maxRowErr,
		MinSigmaEntry: minSig,
		HasNaNInf:     hasNaN,
	}
}
