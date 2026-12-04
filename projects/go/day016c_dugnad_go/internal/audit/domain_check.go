package audit

import (
	"fmt"

	"github.com/Orls967/100QB/go/day016c_dugnad_go/internal/dispatch"
	"github.com/Orls967/100QB/go/day016c_dugnad_go/internal/fatigue"
	"github.com/Orls967/100QB/go/day016c_dugnad_go/internal/registry"
)

// DomainValidationReport summarizes invariant checks across all 30 ecosystems and grid levels.
type DomainValidationReport struct {
	EcosystemsChecked int
	DisruptionsOK     bool
	FatigueRegimesOK  bool
	ArrivalRegimesOK  bool
	PoliciesOK        bool
	CoreDistDistinct  bool
	Errors            []string
}

// ValidateDomainGrid verifies that all 30 ecosystems, 10 disruptions, 9 fatigue regimes,
// 5 arrival regimes, 4 capacity levels, 6 rules, and 9 policies satisfy synthetic model invariants.
func ValidateDomainGrid(reg *registry.Registry) DomainValidationReport {
	rep := DomainValidationReport{
		DisruptionsOK:    true,
		FatigueRegimesOK: true,
		ArrivalRegimesOK: true,
		PoliciesOK:       true,
	}

	var distSeen [4]bool
	for e := 0; e < registry.NumEcosystems; e++ {
		eco := reg.Ecosystems[e]
		rep.EcosystemsChecked++
		if eco.BaseCallRate <= 0 || eco.FatigueSens <= 0 || eco.EquipCapacity <= 0 {
			rep.Errors = append(rep.Errors, fmt.Sprintf("invalid eco %s", eco.Code))
		}
		if e < 4 {
			if !eco.IsCoreS09 {
				rep.Errors = append(rep.Errors, fmt.Sprintf("core eco %s missing IsCoreS09", eco.Code))
			}
			distSeen[eco.Dist] = true
		} else if eco.IsCoreS09 {
			rep.Errors = append(rep.Errors, fmt.Sprintf("extra eco %s marked IsCoreS09", eco.Code))
		}
	}
	rep.CoreDistDistinct = distSeen[0] && distSeen[1] && distSeen[2] && distSeen[3]

	for i, d := range dispatch.Disruptions {
		if d.ID != uint8(i) || d.Magnitude <= 0 || d.EquipMult <= 0 || d.WaterMult <= 0 {
			rep.DisruptionsOK = false
			rep.Errors = append(rep.Errors, fmt.Sprintf("invalid disruption %d", i))
		}
	}
	for i, f := range fatigue.Regimes {
		if f.ID != uint8(i) || f.LoadRate <= 0 || f.RecRate <= 0 {
			rep.FatigueRegimesOK = false
			rep.Errors = append(rep.Errors, fmt.Sprintf("invalid fatigue regime %d", i))
		}
	}
	for i, a := range dispatch.ArrivalRegimes {
		if a.ID != uint8(i) || a.RateMult <= 0 || a.SurgeMult < 1.0 {
			rep.ArrivalRegimesOK = false
			rep.Errors = append(rep.Errors, fmt.Sprintf("invalid arrival regime %d", i))
		}
	}
	for i, p := range dispatch.Policies {
		if p.ID != uint8(i) || p.FatigueCap <= 0 || p.FatigueCap > 1.0 || p.RestBonusMult <= 0 {
			rep.PoliciesOK = false
			rep.Errors = append(rep.Errors, fmt.Sprintf("invalid policy %d", i))
		}
	}
	return rep
}
