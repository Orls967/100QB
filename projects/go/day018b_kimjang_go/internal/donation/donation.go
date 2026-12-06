package donation

import (
	"math"

	"github.com/Orls967/100QB/go/day018b_kimjang_go/internal/distribution"
	"github.com/Orls967/100QB/go/day018b_kimjang_go/internal/registry"
	"github.com/Orls967/100QB/go/day018b_kimjang_go/internal/rng"
	"github.com/Orls967/100QB/go/day018b_kimjang_go/internal/stock"
)

// DonationRegime enumerates DON_0..DON_4.
type DonationRegime int

const (
	DonLowSteady DonationRegime = iota
	DonModerateVar
	DonZeroInflatedGlut
	DonSeasonal
	DonClusterCorrelated
	NumDonationRegimes = 5
)

// DonationStats accumulates donation matching outcomes.
type DonationStats struct {
	TotalOfferedUnits int
	MatchedUnits      int
	LostOfferUnits    int
	CashDonatedCredit int64
}

// MatchDonationsToNeed generates irregular donations/market surplus under DON_0..DON_4
// and matches them to ecosystem storage and need. Unmatched or delayed offers are lost.
// Implements SIM-14 core mechanism MatchDonationsToNeed.
func MatchDonationsToNeed(
	g *rng.Xoshiro256pp,
	tick int,
	reg *registry.Registry,
	stocks []stock.EcoStockState,
	demands []distribution.MealDemandState,
	donRegime DonationRegime,
	disruption stock.DisruptionProfile,
	pol stock.PolicyID,
	dStats *DonationStats,
) {
	cycleTick := tick % 210
	for e := 0; e < registry.NumEcosystems; e++ {
		cat := reg.Ecosystems[e].Category
		if cat != registry.CatDonorSource && cat != registry.CatHubStorage {
			continue
		}

		// 1. Sample irregular donation arrival count + LogNormal mass scaling
		var rawCount int
		switch donRegime {
		case DonLowSteady:
			rawCount = g.NextPoisson(3.0)
		case DonModerateVar:
			rawCount = g.NextPoisson(5.5)
		case DonZeroInflatedGlut:
			rawCount = g.NextZeroInflatedPoisson(0.65, 13.5)
		case DonSeasonal:
			lam := 4.5 + 3.2*math.Sin(float64(cycleTick)*2.0*math.Pi/210.0)
			if lam < 1.0 {
				lam = 1.0
			}
			rawCount = g.NextPoisson(lam)
		case DonClusterCorrelated:
			phase := (tick/35 + reg.Ecosystems[e].ClusterID) % 2
			if phase == 0 {
				rawCount = g.NextPoisson(7.2)
			} else {
				rawCount = g.NextPoisson(2.4)
			}
		}

		massFactor := g.NextLogNormal(0.15, 0.30)
		offered := int(float64(rawCount) * massFactor)

		// Disruptions on supply
		if disruption == stock.D2DonationDrought && tick >= 210 && tick < 420 {
			offered = int(float64(offered) * 0.35)
		}
		if disruption == stock.D9CompoundColdChainSurgeDrought && tick >= 300 && tick < 340 {
			offered = int(float64(offered) * 0.40)
		}
		if disruption == stock.D4SurplusGlut && tick >= 120 && tick < 150 {
			offered = int(float64(offered) * 2.8)
		}
		if offered <= 0 {
			continue
		}

		// Categorical food type: 0=produce, 1=dairy, 2=protein, 3=dry
		foodType := g.NextCategorical([]float64{0.35, 0.25, 0.20, 0.20})
		tier := 0
		if foodType == 0 {
			tier = 1 // produce is slightly more perishable
		}

		dStats.TotalOfferedUnits += offered

		// 2. Match against need & storage space
		// POL_3 increases match quality, but slows intake screening so more offers expire/are lost
		intakeAcceptFrac := 0.88
		matchQuality := 0.72
		if pol == stock.POL3DonationMatching {
			intakeAcceptFrac = 0.68 // slower screening loses more offers
			matchQuality = 0.94     // much higher match accuracy on accepted offers
		}

		accepted := int(float64(offered) * intakeAcceptFrac)
		space := stocks[e].StockCapacity - stocks[e].TotalAvailable()
		if space < 0 {
			space = 0
		}
		if accepted > space {
			accepted = space
		}
		lostOffer := offered - accepted
		dStats.LostOfferUnits += lostOffer

		if accepted > 0 {
			stocks[e].AddStock(accepted, tier)
			stocks[e].DonatedFood += accepted
			matched := int(float64(accepted)*matchQuality + 0.5)
			if matched > accepted {
				matched = accepted
			}
			dStats.MatchedUnits += matched
			// Cash donation credit proportional to matched intake at CashDonationFunds (23)
			if e == 23 {
				dStats.CashDonatedCredit += int64(accepted * 4)
			} else {
				dStats.CashDonatedCredit += int64(accepted)
			}
		}
		_ = demands
	}
}
