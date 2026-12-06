package tariff

import "math"

// PolicyConfig holds the active levers for one of POL_0..POL_8.
type PolicyConfig struct {
	PolicyID          uint8
	ShiftBatchToCheap bool
	RaiseSetpoint     bool
	MigrateHotHall    bool
	ThermalPreCool    bool
	BackupPeakShave   bool
	PredictiveHorizon bool
	HeatReuseLoop     bool
	IsPlacebo         bool
}

// ConfigForPolicy returns the PolicyConfig for policy ID 0..8.
func ConfigForPolicy(pol uint8) PolicyConfig {
	switch pol {
	case 1:
		return PolicyConfig{PolicyID: 1, ShiftBatchToCheap: true}
	case 2:
		return PolicyConfig{PolicyID: 2, RaiseSetpoint: true}
	case 3:
		return PolicyConfig{PolicyID: 3, MigrateHotHall: true}
	case 4:
		return PolicyConfig{PolicyID: 4, ThermalPreCool: true}
	case 5:
		return PolicyConfig{PolicyID: 5, BackupPeakShave: true}
	case 6:
		return PolicyConfig{PolicyID: 6, PredictiveHorizon: true}
	case 7:
		return PolicyConfig{PolicyID: 7, HeatReuseLoop: true}
	case 8:
		return PolicyConfig{PolicyID: 8, ShiftBatchToCheap: true, ThermalPreCool: true}
	default:
		return PolicyConfig{PolicyID: 0}
	}
}

// TickTariff computes the synthetic credit-unit price per energy unit at tick and cluster.
func TickTariff(regime uint8, disruption uint8, tick int, cluster int) int64 {
	phase := (tick + cluster*17) % 210
	var base int64
	switch regime {
	case 0: // TARIFF_0_Flat
		base = 10
	case 1: // TARIFF_1_TwoTier
		if phase >= 70 && phase < 160 {
			base = 16
		} else {
			base = 7
		}
	case 2: // TARIFF_2_ThreeTier
		if phase >= 90 && phase < 150 {
			base = 19
		} else if phase >= 45 && phase < 180 {
			base = 11
		} else {
			base = 6
		}
	case 3: // TARIFF_3_ShortSpike
		base = 9
		if (phase >= 80 && phase < 105) || (phase >= 165 && phase < 180) {
			base = 28
		}
	case 4: // TARIFF_4_ClusterFluct
		wave := math.Sin(2.0 * math.Pi * float64(phase) / 210.0)
		base = 11 + int64(math.Round(6.0*wave))
		if base < 5 {
			base = 5
		}
	default:
		base = 10
	}

	// D3_TariffSpike or D9_CompoundHeatTariffOutage during cycle 2 (ticks 210..419)
	if (disruption == 3 || disruption == 9) && tick >= 210 && tick < 420 {
		base = (base*21 + 5) / 10
	}
	return base
}

// IsCheapWindow reports whether tick is in a low-tariff window for cluster.
func IsCheapWindow(regime uint8, disruption uint8, tick int, cluster int) bool {
	p := TickTariff(regime, disruption, tick, cluster)
	return p <= 10
}
