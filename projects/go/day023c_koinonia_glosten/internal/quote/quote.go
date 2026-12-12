package quote

import "math"

// Params holds the Glosten-Milgrom structural parameters for one market.
type Params struct {
	Mu float64 // fraction of informed traders in [0, 1)
	P0 float64 // prior P(V = 1) in (0, 1)
	Q  float64 // uninformed buy probability in (0, 1)
	BH float64 // P(buy | V = 1) = mu + (1-mu)*q
	BL float64 // P(buy | V = 0) = (1-mu)*q
}

// NewParams constructs Params and precomputes conditional buy probabilities bH and bL.
func NewParams(mu, p0, q float64) Params {
	return Params{
		Mu: mu,
		P0: p0,
		Q:  q,
		BH: mu + (1.0-mu)*q,
		BL: (1.0 - mu) * q,
	}
}

// Posterior returns P(V = 1 | nb buys, ns sells) in log-odds space without overflow/underflow.
func Posterior(par Params, nb, ns int) float64 {
	if par.Mu == 0 {
		return par.P0
	}
	logPrior := math.Log(par.P0 / (1.0 - par.P0))
	logBuyRatio := math.Log(par.BH / par.BL)
	logSellRatio := math.Log((1.0 - par.BH) / (1.0 - par.BL))
	ell := logPrior + float64(nb)*logBuyRatio + float64(ns)*logSellRatio
	if ell >= 0 {
		return 1.0 / (1.0 + math.Exp(-ell))
	}
	e := math.Exp(ell)
	return e / (1.0 + e)
}

// Quotes computes (ask, bid, spread) from current belief p = P(V = 1) via closed-form Bayes rule:
// ask = E[V | buy], bid = E[V | sell], spread = ask - bid.
func Quotes(par Params, p float64) (ask, bid, spread float64) {
	numBuy := p * par.BH
	denBuy := numBuy + (1.0-p)*par.BL
	ask = numBuy / denBuy

	numSell := p * (1.0 - par.BH)
	denSell := numSell + (1.0-p)*(1.0-par.BL)
	bid = numSell / denSell

	spread = ask - bid
	return ask, bid, spread
}

// QuotesJointEnum computes (ask, bid, spread) independently from the explicit 2x2 joint
// probability table over (V in {0,1}, direction in {buy, sell}) for Anchor A1.
func QuotesJointEnum(par Params, p float64) (ask, bid, spread float64) {
	pV1Buy := p * par.BH
	pV0Buy := (1.0 - p) * par.BL
	pBuy := pV1Buy + pV0Buy

	pV1Sell := p * (1.0 - par.BH)
	pV0Sell := (1.0 - p) * (1.0 - par.BL)
	pSell := pV1Sell + pV0Sell

	ask = pV1Buy / pBuy
	bid = pV1Sell / pSell
	spread = ask - bid
	return ask, bid, spread
}
