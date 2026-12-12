package psa

import (
	"day024c_hanok_psa/internal/annuity"
	"math"
)

const (
	// MaxMonths is the maximum pool horizon (360 months).
	MaxMonths = annuity.MaxMonths
	// YieldBump is the ±1 bp finite difference step for effective convexity.
	YieldBump = 1e-4
	// NewtonTol is the stopping tolerance for yield round-trip Newton solver.
	NewtonTol = 1e-13
	// NewtonMaxIter is the maximum iterations for yield round-trip Newton solver.
	NewtonMaxIter = 50
)

// Tables holds read-only precomputed lookup tables shared across Layer A goroutines.
type Tables struct {
	Annuity *annuity.Table
	CBP     []int
	YBP     []int
	PSAGrid []int
	SMM     [][MaxMonths + 1]float64 // [psaIdx][monthAge], monthAge = 1..360
	Disc    [][MaxMonths]float64     // [yIdx][i-1] = (1 + y/12)^(-i)
	DiscUp  [][MaxMonths]float64     // [yIdx][i-1] = (1 + (y+1bp)/12)^(-i)
	DiscDn  [][MaxMonths]float64     // [yIdx][i-1] = (1 + (y-1bp)/12)^(-i)
	TYears  [MaxMonths]float64       // [i-1] = i / 12.0
}

// SMMDirect computes PSA CPR and SMM directly for a given PSA speed and pool month age (1..360).
func SMMDirect(psaSpeed, monthAge int) (cpr, smm float64) {
	ramp := float64(monthAge) / 30.0
	if ramp > 1.0 {
		ramp = 1.0
	}
	cpr = ramp * 0.06 * (float64(psaSpeed) / 100.0)
	if cpr <= 0.0 {
		return 0.0, 0.0
	}
	smm = 1.0 - math.Pow(1.0-cpr, 1.0/12.0)
	return cpr, smm
}

// NewTables builds all Layer A lookup tables once.
func NewTables(cBP, yBP, psaGrid []int) *Tables {
	t := &Tables{
		Annuity: annuity.NewTable(cBP),
		CBP:     append([]int(nil), cBP...),
		YBP:     append([]int(nil), yBP...),
		PSAGrid: append([]int(nil), psaGrid...),
		SMM:     make([][MaxMonths + 1]float64, len(psaGrid)),
		Disc:    make([][MaxMonths]float64, len(yBP)),
		DiscUp:  make([][MaxMonths]float64, len(yBP)),
		DiscDn:  make([][MaxMonths]float64, len(yBP)),
	}
	for i := 0; i < MaxMonths; i++ {
		t.TYears[i] = float64(i+1) / 12.0
	}
	for pi, speed := range psaGrid {
		for mAge := 1; mAge <= MaxMonths; mAge++ {
			_, smm := SMMDirect(speed, mAge)
			t.SMM[pi][mAge] = smm
		}
	}
	fillDisc := func(dst *[MaxMonths]float64, y float64) {
		inv := 1.0 / (1.0 + y/12.0)
		p := inv
		for i := 0; i < MaxMonths; i++ {
			dst[i] = p
			p *= inv
		}
	}
	for yi, bp := range yBP {
		y := float64(bp) * 1e-4
		fillDisc(&t.Disc[yi], y)
		fillDisc(&t.DiscUp[yi], y+YieldBump)
		fillDisc(&t.DiscDn[yi], y-YieldBump)
	}
	return t
}

// CellMetrics holds the domain metrics for one Layer A PSA cell.
type CellMetrics struct {
	Price        float64
	WAL          float64
	MacDur       float64
	ModDur       float64
	EffConv      float64
	YieldRT      float64
	PrincipalSum float64
	MinBalance   float64
	NewtonIters  int
	NewtonOK     bool
	NonFinite    bool
	BoundsViol   bool
}

// Workspace holds per-goroutine preallocated scratch arrays so EvalCell performs zero heap allocations.
type Workspace struct {
	CF      [MaxMonths]float64
	HashBuf []byte
}

// NewWorkspace allocates a reusable per-worker workspace.
func NewWorkspace() *Workspace {
	return &Workspace{
		HashBuf: make([]byte, 0, 512),
	}
}

// EvalCell evaluates one deterministic PSA cash-flow cell with zero heap allocations.
func EvalCell(tbl *Tables, cIdx, term, yIdx, age, sBP, psaIdx int, ws *Workspace) CellMetrics {
	c := float64(tbl.CBP[cIdx]) * 1e-4
	y := float64(tbl.YBP[yIdx]) * 1e-4
	cNet := float64(tbl.CBP[cIdx]-sBP) * 1e-4
	rGross := c / 12.0
	rNet := cNet / 12.0
	n := term - age

	annRow := &tbl.Annuity.Factors[cIdx]
	smmRow := &tbl.SMM[psaIdx]
	discRow := &tbl.Disc[yIdx]
	discUpRow := &tbl.DiscUp[yIdx]
	discDnRow := &tbl.DiscDn[yIdx]
	tYears := &tbl.TYears
	cf := &ws.CF

	bal := 1.0
	minBal := 1.0
	prinSum := 0.0
	wal := 0.0
	price := 0.0
	priceUp := 0.0
	priceDn := 0.0
	macNum := 0.0
	boundsViol := false

	for i := 0; i < n; i++ {
		rem := n - i
		pay := bal * annRow[rem]
		sched := pay - bal*rGross
		smm := smmRow[age+i+1]
		if smm < 0.0 || smm > 1.0 {
			boundsViol = true
		}
		pre := (bal - sched) * smm
		intr := bal * rNet
		prin := sched + pre
		cflow := intr + prin
		cf[i] = cflow
		bal = bal - prin
		if bal < minBal {
			minBal = bal
		}
		prinSum += prin
		ty := tYears[i]
		wal += ty * prin
		pv := cflow * discRow[i]
		price += pv
		macNum += ty * pv
		priceUp += cflow * discUpRow[i]
		priceDn += cflow * discDnRow[i]
	}

	if minBal < -1e-15 || price <= 0.0 {
		boundsViol = true
	}

	macDur := macNum / price
	modDur := macDur / (1.0 + y/12.0)
	effConv := (priceUp + priceDn - 2.0*price) / (price * YieldBump * YieldBump)

	yInit := cNet + 0.005
	yRT, iters, ok := SolveYieldNewton(cf[:n], price, yInit)

	nonFin := math.IsNaN(price) || math.IsInf(price, 0) ||
		math.IsNaN(wal) || math.IsInf(wal, 0) ||
		math.IsNaN(macDur) || math.IsInf(macDur, 0) ||
		math.IsNaN(modDur) || math.IsInf(modDur, 0) ||
		math.IsNaN(effConv) || math.IsInf(effConv, 0) ||
		math.IsNaN(yRT) || math.IsInf(yRT, 0) ||
		math.IsNaN(prinSum) || math.IsInf(prinSum, 0)

	return CellMetrics{
		Price:        price,
		WAL:          wal,
		MacDur:       macDur,
		ModDur:       modDur,
		EffConv:      effConv,
		YieldRT:      yRT,
		PrincipalSum: prinSum,
		MinBalance:   minBal,
		NewtonIters:  iters,
		NewtonOK:     ok,
		NonFinite:    nonFin,
		BoundsViol:   boundsViol,
	}
}

// SolveYieldNewton recovers the monthly-compounded yield y from price via safeguarded Newton
// on ln P(y) - ln target = 0 using Horner's rule (zero math.Pow, zero allocations).
func SolveYieldNewton(cf []float64, targetPrice, yInit float64) (float64, int, bool) {
	if targetPrice <= 0.0 || math.IsNaN(targetPrice) || math.IsInf(targetPrice, 0) {
		return math.NaN(), 0, false
	}
	n := len(cf)
	logTarget := math.Log(targetPrice)
	y := yInit
	if y < -0.5 {
		y = 0.05
	}
	yLo, yHi := -0.95, 5.0
	for iter := 1; iter <= NewtonMaxIter; iter++ {
		d := 1.0 / (1.0 + y/12.0)
		pv := 0.0
		dpv := 0.0
		for i := n - 1; i >= 0; i-- {
			dpv = dpv*d + pv
			pv = pv*d + cf[i]
		}
		p := pv * d
		if p <= 0.0 || math.IsNaN(p) || math.IsInf(p, 0) {
			return math.NaN(), iter, false
		}
		// dP/dy = -(pv + d*dpv) * d * d / 12
		dpdy := -(pv + d*dpv) * d * d / 12.0
		f := math.Log(p) - logTarget
		if f > 0.0 {
			if y > yLo {
				yLo = y
			}
		} else {
			if y < yHi {
				yHi = y
			}
		}
		dfdy := dpdy / p
		if dfdy == 0.0 || math.IsNaN(dfdy) {
			return math.NaN(), iter, false
		}
		step := f / dfdy
		yNext := y - step
		if yNext <= yLo || yNext >= yHi || math.IsNaN(yNext) {
			yNext = 0.5 * (yLo + yHi)
		}
		diff := math.Abs(yNext - y)
		y = yNext
		if diff <= NewtonTol && math.Abs(p-targetPrice) <= 1e-12*math.Max(1.0, targetPrice) {
			return y, iter, true
		}
	}
	return y, NewtonMaxIter, false
}
