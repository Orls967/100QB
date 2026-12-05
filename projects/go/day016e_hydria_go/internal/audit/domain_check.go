package audit

import (
	"fmt"

	"github.com/Orls967/100QB/go/day016e_hydria_go/internal/model"
	"github.com/Orls967/100QB/go/day016e_hydria_go/internal/registry"
	"github.com/Orls967/100QB/go/day016e_hydria_go/internal/resource"
)

// DomainValidationReport summarizes invariant checks across all 30 ecosystems and grid factors.
type DomainValidationReport struct {
	EcosystemsChecked int
	DisruptionsOK     bool
	TidalRegimesOK    bool
	WaveRegimesOK     bool
	PoliciesOK        bool
	Errors            []string
}

// ValidateDomainGrid verifies all 30 ecosystems, 10 disruptions, 9 tidal regimes, 5 wave regimes, and 9 policies.
func ValidateDomainGrid(reg *registry.Registry) DomainValidationReport {
	rep := DomainValidationReport{
		DisruptionsOK:  true,
		TidalRegimesOK: true,
		WaveRegimesOK:  true,
		PoliciesOK:     true,
	}
	for e := 0; e < registry.NumEcosystems; e++ {
		eco := reg.Ecosystems[e]
		rep.EcosystemsChecked++
		if eco.TidalWeight <= 0 || eco.WaveWeight <= 0 || eco.CorrosionRate <= 0 || eco.ConverterCap <= 0 || eco.CableCap <= 0 || eco.BufferCap <= 0 {
			rep.Errors = append(rep.Errors, fmt.Sprintf("invalid eco %s", eco.Code))
		}
		if e < 4 && !eco.IsCoreS11 {
			rep.Errors = append(rep.Errors, fmt.Sprintf("core eco %s missing IsCoreS11", eco.Code))
		}
	}
	for i, d := range resource.Disruptions {
		if d.ID != uint8(i) || d.WaveMult <= 0 || d.CableCapMult <= 0 || d.CorrAccelMult <= 0 || d.ExportCapMult <= 0 {
			rep.DisruptionsOK = false
			rep.Errors = append(rep.Errors, fmt.Sprintf("invalid disruption %d", i))
		}
	}
	for i, t := range resource.TidalRegimes {
		if t.ID != uint8(i) || t.WindowWidth <= 0 || t.FloodAsym <= 0 {
			rep.TidalRegimesOK = false
			rep.Errors = append(rep.Errors, fmt.Sprintf("invalid tidal regime %d", i))
		}
	}
	for i, w := range resource.WaveRegimes {
		if w.ID != uint8(i) || w.WeibullShape <= 0 || w.WeibullScale <= 0 {
			rep.WaveRegimesOK = false
			rep.Errors = append(rep.Errors, fmt.Sprintf("invalid wave regime %d", i))
		}
	}
	for i, p := range model.Policies {
		if p.ID != uint8(i) || p.SharedCapCeiling <= 0 || p.MaintCapLimitFrac <= 0 {
			rep.PoliciesOK = false
			rep.Errors = append(rep.Errors, fmt.Sprintf("invalid policy %d", i))
		}
	}
	return rep
}
