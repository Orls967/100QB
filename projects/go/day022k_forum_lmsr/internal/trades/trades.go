package trades

import (
	"forum/internal/dirichlet"
	"forum/internal/kl"
	"forum/internal/lmsr"
	"forum/internal/rng"
	"math"
)

// Scratch holds pre-allocated per-worker buffers (zero allocations in path hot loop).
type Scratch struct {
	P0        []float64
	Q0        []float64
	Q         []float64
	QDirect   []float64
	PTrue     []float64
	Noise     []float64
	Belief    []float64
	PCur      []float64
	PDirect   []float64
	LossSeq   []float64
	LossDir   []float64
	LossAna   []float64
	QRT       []float64
	PRT       []float64
	Delta     []float64
}

// NewScratch allocates buffers for up to maxN outcomes.
func NewScratch(maxN int) *Scratch {
	return &Scratch{
		P0:      make([]float64, maxN),
		Q0:      make([]float64, maxN),
		Q:       make([]float64, maxN),
		QDirect: make([]float64, maxN),
		PTrue:   make([]float64, maxN),
		Noise:   make([]float64, maxN),
		Belief:  make([]float64, maxN),
		PCur:    make([]float64, maxN),
		PDirect: make([]float64, maxN),
		LossSeq: make([]float64, maxN),
		LossDir: make([]float64, maxN),
		LossAna: make([]float64, maxN),
		QRT:     make([]float64, maxN),
		PRT:     make([]float64, maxN),
		Delta:   make([]float64, maxN),
	}
}

// PathOutcome captures all per-path metrics and audit errors for one trading trajectory.
type PathOutcome struct {
	LossRealized     float64
	LossMax          float64
	BKLTrue          float64
	ExpectedLoss     float64
	GibbsGap         float64
	GibbsEqErr       float64
	IdentityErr      float64
	BoundExcess      float64
	BoundViolated    bool
	TelescopeErr     float64
	PathIndepErr     float64
	RoundTripErr     float64
	HasNaNInf        bool
}

// SimulatePath runs one sequential trading trajectory of T traders using pre-allocated scratch.
// If checkExtra is true, also verifies exact Gibbs equality at p_tilde = p and round-trip placebo.
func SimulatePath(n int, b, alpha float64, tSteps int, p0, q0 []float64, cQ0 float64, r *rng.Xoshiro256PP, sc *Scratch, checkExtra bool) PathOutcome {
	pTrue := sc.PTrue[:n]
	noise := sc.Noise[:n]
	belief := sc.Belief[:n]
	q := sc.Q[:n]
	pCur := sc.PCur[:n]
	lossSeq := sc.LossSeq[:n]
	lossAna := sc.LossAna[:n]

	// 1. Draw true outcome distribution p ~ Dirichlet(alpha * 1)
	dirichlet.SampleSymmetric(alpha, n, r, pTrue)

	// 2. Initialize market at q0
	copy(q, q0)
	copy(pCur, p0)
	cCur := cQ0
	sumPayments := 0.0

	// 3. T sequential traders: belief_t = 0.5*p + 0.5*Dirichlet(alpha*1)
	for t := 0; t < tSteps; t++ {
		dirichlet.SampleSymmetric(alpha, n, r, noise)
		for i := 0; i < n; i++ {
			belief[i] = 0.5*pTrue[i] + 0.5*noise[i]
		}
		var pay float64
		pay, cCur = lmsr.TradeToBelief(q, pCur, belief, b, cCur)
		sumPayments += pay
	}

	// 4. Draw realized outcome i* ~ p
	iStar := dirichlet.SampleCategorical(pTrue, r)

	// 5. Realized losses, analytic identity, bound check, telescoping
	lmsr.Losses(q, q0, cCur, cQ0, lossSeq)
	lmsr.LossesAnalytic(pCur, p0, b, lossAna)

	lossRealized := lossSeq[iStar]
	lossMax := lossSeq[0]
	idErr := 0.0
	boundExcess := 0.0
	boundViol := false
	hasNF := math.IsNaN(cCur) || math.IsInf(cCur, 0) || math.IsNaN(sumPayments) || math.IsInf(sumPayments, 0)

	for i := 0; i < n; i++ {
		li := lossSeq[i]
		if math.IsNaN(li) || math.IsInf(li, 0) {
			hasNF = true
		}
		if li > lossMax {
			lossMax = li
		}
		d := math.Abs(li - lossAna[i])
		if d > idErr {
			idErr = d
		}
		bndI := b * math.Log(1.0/p0[i])
		exc := li - bndI
		if exc > boundExcess {
			boundExcess = exc
		}
		if exc > 1e-9 {
			boundViol = true
		}
	}

	teleErr := math.Abs(sumPayments - (cCur - cQ0))

	// 6. Expected loss and Gibbs gap: E_p[loss] = b*(KL(p||p0) - KL(p||p_T))
	bKL := b * kl.Divergence(pTrue, p0)
	expLoss := kl.ExpectedLossUnderP(pTrue, lossSeq)
	gibbsGap := bKL - expLoss

	// 7. Path independence: direct single trade from p0 to final belief p_T vs T sequential trades
	qDir := sc.QDirect[:n]
	pDir := sc.PDirect[:n]
	lossDir := sc.LossDir[:n]
	copy(qDir, q0)
	copy(pDir, p0)
	_, cDir := lmsr.TradeToBelief(qDir, pDir, belief, b, cQ0)
	lmsr.Losses(qDir, q0, cDir, cQ0, lossDir)
	pathIndepErr := 0.0
	for i := 0; i < n; i++ {
		if d := math.Abs(lossSeq[i] - lossDir[i]); d > pathIndepErr {
			pathIndepErr = d
		}
	}

	// 8. Optional checks (exact Gibbs equality at p_tilde = p & round-trip buy delta then sell -delta)
	gibbsEqErr := 0.0
	rtErr := 0.0
	if checkExtra {
		// Direct move to true p: E_p[loss] must equal b * KL(p || p0)
		copy(qDir, q0)
		copy(pDir, p0)
		_, cTrue := lmsr.TradeToBelief(qDir, pDir, pTrue, b, cQ0)
		lmsr.Losses(qDir, q0, cTrue, cQ0, lossDir)
		expTrue := kl.ExpectedLossUnderP(pTrue, lossDir)
		gibbsEqErr = math.Abs(expTrue - bKL)

		// Round-trip placebo: from q, buy delta = q - q0 (or belief shift), then sell -delta
		qRT := sc.QRT[:n]
		delta := sc.Delta[:n]
		for i := 0; i < n; i++ {
			delta[i] = b * math.Log(pTrue[i]/pCur[i])
			qRT[i] = q[i] + delta[i]
		}
		cBuy := lmsr.Cost(qRT, b)
		buyPay := cBuy - cCur
		for i := 0; i < n; i++ {
			qRT[i] -= delta[i]
		}
		cSell := lmsr.Cost(qRT, b)
		sellPay := cSell - cBuy
		rtErr = math.Abs(buyPay + sellPay)
		lmsr.Losses(qRT, q0, cSell, cQ0, lossDir)
		for i := 0; i < n; i++ {
			if d := math.Abs(lossDir[i] - lossSeq[i]); d > rtErr {
				rtErr = d
			}
		}
	}

	return PathOutcome{
		LossRealized:  lossRealized,
		LossMax:       lossMax,
		BKLTrue:       bKL,
		ExpectedLoss:  expLoss,
		GibbsGap:      gibbsGap,
		GibbsEqErr:    gibbsEqErr,
		IdentityErr:   idErr,
		BoundExcess:   boundExcess,
		BoundViolated: boundViol,
		TelescopeErr:  teleErr,
		PathIndepErr:  pathIndepErr,
		RoundTripErr:  rtErr,
		HasNaNInf:     hasNF,
	}
}

// ExtremeTightnessProbe drives market price to an extreme distribution with min_i p_i = 1e-9
// concentrating mass 1 - (n-1)*1e-9 on argmin_i p0_i, and returns loss_max / bound_worst.
func ExtremeTightnessProbe(n int, b float64, p0, q0 []float64, cQ0 float64, sc *Scratch) float64 {
	bound, minIdx := lmsr.WorstBound(p0, b)
	pExt := sc.Belief[:n]
	const eps = 1e-9
	for i := 0; i < n; i++ {
		pExt[i] = eps
	}
	pExt[minIdx] = 1.0 - float64(n-1)*eps

	q := sc.Q[:n]
	pCur := sc.PCur[:n]
	loss := sc.LossSeq[:n]
	copy(q, q0)
	copy(pCur, p0)
	_, cNew := lmsr.TradeToBelief(q, pCur, pExt, b, cQ0)
	lmsr.Losses(q, q0, cNew, cQ0, loss)

	lMax := loss[0]
	for i := 1; i < n; i++ {
		if loss[i] > lMax {
			lMax = loss[i]
		}
	}
	return lMax / bound
}
