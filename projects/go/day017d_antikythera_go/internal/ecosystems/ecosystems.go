package ecosystems

import (
	"math"

	"github.com/Orls967/100QB/go/day017d_antikythera_go/internal/registry"
)

// EcosystemTelemetry holds detailed synthetic telemetry for one of the 30 ecosystems.
type EcosystemTelemetry struct {
	EcosystemID     int
	Name            string
	Layer           uint8
	ActiveEntities  int
	MeanComputeCap  float64
	MeanCoolingCap  float64
	MeanEfficiency  float64
	ThermalLoadIdx  float64
	PowerMarginIdx  float64
	QueuePressure   float64
	LinkSaturation  float64
	SlaCompliance   float64
	CompositeScore  float64
}

// EvaluateAllEcosystems computes per-ecosystem telemetry across all 30 locked ecosystems.
func EvaluateAllEcosystems(
	reg *registry.Registry,
	clusterTemp [registry.NumClusters]float64,
	clusterLoad [registry.NumClusters]float64,
	backupReserve int64,
	migUtil float64,
	slaViol float64,
) [registry.NumEcosystems]EcosystemTelemetry {
	var out [registry.NumEcosystems]EcosystemTelemetry
	backupRatio := float64(backupReserve) / 6500.0
	if backupRatio > 1.0 {
		backupRatio = 1.0
	}

	for e := 0; e < registry.NumEcosystems; e++ {
		spec := reg.Ecosystems[e]
		start := e * registry.EntitiesPerEco
		var sumComp, sumCool, sumEff, sumTemp, sumLoad float64
		for k := 0; k < registry.EntitiesPerEco; k++ {
			ent := reg.Entities[start+k]
			sumComp += ent.ComputeCap
			sumCool += ent.CoolingCap
			sumEff += ent.Efficiency
			sumTemp += clusterTemp[ent.ClusterID]
			sumLoad += clusterLoad[ent.ClusterID]
		}
		n := float64(registry.EntitiesPerEco)
		meanComp := sumComp / n
		meanCool := sumCool / n
		meanEff := sumEff / n
		meanTemp := sumTemp / n
		meanLoad := sumLoad / n

		var thermalIdx, powerIdx, queuePress, linkSat float64
		switch spec.Layer {
		case 0: // Compute layer: HyperscaleHalls, EdgeRooms, RackRows, BatchQueues, LatencySensitiveServices, StorageArrays
			thermalIdx = meanTemp / 85.0
			powerIdx = backupRatio * meanEff
			queuePress = math.Min(1.0, meanLoad/180.0)
			linkSat = migUtil * 0.9
		case 1: // Cooling layer: ColdAisles, ChillerPlants, CoolingTowers, ImmersionTanks, AirHandlers, HotAisleContainments, ThermalStorageTanks, WaterSupplyLines, HeatReuseLoops
			thermalIdx = math.Max(0.0, (meanTemp-30.0)/60.0)
			powerIdx = (meanCool / 80.0) * meanEff
			queuePress = meanLoad / 260.0
			linkSat = migUtil * 0.4
		case 2: // Power layer: BackupPower, PowerDistributionUnits, UPSBanks, GridInterconnects
			thermalIdx = meanTemp / 100.0
			powerIdx = backupRatio * (0.7 + 0.3*meanEff)
			queuePress = meanLoad / 300.0
			linkSat = migUtil * 0.2
		case 3: // Network/Migration layer: MigrationLinks, NetworkSpines
			thermalIdx = meanTemp / 95.0
			powerIdx = meanEff * 0.95
			queuePress = meanLoad / 220.0
			linkSat = math.Min(1.0, migUtil*1.25)
		default: // Control/Governance layer: TariffDesks, WorkloadSchedulers, MaintenanceCrews, TemperatureSensors, EnergyAuditors, CapacityPlanners, FirmwareRollouts, ColocationTenants, IncidentDesks
			thermalIdx = meanTemp / 90.0
			powerIdx = 0.5*backupRatio + 0.5*meanEff
			queuePress = meanLoad / 240.0
			linkSat = migUtil * 0.6
		}

		slaComp := math.Max(0.0, 1.0-slaViol)
		compScore := (meanComp*0.35 + meanCool*0.25)*meanEff + slaComp*25.0 - thermalIdx*10.0 - queuePress*8.0 + powerIdx*12.0 - linkSat*4.0

		out[e] = EcosystemTelemetry{
			EcosystemID:    e,
			Name:           spec.Name,
			Layer:          spec.Layer,
			ActiveEntities: registry.EntitiesPerEco,
			MeanComputeCap: meanComp,
			MeanCoolingCap: meanCool,
			MeanEfficiency: meanEff,
			ThermalLoadIdx: thermalIdx,
			PowerMarginIdx: powerIdx,
			QueuePressure:  queuePress,
			LinkSaturation: linkSat,
			SlaCompliance:  slaComp,
			CompositeScore: compScore,
		}
	}
	return out
}

// ComputeEcosystemDiversity returns the number of ecosystems with pairwise distinct composite scores.
func ComputeEcosystemDiversity(tel [registry.NumEcosystems]EcosystemTelemetry) int {
	distinct := 0
	for i := 0; i < registry.NumEcosystems; i++ {
		ok := true
		for j := 0; j < i; j++ {
			if math.Abs(tel[i].CompositeScore-tel[j].CompositeScore) < 0.02 {
				ok = false
				break
			}
		}
		if ok {
			distinct++
		}
	}
	return distinct
}
