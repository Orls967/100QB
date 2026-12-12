package convergence

import (
	"day024c_hanok_psa/internal/annuity"
	"day024c_hanok_psa/internal/curve"
	"day024c_hanok_psa/internal/hullwhite"
	"day024c_hanok_psa/internal/mbs"
	"day024c_hanok_psa/internal/prepay"
	"day024c_hanok_psa/internal/rng"
	"fmt"
	"math"
	"sync"
)

const (
	// CouponC is the fixed Layer C coupon (6%).
	CouponC = 0.06
	// StreamsPerSize is the number of independent seed streams per (cell, n).
	StreamsPerSize = 16
)

// Sizes holds the three Monte Carlo path counts for Layer C convergence regression.
var Sizes = [3]int{256, 1024, 4096}

// CellSpec defines one of the 12 Layer C convergence cells.
type CellSpec struct {
	ID    string
	Index int
	LBP   int
	A     float64
	Sigma float64
}

// RunRecord holds one (cell, n, stream) Monte Carlo price observation.
type RunRecord struct {
	CellID string
	NPaths int
	Stream int
	Price  float64
}

// CellResult holds convergence statistics and OLS ln(sd_n) vs ln(n) slope for one Layer C cell.
type CellResult struct {
	Spec           CellSpec
	MeanPrice      [3]float64
	SD             [3]float64
	Slope          float64
	Records        [3 * StreamsPerSize]RunRecord
	NonFiniteCount int
}

// BuildSpecs constructs the 12 Layer C convergence cell specs in canonical ID order.
func BuildSpecs() []CellSpec {
	lGrid := []int{-100, 0, 100}
	asPairs := [][2]float64{
		{0.10, 0.010},
		{0.03, 0.010},
		{0.10, 0.015},
		{0.10, 0.005},
	}
	specs := make([]CellSpec, 0, len(lGrid)*len(asPairs))
	idx := 0
	for _, lbp := range lGrid {
		for _, pair := range asPairs {
			specs = append(specs, CellSpec{
				ID:    fmt.Sprintf("HN_C_%02d", idx),
				Index: idx,
				LBP:   lbp,
				A:     pair[0],
				Sigma: pair[1],
			})
			idx++
		}
	}
	return specs
}

// OLSSlope computes the ordinary least squares slope of ln(sd_n) on ln(n) over the 3 path sizes.
func OLSSlope(sizes [3]int, sds [3]float64) float64 {
	var xs, ys [3]float64
	meanX, meanY := 0.0, 0.0
	for i := 0; i < 3; i++ {
		if sds[i] <= 0.0 || math.IsNaN(sds[i]) {
			return math.NaN()
		}
		xs[i] = math.Log(float64(sizes[i]))
		ys[i] = math.Log(sds[i])
		meanX += xs[i]
		meanY += ys[i]
	}
	meanX /= 3.0
	meanY /= 3.0
	num, den := 0.0, 0.0
	for i := 0; i < 3; i++ {
		dx := xs[i] - meanX
		num += dx * (ys[i] - meanY)
		den += dx * dx
	}
	if den == 0.0 {
		return math.NaN()
	}
	return num / den
}

// evalSingleStream streams nPaths (nPaths/2 antithetic pairs) without large buffers to return PT price at OAS=50bp.
func evalSingleStream(
	streamSeed uint64,
	nPaths int,
	sp hullwhite.StepParams,
	tbl *hullwhite.AffineTable,
	annFactors *[mbs.PoolTerm + 1]float64,
	expOAS *[mbs.PoolTerm]float64,
) float64 {
	r := rng.NewXoshiro256PP(streamSeed)
	pairs := nPaths / 2
	const months = mbs.PoolTerm
	const rGross = CouponC / 12.0
	const rNet = (CouponC - mbs.ServicingFee) / 12.0
	bk := &tbl.Bk

	totalPV := 0.0
	for p := 0; p < pairs; p++ {
		xPos, iPos := 0.0, 0.0
		xNeg, iNeg := 0.0, 0.0
		balPos, balNeg := 1.0, 1.0
		pvPos, pvNeg := 0.0, 0.0

		for m := 0; m < months; m++ {
			var mPos, mNeg float64
			if m == 0 {
				mPos = tbl.M0
				mNeg = tbl.M0
			} else {
				ak := &tbl.Ak[m]
				var sPos, sNeg, p10Pos, p10Neg float64
				for k := 0; k < 10; k++ {
					ep := ak[k] * math.Exp(-bk[k]*xPos)
					en := ak[k] * math.Exp(-bk[k]*xNeg)
					sPos += ep
					sNeg += en
					if k == 9 {
						p10Pos = ep
						p10Neg = en
					}
				}
				mPos = (1.0-p10Pos)/sPos + curve.MortgageSpread
				mNeg = (1.0-p10Neg)/sNeg + curve.MortgageSpread
			}

			z1, z2 := r.NormPair()
			xPos, iPos = sp.Step(xPos, iPos, z1, z2)
			xNeg, iNeg = sp.Step(xNeg, iNeg, -z1, -z2)

			dfPos := math.Exp(-tbl.IntPhi[m]-iPos) * expOAS[m]
			dfNeg := math.Exp(-tbl.IntPhi[m]-iNeg) * expOAS[m]

			smmPos := prepay.SMMFromCPR(prepay.CPR(prepay.M1, m+1, CouponC, mPos, 1.0))
			smmNeg := prepay.SMMFromCPR(prepay.CPR(prepay.M1, m+1, CouponC, mNeg, 1.0))

			af := annFactors[months-m]
			schedPos := balPos * (af - rGross)
			prePos := (balPos - schedPos) * smmPos
			cfPos := balPos*rNet + schedPos + prePos
			balPos -= schedPos + prePos
			pvPos += cfPos * dfPos

			schedNeg := balNeg * (af - rGross)
			preNeg := (balNeg - schedNeg) * smmNeg
			cfNeg := balNeg*rNet + schedNeg + preNeg
			balNeg -= schedNeg + preNeg
			pvNeg += cfNeg * dfNeg
		}
		totalPV += pvPos + pvNeg
	}
	return totalPV / float64(nPaths)
}

type convTask struct {
	cellIdx   int
	sizeIdx   int
	streamIdx int
}

// Run executes Layer C convergence cells across workers with deterministic canonical reduction.
func Run(seed uint64, specs []CellSpec, sizes [3]int, streams, workers int) []CellResult {
	if workers < 1 {
		workers = 1
	}
	var annFactors [mbs.PoolTerm + 1]float64
	for k := 1; k <= mbs.PoolTerm; k++ {
		annFactors[k] = annuity.Factor(CouponC, k)
	}
	expOAS := mbs.PrecomputeOASDisc(mbs.OASBase)

	tables := make([]*hullwhite.AffineTable, len(specs))
	steps := make([]hullwhite.StepParams, len(specs))
	for i, sp := range specs {
		tables[i] = hullwhite.NewAffineTable(sp.A, sp.Sigma, float64(sp.LBP)*1e-4, mbs.PoolTerm)
		steps[i] = hullwhite.NewStepParams(sp.A, sp.Sigma, hullwhite.DT)
	}

	tasks := make([]convTask, 0, len(specs)*3*streams)
	for ci := range specs {
		for ni := 0; ni < 3; ni++ {
			for si := 0; si < streams; si++ {
				tasks = append(tasks, convTask{cellIdx: ci, sizeIdx: ni, streamIdx: si})
			}
		}
	}

	prices := make([]float64, len(tasks))
	var wg sync.WaitGroup
	if workers > len(tasks) && len(tasks) > 0 {
		workers = len(tasks)
	}
	wg.Add(workers)
	for w := 0; w < workers; w++ {
		go func(wID int) {
			defer wg.Done()
			// Strided dispatch balances large n=4096 tasks evenly across workers.
			for ti := wID; ti < len(tasks); ti += workers {
				tk := tasks[ti]
				n := sizes[tk.sizeIdx]
				sSeed := seed ^
					(uint64(tk.cellIdx+1) * 0x9e3779b97f4a7c15) ^
					(uint64(n) * 0xbf58476d1ce4e5b9) ^
					(uint64(tk.streamIdx+1) * 0x94d049bb133111eb) ^
					0xC040C040C040C040
				prices[ti] = evalSingleStream(sSeed, n, steps[tk.cellIdx], tables[tk.cellIdx], &annFactors, &expOAS)
			}
		}(w)
	}
	wg.Wait()

	out := make([]CellResult, len(specs))
	for ci, sp := range specs {
		res := CellResult{Spec: sp}
		recPos := 0
		for ni := 0; ni < 3; ni++ {
			sum, sqSum := 0.0, 0.0
			for si := 0; si < streams; si++ {
				ti := (ci*3+ni)*streams + si
				pr := prices[ti]
				if math.IsNaN(pr) || math.IsInf(pr, 0) || pr <= 0.0 {
					res.NonFiniteCount++
				}
				sum += pr
				sqSum += pr * pr
				if recPos < len(res.Records) {
					res.Records[recPos] = RunRecord{
						CellID: sp.ID,
						NPaths: sizes[ni],
						Stream: si,
						Price:  pr,
					}
					recPos++
				}
			}
			sf := float64(streams)
			mean := sum / sf
			varEst := 0.0
			if streams > 1 {
				varEst = (sqSum - sf*mean*mean) / float64(streams-1)
				if varEst < 0.0 {
					varEst = 0.0
				}
			}
			res.MeanPrice[ni] = mean
			res.SD[ni] = math.Sqrt(varEst)
		}
		res.Slope = OLSSlope(sizes, res.SD)
		if math.IsNaN(res.Slope) || math.IsInf(res.Slope, 0) {
			res.NonFiniteCount++
		}
		out[ci] = res
	}
	return out
}
