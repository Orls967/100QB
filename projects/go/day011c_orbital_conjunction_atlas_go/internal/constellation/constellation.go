package constellation

import (
	"fmt"
	"strings"

	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/config"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/registry"
)

// ShellTopology summarizes synthetic orbital shell spacing and congestion
// for one of the 12 orbital ecosystems.
type ShellTopology struct {
	EcoID           int
	EcoCode         string
	SpacecraftCount int
	MeanAltKm       int64
	MeanIncDegFp    int64
	MeanFuelCapFp   int64
	MeanUncertFp    int64
	CongestionIndex int64
	PhaseSpacingDeg int64
}

// AnalyzeShellTopologies computes synthetic shell spacing and congestion
// metrics from the 432-entity canonical registry.
func AnalyzeShellTopologies(reg *registry.Registry) []ShellTopology {
	out := make([]ShellTopology, config.NumEcosystems)
	var sumAlt, sumInc, sumFuel, sumUncert [config.NumEcosystems]int64
	var cnt [config.NumEcosystems]int64

	for i := 0; i < config.NumEntities; i++ {
		es := &reg.Entities[i]
		e := es.EcosystemID
		if e < 0 || e >= config.NumEcosystems {
			continue
		}
		cnt[e]++
		sumAlt[e] += es.AltKm
		sumInc[e] += es.IncDegFp
		sumFuel[e] += es.FuelCapFp
		sumUncert[e] += es.UncertFp
	}

	for e := 0; e < config.NumEcosystems; e++ {
		c := cnt[e]
		if c == 0 {
			c = 1
		}
		meanAlt := sumAlt[e] / c
		meanInc := sumInc[e] / c
		meanFuel := sumFuel[e] / c
		meanUnc := sumUncert[e] / c
		spacing := int64(360*config.FpScale) / c
		cong := (config.Ecosystems[e].BaseDensityFp * meanUnc) / config.FpScale
		out[e] = ShellTopology{
			EcoID:           e,
			EcoCode:         config.Ecosystems[e].Code,
			SpacecraftCount: int(cnt[e]),
			MeanAltKm:       meanAlt,
			MeanIncDegFp:    meanInc,
			MeanFuelCapFp:   meanFuel,
			MeanUncertFp:    meanUnc,
			CongestionIndex: cong,
			PhaseSpacingDeg: spacing,
		}
	}
	return out
}

// FormatShellTopologiesCSV exports all 12 shell topologies as CSV.
func FormatShellTopologiesCSV(items []ShellTopology) string {
	var sb strings.Builder
	sb.WriteString("eco_id,eco_code,spacecraft_count,mean_alt_km,mean_inc_deg_fp,mean_fuel_cap_fp,mean_uncert_fp,congestion_index_fp,phase_spacing_deg_fp\n")
	for _, it := range items {
		sb.WriteString(fmt.Sprintf("%d,%s,%d,%d,%d,%d,%d,%d,%d\n",
			it.EcoID, it.EcoCode, it.SpacecraftCount, it.MeanAltKm,
			it.MeanIncDegFp, it.MeanFuelCapFp, it.MeanUncertFp,
			it.CongestionIndex, it.PhaseSpacingDeg))
	}
	return sb.String()
}
