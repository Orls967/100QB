package evacuation

import (
	"github.com/Orls967/100QB/go/day022b_hutong_go/internal/registry"
	"github.com/Orls967/100QB/go/day022b_hutong_go/internal/rng"
	"github.com/Orls967/100QB/go/day022b_hutong_go/internal/scenarios"
)

// ShelterAllocation summarizes capacity and overflow across clinic, school, and temple shelters.
type ShelterAllocation struct {
	SchoolCapacity int64
	TempleCapacity int64
	ClinicCapacity int64
	CongestionLoad float64
}

// EvacResult tracks the exact integer resident-unit ledger.
// Internal shelter transfers are NOT double-counted as system evacuations.
type EvacResult struct {
	ExposedResidents        int64
	EvacuatedResidents      int64
	TrappedResidents        int64
	UnharmedInPlace         int64
	InternalShelterTransfer int64
	TrappedRatio            float64
	ShelterCongestionLoad   float64
}

// ComputeShelterAllocation aggregates capacities of ClinicPosts (16), SchoolShelters (17), and TempleCourts (18).
func ComputeShelterAllocation(reg *registry.Registry, sc scenarios.ScenarioParams, exposed int64) ShelterAllocation {
	var schoolCap, templeCap, clinicCap int64
	for i := 0; i < registry.TotalEntities; i++ {
		ent := &reg.Entities[i]
		switch ent.EcosystemID {
		case 16:
			clinicCap += ent.BaseBuildings * 18
		case 17:
			schoolCap += ent.BaseBuildings * 32
		case 18:
			templeCap += ent.BaseBuildings * 28
		}
	}
	totCap := schoolCap + templeCap + clinicCap
	if totCap < 100 {
		totCap = 100
	}
	load := float64(exposed) / float64(totCap)
	if sc.PolicyID == 6 {
		load *= 0.85
	}
	return ShelterAllocation{
		SchoolCapacity: schoolCap,
		TempleCapacity: templeCap,
		ClinicCapacity: clinicCap,
		CongestionLoad: load,
	}
}

// EvacuateResidents simulates resident egress through narrow alleys to school/temple shelters.
// Guarantees: exposed_resident_unit = evacuated_resident_unit + trapped_resident_unit + unharmed_in_place_unit.
func EvacuateResidents(
	g *rng.Xoshiro256pp,
	reg *registry.Registry,
	sc scenarios.ScenarioParams,
	burnedOrBurningBuildings int64,
	blockageRate float64,
) EvacResult {
	exposed := int64(2800 + int64(float64(burnedOrBurningBuildings)*18.0))
	if exposed < 3000 {
		exposed = 3000
	}
	shelter := ComputeShelterAllocation(reg, sc, exposed)

	trapProb := 0.04 + 0.14*blockageRate + 0.08*sc.DensityIndex + 0.01*shelter.CongestionLoad
	if sc.PolicyID == 6 {
		trapProb *= 0.45
	} else if sc.PolicyID == 4 {
		trapProb *= 0.72
	} else if sc.PolicyID == 1 {
		trapProb *= 0.80
	} else if sc.PolicyID == 8 {
		trapProb *= 0.65
	}
	noise := 0.85 + 0.30*g.NextFloat()
	trapProb *= noise
	if trapProb > 0.45 {
		trapProb = 0.45
	}

	trapped := int64(float64(exposed) * trapProb)
	if trapped > exposed {
		trapped = exposed
	}

	rem := exposed - trapped
	evacFrac := 0.58 + 0.18*sc.DensityIndex
	if sc.PolicyID == 6 {
		evacFrac += 0.14
	}
	if evacFrac > 0.92 {
		evacFrac = 0.92
	}
	evacuated := int64(float64(rem) * evacFrac)
	unharmedInPlace := rem - evacuated

	internalTransfer := evacuated / 8

	return EvacResult{
		ExposedResidents:        exposed,
		EvacuatedResidents:      evacuated,
		TrappedResidents:        trapped,
		UnharmedInPlace:         unharmedInPlace,
		InternalShelterTransfer: internalTransfer,
		TrappedRatio:            float64(trapped) / float64(exposed),
		ShelterCongestionLoad:   shelter.CongestionLoad,
	}
}
