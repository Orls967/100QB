package battery

import (
	"github.com/Orls967/100QB/go/day018a_meguri_go/internal/demand"
	"github.com/Orls967/100QB/go/day018a_meguri_go/internal/docks"
)

// BatteryState tracks aggregate battery charge-units and withdrawn-vehicle recovery queue.
type BatteryState struct {
	InitChargeUnit     int64
	CurrentChargeUnit  int64
	ChargedChargeUnit  int64
	RideDischargeUnit  int64
	IdleLossUnit       int64
	DepletedVehicles   int
	RecoveredVehicles  int
	RecoveryTickSum    int
	RecoveryTicks      [64]int // ring buffer sample for median recovery tick
	RecoverySampleLen  int
	WithdrawnQueue     int
}

// NewBatteryState initializes battery charge accounting for the federation.
func NewBatteryState(totalInitVehicles int) BatteryState {
	initCharge := int64(totalInitVehicles) * 75
	return BatteryState{
		InitChargeUnit:    initCharge,
		CurrentChargeUnit: initCharge,
	}
}

// ChargeAndSwapBatteries drains batteries from rides/idle loss, withdraws depleted vehicles,
// and restores vehicles via charging cabinets and battery-swap vans.
// Implements SIM-14 core mechanism ChargeAndSwapBatteries.
func ChargeAndSwapBatteries(
	tick int,
	dockList []docks.DockState,
	bat *BatteryState,
	capLvl docks.CapacityLevel,
	weather demand.WeatherRegime,
	disruption demand.DisruptionProfile,
	pol demand.PolicyID,
	rentedThisTick int,
) {
	_, batMult := demand.WeatherFactors(weather, disruption, tick, 0)

	// 1. Ride discharge proportional to rented vehicles and weather/hill policy
	drainPerRide := 4.0 * batMult
	if pol == demand.POL6HillElectricPriority {
		drainPerRide *= 1.24 // hill e-bikes drain faster
	}
	rideDrain := int64(float64(rentedThisTick)*drainPerRide + 0.5)
	if rideDrain > bat.CurrentChargeUnit {
		rideDrain = bat.CurrentChargeUnit
	}
	bat.CurrentChargeUnit -= rideDrain
	bat.RideDischargeUnit += rideDrain

	// 2. Idle loss (1 charge-unit per 30 available vehicles per tick, bounded by CurrentChargeUnit)
	totalAvail := 0
	for i := range dockList {
		totalAvail += dockList[i].Available
	}
	idleLoss := int64(totalAvail / 30)
	if idleLoss > bat.CurrentChargeUnit {
		idleLoss = bat.CurrentChargeUnit
	}
	bat.CurrentChargeUnit -= idleLoss
	bat.IdleLossUnit += idleLoss

	// 3. Withdraw depleted vehicles when average charge per vehicle drops below threshold
	if totalAvail > 0 && bat.CurrentChargeUnit < int64(totalAvail)*35 {
		// Withdraw 1 vehicle from the largest-stock dock
		bestDock := -1
		bestAvail := 2
		for i := range dockList {
			if dockList[i].Available > bestAvail {
				bestAvail = dockList[i].Available
				bestDock = i
			}
		}
		if bestDock >= 0 {
			dockList[bestDock].Available--
			dockList[bestDock].Withdrawn++
			dockList[bestDock].WithdrawnOut++
			bat.WithdrawnQueue++
			bat.DepletedVehicles++
		}
	}

	// 4. Charging cabinets & POL_3 BatterySwapVans restore vehicles and replenish charge
	cabinetCap := 8 + int(capLvl)*4
	if disruption == demand.D3ChargingOutage && tick >= 160 && tick < 200 {
		cabinetCap = cabinetCap / 2
	}
	swapBonus := 0
	if pol == demand.POL3BatterySwapVan {
		swapBonus = 6 + int(capLvl)*2
	}
	totalChargeRate := int64((cabinetCap + swapBonus) * 12)
	maxChargeCap := int64(totalAvail+bat.WithdrawnQueue+10) * 100
	if bat.CurrentChargeUnit+totalChargeRate > maxChargeCap {
		totalChargeRate = maxChargeCap - bat.CurrentChargeUnit
		if totalChargeRate < 0 {
			totalChargeRate = 0
		}
	}
	bat.CurrentChargeUnit += totalChargeRate
	bat.ChargedChargeUnit += totalChargeRate

	// Restore withdrawn vehicles up to cabinet/swap throughput
	restoreCap := 1 + int(capLvl)/2
	if pol == demand.POL3BatterySwapVan {
		restoreCap += 2
	}
	if disruption == demand.D3ChargingOutage && tick >= 160 && tick < 200 {
		restoreCap = 1
	}
	for r := 0; r < restoreCap && bat.WithdrawnQueue > 0; r++ {
		// Restore to lowest-fill dock
		bestDst := 0
		lowestFill := 2.0
		for i := range dockList {
			fill := float64(dockList[i].Available) / float64(dockList[i].Capacity)
			if fill < lowestFill && dockList[i].Available < dockList[i].Capacity {
				lowestFill = fill
				bestDst = i
			}
		}
		if dockList[bestDst].Available < dockList[bestDst].Capacity {
			dockList[bestDst].Available++
			dockList[bestDst].Restored++
			bat.WithdrawnQueue--
			bat.RecoveredVehicles++
			recTicks := 6
			if pol == demand.POL3BatterySwapVan {
				recTicks = 3
			} else if disruption == demand.D3ChargingOutage && tick >= 160 && tick < 200 {
				recTicks = 12
			}
			bat.RecoveryTickSum += recTicks
			if bat.RecoverySampleLen < len(bat.RecoveryTicks) {
				bat.RecoveryTicks[bat.RecoverySampleLen] = recTicks
				bat.RecoverySampleLen++
			}
		} else {
			break
		}
	}
}

// BatteryLedgerResidual returns init + charged - (ride_discharge + idle_loss + final_charge). Must be 0.
func (b *BatteryState) BatteryLedgerResidual() int64 {
	lhs := b.InitChargeUnit + b.ChargedChargeUnit
	rhs := b.RideDischargeUnit + b.IdleLossUnit + b.CurrentChargeUnit
	return lhs - rhs
}
