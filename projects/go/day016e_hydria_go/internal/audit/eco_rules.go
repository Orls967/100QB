package audit

import (
	"fmt"
	"math"

	"github.com/Orls967/100QB/go/day016e_hydria_go/internal/registry"
	"github.com/Orls967/100QB/go/day016e_hydria_go/internal/scenarios"
)

// EcoDomainProfile captures per-ecosystem synthetic operating rules and capacity ratios.
type EcoDomainProfile struct {
	EcoID           uint8
	Name            string
	TidalShare      float64
	CableToConvRat  float64
	BufferHours     float64
	CorrRiskIndex   float64
	DistinctRoles   int
	EntityCount     int
	Valid           bool
}

// BuildEcoDomainProfiles computes and validates domain profiles for all 30 ecosystems.
func BuildEcoDomainProfiles(reg *registry.Registry) ([]EcoDomainProfile, bool) {
	profiles := make([]EcoDomainProfile, registry.NumEcosystems)
	allOK := true

	for e := 0; e < registry.NumEcosystems; e++ {
		eco := reg.Ecosystems[e]
		roleSet := make(map[uint16]struct{}, registry.EntitiesPerEco)
		entCnt := 0
		for i := 0; i < registry.NumEntities; i++ {
			if int(reg.Entities[i].EcoID) == e {
				entCnt++
				roleSet[reg.Entities[i].RoleID] = struct{}{}
			}
		}
		totW := eco.TidalWeight + eco.WaveWeight
		tidalShare := eco.TidalWeight / math.Max(1e-9, totW)
		cabRat := float64(eco.CableCap) / math.Max(1.0, float64(eco.ConverterCap))
		bufHrs := float64(eco.BufferCap) / math.Max(1.0, float64(eco.CableCap))
		corrIdx := eco.CorrosionRate * (1.0 + eco.LossRate)

		valid := entCnt == registry.EntitiesPerEco && len(roleSet) >= 10 &&
			tidalShare > 0 && tidalShare < 1.0 && cabRat > 0 && bufHrs > 0
		if !valid {
			allOK = false
		}
		profiles[e] = EcoDomainProfile{
			EcoID:          eco.ID,
			Name:           eco.Name,
			TidalShare:     tidalShare,
			CableToConvRat: cabRat,
			BufferHours:    bufHrs,
			CorrRiskIndex:  corrIdx,
			DistinctRoles:  len(roleSet),
			EntityCount:    entCnt,
			Valid:          valid,
		}
	}
	return profiles, allOK
}

// VerifyEcosystemBenchmarksDistinctness ensures at least 20/30 ecosystem benchmarks differ substantively.
func VerifyEcosystemBenchmarksDistinctness(benches [registry.NumEcosystems]scenarios.EcoBenchmark) (int, bool) {
	seen := make(map[string]struct{}, registry.NumEcosystems)
	for _, b := range benches {
		key := fmt.Sprintf("%d_%.4f_%.3f", b.ExportedEnergy, b.MeanAvail, b.FinalCorrosion)
		seen[key] = struct{}{}
	}
	n := len(seen)
	return n, n >= 20
}
