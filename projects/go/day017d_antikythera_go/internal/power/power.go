package power

import (
	"math"

	"github.com/Orls967/100QB/go/day017d_antikythera_go/internal/tariff"
)

const ReserveFloor = int64(400)

// PowerResult holds one tick of SettleEnergyCostByTariff.
type PowerResult struct {
	ComputeCostCredit int64
	CoolingCostCredit int64
	BackupCostCredit  int64
	BackupDrawnUnit   int64
}

// SettleEnergyCostByTariff settles compute, cooling, and backup energy costs in discrete credit-units.
func SettleEnergyCostByTariff(
	tick int,
	tariffRegime uint8,
	disruption uint8,
	pol tariff.PolicyConfig,
	completedJobs int64,
	coolingEnergy float64,
	backupReserve *int64,
	energyBudget *int64,
) PowerResult {
	var res PowerResult
	avgTariff := tariff.TickTariff(tariffRegime, disruption, tick, 0)

	// Raw energy units
	computeEnergyUnits := (completedJobs + 4) / 5
	coolingEnergyUnits := int64(math.Round(coolingEnergy / 4.0))

	// Backup draw under D5_GridOutageBackupDraw or POL_5_BackupPeakShaving
	backupNeed := int64(0)
	if disruption == 5 && tick >= 300 && tick < 330 {
		backupNeed = (computeEnergyUnits + coolingEnergyUnits) / 2
	} else if pol.BackupPeakShave && avgTariff >= 14 {
		backupNeed = (computeEnergyUnits + coolingEnergyUnits) * 35 / 100
	}

	availBackup := *backupReserve - ReserveFloor
	if availBackup < 0 {
		availBackup = 0
	}
	if backupNeed > availBackup {
		backupNeed = availBackup
	}
	*backupReserve -= backupNeed
	res.BackupDrawnUnit = backupNeed

	// Grid energy offset by backup draw
	gridCompute := computeEnergyUnits - backupNeed/2
	if gridCompute < 0 {
		gridCompute = 0
	}
	gridCooling := coolingEnergyUnits - (backupNeed - backupNeed/2)
	if gridCooling < 0 {
		gridCooling = 0
	}

	res.ComputeCostCredit = gridCompute * avgTariff
	res.CoolingCostCredit = gridCooling * avgTariff
	res.BackupCostCredit = backupNeed * 4 // lower marginal credit cost than peak grid tariff

	totalCost := res.ComputeCostCredit + res.CoolingCostCredit + res.BackupCostCredit
	*energyBudget -= totalCost

	return res
}
