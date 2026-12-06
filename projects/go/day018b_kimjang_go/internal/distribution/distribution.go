package distribution

import (
	"math"

	"github.com/Orls967/100QB/go/day018b_kimjang_go/internal/registry"
	"github.com/Orls967/100QB/go/day018b_kimjang_go/internal/rng"
	"github.com/Orls967/100QB/go/day018b_kimjang_go/internal/stock"
)

// NeedRegime enumerates NEED_0..NEED_8.
type NeedRegime int

const (
	NeedLowStable NeedRegime = iota
	NeedHighStable
	NeedSchoolWeekdays
	NeedHolidaySurge
	NeedRightTailSpike
	NeedSchoolDominant
	NeedPantryDominant
	NeedDelayedPulse
	NeedClusterCorrelated
	NumNeedRegimes = 9
)

// OperationRule enumerates RULE_0..RULE_5.
type OperationRule int

const (
	RuleFreshnessFirst OperationRule = iota
	RuleNeedFirst
	RuleCostFirst
	RuleEquityFirst
	RuleSpoilageMinimizing
	RuleAdaptiveCalendar
	NumRules = 6
)

// MealDemandState tracks independent Meal Demand Ledger for one ecosystem.
type MealDemandState struct {
	EcoID         int
	WaitingDemand int
	InitWaiting   int
	ArrivedDemand int
	ServedMeals   int
	UnmetMeals    int
}

// DistributionStats accumulates logistics, waiting time, equity, and transit spoilage.
type DistributionStats struct {
	LogisticsSpendCredit int64
	TotalWaitTicks       int64
	DispatchCount        int
	TransitSpoilage      int
	RedistributionCount  int
}

// GenerateMealNeed generates synthetic meal demand at tick for ecosystem ecoID under NeedRegime & Policy.
func GenerateMealNeed(
	g *rng.Xoshiro256pp,
	ecoID int,
	cluster int,
	tick int,
	need NeedRegime,
	disruption stock.DisruptionProfile,
	pol stock.PolicyID,
) int {
	cycleTick := tick % 210
	dayOfWeek := tick % 7
	lambda := 5.0

	switch need {
	case NeedLowStable:
		lambda = 3.6
	case NeedHighStable:
		lambda = 8.4
	case NeedSchoolWeekdays:
		if dayOfWeek < 5 {
			lambda = 7.8
		} else {
			lambda = 2.6
		}
	case NeedHolidaySurge:
		if cycleTick >= 150 && cycleTick < 195 {
			lambda = 10.8
		} else {
			lambda = 4.6
		}
	case NeedRightTailSpike:
		lambda = 4.8
		if cycleTick%45 < 9 {
			lambda = 11.2
		}
	case NeedSchoolDominant:
		if ecoID == 0 || ecoID == 15 {
			lambda = 9.8
		} else {
			lambda = 3.8
		}
	case NeedPantryDominant:
		if ecoID == 3 || ecoID == 22 {
			lambda = 9.6
		} else {
			lambda = 3.9
		}
	case NeedDelayedPulse:
		if cycleTick >= 90 && cycleTick < 135 {
			lambda = 9.2
		} else {
			lambda = 3.5
		}
	case NeedClusterCorrelated:
		if cluster == 0 || cluster == 1 {
			lambda = 8.0 + 2.0*math.Sin(float64(cycleTick)*0.05)
		} else {
			lambda = 4.0
		}
	}

	if disruption == stock.D3DemandSurge && tick >= 100 && tick < 150 {
		lambda *= 1.65
	}
	if disruption == stock.D9CompoundColdChainSurgeDrought && tick >= 300 && tick < 340 {
		lambda *= 1.55
	}

	// POL_4: Weekend and holiday packs boost weekend/holiday serving, draining school-day stock earlier
	if pol == stock.POL4WeekendHolidayPacks && (dayOfWeek >= 5 || (cycleTick >= 150 && cycleTick < 195)) {
		lambda *= 1.25
	}
	// POL_7: Community fridges expand local access
	if pol == stock.POL7CommunityFridges && (ecoID == 22 || ecoID == 3) {
		lambda *= 1.15
	}

	return g.NextPoisson(lambda)
}

// DispatchPriority computes distinct rule priority scores for RULE_0..RULE_5.
func DispatchPriority(
	rule OperationRule,
	src *stock.EcoStockState,
	dst *stock.EcoStockState,
	dstNeed int,
	dist float64,
	calendarOpen bool,
) float64 {
	nearExpiry := float64(src.Buckets[2] + src.Buckets[3])
	needRatio := float64(dstNeed) / float64(dst.StockCapacity+1)
	equityDeficit := math.Max(0.0, 0.5-float64(dst.TotalAvailable())/float64(dst.StockCapacity+1))

	switch rule {
	case RuleFreshnessFirst:
		return nearExpiry*1.8 + float64(dstNeed)*0.4
	case RuleNeedFirst:
		return float64(dstNeed) * (1.0 + needRatio)
	case RuleCostFirst:
		return float64(dstNeed) / (1.0 + dist*1.2)
	case RuleEquityFirst:
		return equityDeficit*25.0 + float64(dstNeed)*0.5
	case RuleSpoilageMinimizing:
		return nearExpiry*2.4 - dist*0.5
	case RuleAdaptiveCalendar:
		calMult := 0.65
		if calendarOpen {
			calMult = 1.45
		}
		return float64(dstNeed)*calMult + nearExpiry*0.7
	default:
		return float64(dstNeed)
	}
}

// ScheduleFoodDistribution schedules van/volunteer deliveries from FoodBanks/ColdStorageRooms
// to SchoolKitchens/Pantries according to calendar windows, fleet/volunteer capacity, and rules.
// Implements SIM-14 core mechanism ScheduleFoodDistribution.
func ScheduleFoodDistribution(
	tick int,
	reg *registry.Registry,
	stocks []stock.EcoStockState,
	demands []MealDemandState,
	capLvl stock.CapacityLevel,
	rule OperationRule,
	disruption stock.DisruptionProfile,
	pol stock.PolicyID,
	dStats *DistributionStats,
) {
	// Distribution calendar window: active every 2 ticks, or every 4 ticks under POL_5 (route consolidation)
	period := 2
	if pol == stock.POL5RouteConsolidation {
		period = 4
	}
	calendarOpen := (tick % period) == 0

	// POL_1 early redistribution runs even off-window for near-expiry stock
	earlyRedist := (pol == stock.POL1FEFORotation || pol == stock.POL8ComboRotationCold) && (tick%3 == 0)

	if !calendarOpen && !earlyRedist {
		// Unserved waiting demand waits 1 tick when route is consolidated
		for i := range demands {
			if demands[i].WaitingDemand > 0 {
				dStats.TotalWaitTicks += int64(demands[i].WaitingDemand)
			}
		}
		return
	}

	// Available vans & volunteer crew limit
	maxDeliveries := 4 + int(capLvl)*2
	vanCap := 10 + int(capLvl)*4
	if disruption == stock.D5TransportDisruption && tick >= 200 && tick < 240 {
		maxDeliveries = 1
		vanCap = 6
	}
	if disruption == stock.D6VolunteerShortage && tick >= 210 && tick < 420 {
		if maxDeliveries > 2 {
			maxDeliveries -= 2
		}
	}
	if pol == stock.POL5RouteConsolidation {
		// Consolidated routes carry larger batches less frequently -> lower logistics cost, higher wait
		vanCap = int(float64(vanCap) * 1.45)
	}

	fefo := pol == stock.POL1FEFORotation || pol == stock.POL8ComboRotationCold

	for d := 0; d < maxDeliveries; d++ {
		bestSrc := -1
		bestSurplus := 4
		for i := range stocks {
			cat := reg.Ecosystems[i].Category
			if cat == registry.CatHubStorage || cat == registry.CatDonorSource || earlyRedist {
				avail := stocks[i].TotalAvailable()
				if avail > bestSurplus && avail > 8 {
					bestSurplus = avail
					bestSrc = i
				}
			}
		}
		if bestSrc < 0 {
			break
		}

		bestDst := -1
		bestScore := 0.5
		for j := range stocks {
			if j == bestSrc {
				continue
			}
			if reg.Ecosystems[j].Category != registry.CatRecipient && !earlyRedist {
				continue
			}
			if stocks[j].TotalAvailable() >= stocks[j].StockCapacity-2 {
				continue
			}
			dist := float64(1 + ((bestSrc - j + 30) % 5))
			sc := DispatchPriority(rule, &stocks[bestSrc], &stocks[j], demands[j].WaitingDemand, dist, calendarOpen)
			if sc > bestScore {
				bestScore = sc
				bestDst = j
			}
		}
		if bestDst < 0 {
			break
		}

		move := vanCap
		if move > bestSurplus/2 {
			move = bestSurplus / 2
		}
		space := stocks[bestDst].StockCapacity - stocks[bestDst].TotalAvailable()
		if move > space {
			move = space
		}
		if move <= 0 {
			continue
		}

		moved := stocks[bestSrc].Consume(move, fefo)
		if moved <= 0 {
			continue
		}
		stocks[bestSrc].InternalOut += moved
		stocks[bestDst].AddStock(moved, 1)
		stocks[bestDst].InternalIn += moved

		distUnits := 2 + ((bestSrc - bestDst + 30) % 5)
		costPerTrip := int64(distUnits * 3)
		waitTicks := int64(1)
		if pol == stock.POL5RouteConsolidation {
			// Consolidation reduces logistics cost per unit, increases wait ticks
			costPerTrip = int64(distUnits * 2)
			waitTicks = 3
		}
		dStats.LogisticsSpendCredit += costPerTrip
		dStats.TotalWaitTicks += waitTicks * int64(moved)
		dStats.DispatchCount++
		if earlyRedist {
			dStats.RedistributionCount++
		}
	}
}

// ServeMeals fulfills waiting meal demand at each ecosystem from available stock.
func ServeMeals(
	stocks []stock.EcoStockState,
	demands []MealDemandState,
	pol stock.PolicyID,
) {
	fefo := pol == stock.POL1FEFORotation || pol == stock.POL8ComboRotationCold
	for i := range stocks {
		need := demands[i].WaitingDemand
		if need > 0 {
			served := stocks[i].Consume(need, fefo)
			stocks[i].DistributedFood += served
			demands[i].ServedMeals += served
			unmet := need - served
			demands[i].WaitingDemand = 0
			demands[i].UnmetMeals += unmet
		}
	}
}

// MealDemandLedgerResidual returns init + arrived - (served + unmet + final_waiting). Must be 0.
func (m *MealDemandState) MealDemandLedgerResidual() int {
	lhs := m.InitWaiting + m.ArrivedDemand
	rhs := m.ServedMeals + m.UnmetMeals + m.WaitingDemand
	return lhs - rhs
}
