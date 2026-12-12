package profit

import "koinonia/internal/quote"

// Breakdown holds single-trade expected profit/loss per trader type and market maker.
type Breakdown struct {
	InformedGainRate   float64 // mu * E[informed gain]
	UninformedLossRate float64 // (1-mu) * E[uninformed loss]
	MarketMakerProfit  float64 // E[market maker profit] (zero in Glosten-Milgrom)
	IdentityDiff       float64 // |InformedGainRate - UninformedLossRate|
}

// SingleTradeBreakdown computes exact expected profit of informed traders, expected loss
// of uninformed traders, and expected market maker profit at belief p.
func SingleTradeBreakdown(par quote.Params, p float64) Breakdown {
	ask, bid, _ := quote.Quotes(par, p)

	// Informed trader: buys when V=1 (earns 1 - ask), sells when V=0 (earns bid).
	infCondV1 := 1.0 - ask
	infCondV0 := bid
	infRate := par.Mu * (p*infCondV1 + (1.0-p)*infCondV0)

	// Uninformed trader: buys with prob q (pays ask, gets V), sells with prob 1-q (gets bid, gives V).
	// Expected profit when V=1: q*(1 - ask) + (1-q)*(bid - 1)
	// Expected profit when V=0: q*(-ask) + (1-q)*bid
	uninfProfV1 := par.Q*(1.0-ask) + (1.0-par.Q)*(bid-1.0)
	uninfProfV0 := par.Q*(-ask) + (1.0-par.Q)*bid
	uninfLossRate := -(1.0 - par.Mu) * (p*uninfProfV1 + (1.0-p)*uninfProfV0)

	// Market maker expected profit:
	// On buy (prob p*bH + (1-p)*bL): receives ask, delivers V (expected V = ask) -> 0
	// On sell (prob p*(1-bH) + (1-p)*(1-bL)): pays bid, receives V (expected V = bid) -> 0
	mmBuy := p*par.BH*(ask-1.0) + (1.0-p)*par.BL*ask
	mmSell := p*(1.0-par.BH)*(1.0-bid) + (1.0-p)*(1.0-par.BL)*(-bid)
	mmProfit := mmBuy + mmSell

	diff := infRate - uninfLossRate
	if diff < 0 {
		diff = -diff
	}
	return Breakdown{
		InformedGainRate:   infRate,
		UninformedLossRate: uninfLossRate,
		MarketMakerProfit:  mmProfit,
		IdentityDiff:       diff,
	}
}
