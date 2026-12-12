package paths

import (
	"koinonia/internal/binom"
	"koinonia/internal/quote"
	"math"
)

// MaxTrades is the locked trajectory length t = 0..300.
const MaxTrades = 300

// SampleSteps are the 10 snapshot steps recorded in paths.csv.gz.
var SampleSteps = [10]int{0, 1, 2, 5, 10, 25, 50, 100, 200, 300}

// StepSnapshot holds exact conditional expectations at trade count t given truth V.
type StepSnapshot struct {
	T        int
	Ask      float64
	Bid      float64
	Spread   float64
	PostMean float64
}

// TrajectoryResult summarizes the exact t=0..300 path for one (mu, p0, q, V) cell.
type TrajectoryResult struct {
	Snapshots         [10]StepSnapshot
	Ask0              float64
	Bid0              float64
	Spread0           float64
	Ask300            float64
	Bid300            float64
	Spread300         float64
	PostMean300       float64
	SpreadRatio       float64
	TLearn            int
	MonoLearnViol     int
	OrderViol         int
	MaxProbConsErr    float64
	MaxPostOutOfRange float64
	HasNaNInf         bool
	AllPostMeans      [MaxTrades + 1]float64
	AllSpreads        [MaxTrades + 1]float64
}

// Scratch holds pre-allocated binomial weight buffer for zero-allocation trajectory evaluation.
type Scratch struct {
	Weights []float64 // length MaxTrades + 1
}

// NewScratch allocates a workspace buffer sized for MaxTrades.
func NewScratch() *Scratch {
	return &Scratch{Weights: make([]float64, MaxTrades+1)}
}

// EvaluateExactTrajectory computes exact conditional expectations E[ask_t, bid_t, spread_t, p_t | V]
// for t = 0..300 by summing over Binomial(t, b_V) without Monte Carlo approximation.
func EvaluateExactTrajectory(par quote.Params, truthV int, lt *binom.LogFactTable, sc *Scratch) TrajectoryResult {
	var res TrajectoryResult
	probBuy := par.BL
	if truthV == 1 {
		probBuy = par.BH
	}

	res.TLearn = MaxTrades + 1 // 301 if not reached by t=300
	var snapIdx int
	prevMean := par.P0

	for t := 0; t <= MaxTrades; t++ {
		wSum := lt.FillWeights(t, probBuy, sc.Weights)
		if e := math.Abs(wSum - 1.0); e > res.MaxProbConsErr {
			res.MaxProbConsErr = e
		}

		var eAsk, eBid, eSpread, ePost float64
		for nb := 0; nb <= t; nb++ {
			w := sc.Weights[nb]
			if w == 0.0 {
				continue
			}
			p := quote.Posterior(par, nb, t-nb)
			if p < 0.0 && -p > res.MaxPostOutOfRange {
				res.MaxPostOutOfRange = -p
			} else if p > 1.0 && p-1.0 > res.MaxPostOutOfRange {
				res.MaxPostOutOfRange = p - 1.0
			}
			ask, bid, spr := quote.Quotes(par, p)
			if math.IsNaN(ask) || math.IsNaN(bid) || math.IsNaN(p) || math.IsInf(spr, 0) {
				res.HasNaNInf = true
			}
			if ask < p-1e-12 || p < bid-1e-12 {
				res.OrderViol++
			}
			eAsk += w * ask
			eBid += w * bid
			eSpread += w * spr
			ePost += w * p
		}

		res.AllPostMeans[t] = ePost
		res.AllSpreads[t] = eSpread
		if eAsk < ePost-1e-12 || ePost < eBid-1e-12 || (par.Mu > 0 && eSpread <= 0) {
			res.OrderViol++
		}

		if t > 0 && par.Mu > 0 {
			if truthV == 1 && ePost < prevMean-1e-12 {
				res.MonoLearnViol++
			}
			if truthV == 0 && ePost > prevMean+1e-12 {
				res.MonoLearnViol++
			}
		}
		prevMean = ePost

		if res.TLearn > MaxTrades {
			if truthV == 1 && ePost >= 0.99 {
				res.TLearn = t
			} else if truthV == 0 && ePost <= 0.01 {
				res.TLearn = t
			}
		}

		if t == 0 {
			res.Ask0 = eAsk
			res.Bid0 = eBid
			res.Spread0 = eSpread
		}
		if t == MaxTrades {
			res.Ask300 = eAsk
			res.Bid300 = eBid
			res.Spread300 = eSpread
			res.PostMean300 = ePost
		}
		if snapIdx < len(SampleSteps) && t == SampleSteps[snapIdx] {
			res.Snapshots[snapIdx] = StepSnapshot{
				T:        t,
				Ask:      eAsk,
				Bid:      eBid,
				Spread:   eSpread,
				PostMean: ePost,
			}
			snapIdx++
		}
	}

	if res.Spread0 > 0 {
		res.SpreadRatio = res.Spread300 / res.Spread0
	} else {
		res.SpreadRatio = 1.0
	}
	return res
}
