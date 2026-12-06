package rebalance

import (
	"math"

	"github.com/Orls967/100QB/go/day018a_meguri_go/internal/demand"
	"github.com/Orls967/100QB/go/day018a_meguri_go/internal/docks"
)

// OperationRule enumerates RULE_0..RULE_5.
type OperationRule int

const (
	RuleDemandFirst OperationRule = iota
	RuleBalanceFirst
	RuleBatteryFirst
	RuleCostFirst
	RuleCoverageFirst
	RuleAdaptiveRoute
	NumRules = 6
)

// PendingTransfer represents an in-transit truck rebalancing batch.
type PendingTransfer struct {
	Active      bool
	DeliverTick int
	ToDock      int
	Units       int
}

// RebalanceStats records truck distance and overshoot counts.
type RebalanceStats struct {
	TruckDistanceUnit int
	OvershootCount    int
	TransfersExecuted int
}

// PriorityScore computes the dispatch priority for a dock under the selected OperationRule.
func PriorityScore(
	rule OperationRule,
	dock *docks.DockState,
	lowBatteryCount int,
	distance float64,
	slopeBias float64,
) float64 {
	target := float64(dock.Capacity) * 0.50
	deficit := target - float64(dock.Available)
	if deficit < 0 {
		deficit = 0
	}
	absImb := math.Abs(float64(dock.Available)-target) / float64(dock.Capacity)

	switch rule {
	case RuleDemandFirst:
		return deficit * (1.0 + float64(dock.Lost)/float64(dock.Capacity+1))
	case RuleBalanceFirst:
		return absImb * 20.0
	case RuleBatteryFirst:
		return float64(lowBatteryCount)*2.2 + deficit*0.45
	case RuleCostFirst:
		return deficit / (1.0 + distance)
	case RuleCoverageFirst:
		bonus := 0.0
		if dock.Available <= 2 {
			bonus = 12.0
		}
		return bonus + deficit
	case RuleAdaptiveRoute:
		return (deficit * (1.0 + 0.35*math.Abs(slopeBias))) / (1.0 + 0.45*distance)
	default:
		return deficit
	}
}

// DispatchRebalancingTrucks sends rebalancing trucks from depots/surplus docks to deficit docks
// according to stock difference, rule priority, distance, and load capacity.
// Implements SIM-14 core mechanism DispatchRebalancingTrucks.
func DispatchRebalancingTrucks(
	tick int,
	totalTicks int,
	dockList []docks.DockState,
	lowBatPerDock []int,
	pending []PendingTransfer,
	capLvl docks.CapacityLevel,
	rule OperationRule,
	disruption demand.DisruptionProfile,
	pol demand.PolicyID,
	stats *RebalanceStats,
) {
	// 1. Deliver any in-transit transfers arriving at this tick
	for idx := range pending {
		if pending[idx].Active && pending[idx].DeliverTick == tick {
			to := pending[idx].ToDock
			units := pending[idx].Units
			dockList[to].Available += units
			dockList[to].InternalIn += units
			if dockList[to].Available > dockList[to].Capacity {
				stats.OvershootCount++
			}
			pending[idx].Active = false
			stats.TransfersExecuted++
		}
	}

	// Only dispatch every 5 ticks, or every 3 ticks under proactive POL_2 / POL_8
	interval := 5
	if pol == demand.POL2ProactiveTruck || pol == demand.POL8ComboPricingProactive {
		interval = 3
	}
	if tick%interval != 0 || tick >= totalTicks-4 {
		return
	}

	// Truck fleet capacity per dispatch wave
	truckCap := 6 + int(capLvl)*3
	maxTrucks := 3 + int(capLvl)

	// D2_TruckShortage and D9_CompoundEventRainTruck cut truck availability
	if disruption == demand.D2TruckShortage && tick >= 100 && tick < 140 {
		maxTrucks = 1
		truckCap = 4
	}
	if disruption == demand.D9CompoundEventRainTruck && tick >= 300 && tick < 340 {
		maxTrucks = 1
		truckCap = 4
	}

	// POL_3 shares crew & dispatch capacity with rebalancing trucks
	if pol == demand.POL3BatterySwapVan && maxTrucks > 1 {
		maxTrucks--
	}

	// POL_2 / POL_8 proactive pre-peak dispatch boosts waves before peak
	cycleTick := tick % 210
	if (pol == demand.POL2ProactiveTruck || pol == demand.POL8ComboPricingProactive) &&
		((cycleTick >= 15 && cycleTick < 55) || (cycleTick >= 105 && cycleTick < 145)) {
		maxTrucks += 2
		if pol == demand.POL8ComboPricingProactive && maxTrucks > 4 {
			maxTrucks = 4 // shared budget ceiling
		}
	}

	// Find best surplus source dock and best deficit target dock for each truck
	for t := 0; t < maxTrucks; t++ {
		bestSrc := -1
		bestSurplus := 2 // minimum surplus above target
		for i := range dockList {
			target := int(float64(dockList[i].Capacity) * 0.50)
			surplus := dockList[i].Available - target
			if surplus > bestSurplus && dockList[i].Available > 3 {
				bestSurplus = surplus
				bestSrc = i
			}
		}
		if bestSrc < 0 {
			break
		}

		bestDst := -1
		bestScore := 0.5
		for j := range dockList {
			if j == bestSrc {
				continue
			}
			dist := float64(1 + ((bestSrc - j + 30) % 5))
			slope := float64((j%4)-(bestSrc%4)) * 0.2
			sc := PriorityScore(rule, &dockList[j], lowBatPerDock[j], dist, slope)
			if sc > bestScore {
				bestScore = sc
				bestDst = j
			}
		}
		if bestDst < 0 {
			break
		}

		// Find free pending slot
		slot := -1
		for idx := range pending {
			if !pending[idx].Active {
				slot = idx
				break
			}
		}
		if slot < 0 {
			break
		}

		move := truckCap
		if move > bestSurplus {
			move = bestSurplus
		}
		// POL_2 proactive overshoot tendency
		if pol == demand.POL2ProactiveTruck && move < dockList[bestSrc].Available-1 {
			move++
		}
		if move <= 0 {
			continue
		}

		distUnits := 2 + ((bestSrc - bestDst + 30) % 5)
		travelTicks := 1 + (distUnits / 3)
		if tick+travelTicks >= totalTicks {
			continue
		}

		dockList[bestSrc].Available -= move
		dockList[bestSrc].InternalOut += move
		pending[slot] = PendingTransfer{
			Active:      true,
			DeliverTick: tick + travelTicks,
			ToDock:      bestDst,
			Units:       move,
		}
		stats.TruckDistanceUnit += distUnits
	}
}
