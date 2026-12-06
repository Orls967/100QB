package stock

import (
	"github.com/Orls967/100QB/go/day018b_kimjang_go/internal/rng"
)

// CapacityLevel enumerates CAP_0..CAP_3 for cold storage, fleet, and volunteer capacity.
type CapacityLevel int

const (
	CapTight CapacityLevel = iota
	CapBaseline
	CapExpanded
	CapAbundant
	NumCapacityLevels = 4
)

// DisruptionProfile enumerates D0..D9.
type DisruptionProfile int

const (
	D0Nominal DisruptionProfile = iota
	D1ColdChainFailure
	D2DonationDrought
	D3DemandSurge
	D4SurplusGlut
	D5TransportDisruption
	D6VolunteerShortage
	D7SupplierRecall
	D8ForecastMiss
	D9CompoundColdChainSurgeDrought
	NumDisruptions = 10
)

// PolicyID enumerates POL_0..POL_8.
type PolicyID int

const (
	POL0Control PolicyID = iota
	POL1FEFORotation
	POL2ColdStorageExpand
	POL3DonationMatching
	POL4WeekendHolidayPacks
	POL5RouteConsolidation
	POL6ForecastProcurement
	POL7CommunityFridges
	POL8ComboRotationCold
	NumPolicies = 9
)

// FreshnessBuckets holds stock in 4 freshness tiers: 0=Fresh, 1=Good, 2=NearExpiry, 3=Critical.
type FreshnessBuckets [4]int

// EcoStockState tracks perishable stock, cold storage capacity, and the independent Food Stock Ledger.
type EcoStockState struct {
	EcoID           int
	ClusterID       int
	Buckets         FreshnessBuckets
	ColdCapacity    int
	StockCapacity   int
	ShelfLifeScale  float64
	HandlingCost    int64
	ColdUtilAccum   float64
	ColdFailTicks   int

	// Independent Food Stock Ledger components
	InitStock       int
	DonatedFood     int
	PurchasedFood   int
	DistributedFood int
	SpoiledFood     int
	InternalIn      int
	InternalOut     int
}

// CapacityMultiplier returns synthetic capacity multiplier for CAP_0..CAP_3.
func CapacityMultiplier(capLvl CapacityLevel) float64 {
	switch capLvl {
	case CapTight:
		return 0.76
	case CapBaseline:
		return 1.00
	case CapExpanded:
		return 1.28
	case CapAbundant:
		return 1.55
	default:
		return 1.00
	}
}

// NewEcoStockState initializes perishable stock buckets using Beta utilization and Weibull shelf-life.
func NewEcoStockState(
	g *rng.Xoshiro256pp,
	ecoID int,
	clusterID int,
	baseColdCap int,
	baseStockCap int,
	baseShelfLife float64,
	capLvl CapacityLevel,
	pol PolicyID,
) EcoStockState {
	mult := CapacityMultiplier(capLvl)
	coldCap := int(float64(baseColdCap) * mult)
	if pol == POL2ColdStorageExpand || pol == POL8ComboRotationCold {
		bonus := 1.40
		if pol == POL8ComboRotationCold {
			bonus = 1.25 // shared budget moderation
		}
		coldCap = int(float64(coldCap) * bonus)
	}
	if coldCap < 10 {
		coldCap = 10
	}
	stockCap := int(float64(baseStockCap) * mult)
	if stockCap < 16 {
		stockCap = 16
	}

	util := g.NextBeta(2.6, 2.2)
	initTotal := int(float64(stockCap) * util)
	if pol == POL2ColdStorageExpand {
		// Extra cold storage encourages higher buffer holding
		initTotal = int(float64(initTotal) * 1.15)
	}
	if initTotal > stockCap {
		initTotal = stockCap
	}
	if initTotal < 4 {
		initTotal = 4
	}

	var b FreshnessBuckets
	b[0] = initTotal / 2
	b[1] = initTotal / 4
	b[2] = initTotal / 6
	b[3] = initTotal - (b[0] + b[1] + b[2])

	shelf := g.NextWeibull(1.8, baseShelfLife)
	if shelf < 4.0 {
		shelf = 4.0
	}

	return EcoStockState{
		EcoID:          ecoID,
		ClusterID:      clusterID,
		Buckets:        b,
		ColdCapacity:   coldCap,
		StockCapacity:  stockCap,
		ShelfLifeScale: shelf,
		InitStock:      initTotal,
	}
}

// TotalAvailable returns the sum of all 4 freshness buckets.
func (s *EcoStockState) TotalAvailable() int {
	return s.Buckets[0] + s.Buckets[1] + s.Buckets[2] + s.Buckets[3]
}

// AddStock adds incoming food units into the specified freshness tier (0..3).
func (s *EcoStockState) AddStock(units int, tier int) {
	if units <= 0 {
		return
	}
	if tier < 0 {
		tier = 0
	} else if tier > 3 {
		tier = 3
	}
	s.Buckets[tier] += units
}

// ConsumeFEFO removes up to `units` starting from Critical (3) -> NearExpiry (2) -> Good (1) -> Fresh (0)
// when fefo=true, or FIFO/unrotated mix when fefo=false. Returns actual consumed units.
func (s *EcoStockState) Consume(units int, fefo bool) int {
	if units <= 0 {
		return 0
	}
	rem := units
	consumed := 0
	if fefo {
		for t := 3; t >= 0 && rem > 0; t-- {
			take := rem
			if take > s.Buckets[t] {
				take = s.Buckets[t]
			}
			s.Buckets[t] -= take
			consumed += take
			rem -= take
		}
	} else {
		// Baseline mixes from Fresh/Good first, leaving older tiers to age faster
		order := [4]int{1, 0, 2, 3}
		for _, t := range order {
			if rem <= 0 {
				break
			}
			take := rem
			if take > s.Buckets[t] {
				take = s.Buckets[t]
			}
			s.Buckets[t] -= take
			consumed += take
			rem -= take
		}
	}
	return consumed
}

// AgeAndSpoilPerishableStock advances perishable stock aging across the 4 freshness tiers
// and spoils units exceeding shelf life, accelerated by cold-chain failures and unchilled overflow.
// Implements SIM-14 core mechanism AgeAndSpoilPerishableStock.
func AgeAndSpoilPerishableStock(
	tick int,
	s *EcoStockState,
	disruption DisruptionProfile,
	pol PolicyID,
) int {
	total := s.TotalAvailable()
	if total == 0 {
		return 0
	}

	// Cold storage utilization
	coldRatio := float64(total) / float64(s.ColdCapacity)
	if coldRatio > 1.5 {
		coldRatio = 1.5
	}
	s.ColdUtilAccum += coldRatio

	// Check cold chain failure (D1 or D9 on cluster 0 or 1)
	coldFailed := false
	if disruption == D1ColdChainFailure && tick >= 180 && tick < 210 && (s.ClusterID == 0 || s.ClusterID == 1) {
		coldFailed = true
	}
	if disruption == D9CompoundColdChainSurgeDrought && tick >= 300 && tick < 330 && s.ClusterID == 0 {
		coldFailed = true
	}
	if coldFailed {
		s.ColdFailTicks++
	}

	// Base spoilage fraction per tick from shelf life and overflow outside cold storage
	spoilRate := 0.08 + (1.0 / (s.ShelfLifeScale + 2.0))
	if total > s.ColdCapacity {
		overflowFrac := float64(total-s.ColdCapacity) / float64(total)
		spoilRate += 0.14 * overflowFrac
	}
	if coldFailed {
		spoilRate *= 2.45
	}

	// Policy effects on spoilage & handling cost
	if pol == POL1FEFORotation || pol == POL8ComboRotationCold {
		// FEFO rotation cuts spoilage, but adds handling cost per rotated unit
		spoilRate *= 0.62
		if pol == POL8ComboRotationCold {
			spoilRate *= 0.92
		}
		rotated := s.Buckets[2] + s.Buckets[3]
		s.HandlingCost += int64(rotated/2 + 1)
	} else if pol == POL2ColdStorageExpand {
		spoilRate *= 0.72
	} else if pol == POL7CommunityFridges {
		// Community fridges have weaker local quality control -> higher local spoilage
		spoilRate *= 1.26
	}

	// D7_SupplierRecall removes a slice of stock as spoiled/recalled
	recalled := 0
	if disruption == D7SupplierRecall && tick >= 240 && tick < 260 && s.ClusterID == 2 && s.Buckets[1] > 0 {
		recalled = 1
		s.Buckets[1]--
	}

	// Spoil from Critical bucket (3)
	spoilCrit := int(float64(s.Buckets[3])*spoilRate + 0.35)
	if spoilCrit > s.Buckets[3] {
		spoilCrit = s.Buckets[3]
	}
	s.Buckets[3] -= spoilCrit

	// Age 2 -> 3, 1 -> 2, 0 -> 1 periodically (every 3 ticks, or every 2 ticks on cold failure)
	agePeriod := 3
	if coldFailed {
		agePeriod = 2
	}
	if tick%agePeriod == 0 {
		move23 := s.Buckets[2] / 3
		s.Buckets[2] -= move23
		s.Buckets[3] += move23

		move12 := s.Buckets[1] / 4
		s.Buckets[1] -= move12
		s.Buckets[2] += move12

		move01 := s.Buckets[0] / 5
		s.Buckets[0] -= move01
		s.Buckets[1] += move01
	}

	spoiled := spoilCrit + recalled
	s.SpoiledFood += spoiled
	return spoiled
}

// FoodStockLedgerResidual returns initial + donated + purchased + internal_in - (distributed + spoiled + internal_out + final). Must be 0.
func (s *EcoStockState) FoodStockLedgerResidual() int {
	lhs := s.InitStock + s.DonatedFood + s.PurchasedFood + s.InternalIn
	rhs := s.DistributedFood + s.SpoiledFood + s.InternalOut + s.TotalAvailable()
	return lhs - rhs
}
