package audit

import (
	"fmt"

	"github.com/Orls967/100QB/go/day018a_meguri_go/internal/registry"
)

// RegistryAudit summarizes structural checks on roles, ecosystems, and entities.
type RegistryAudit struct {
	Entities        int
	Roles           int
	Ecosystems      int
	EntitiesPerEco  int
	UnusedRoles     int
	MinRoleUsage    int
	InvalidEntities int
	OK              bool
}

// CheckRegistry verifies exact 11e15 registry dimensions and coverage constraints.
func CheckRegistry(reg *registry.Registry) RegistryAudit {
	a := RegistryAudit{
		Entities:       registry.NumEntities,
		Roles:          registry.NumRoles,
		Ecosystems:     registry.NumEcosystems,
		EntitiesPerEco: registry.EntitiesPerEco,
		MinRoleUsage:   registry.NumEntities,
	}
	for r := 0; r < registry.NumRoles; r++ {
		c := reg.RoleCounts[r]
		if c == 0 {
			a.UnusedRoles++
		}
		if c < a.MinRoleUsage {
			a.MinRoleUsage = c
		}
	}
	for e := 0; e < registry.NumEcosystems; e++ {
		if reg.EcoCounts[e] != registry.EntitiesPerEco {
			a.InvalidEntities++
		}
	}
	for i := 0; i < registry.NumEntities; i++ {
		ent := reg.Entities[i]
		if ent.RoleID < 0 || ent.RoleID >= registry.NumRoles || ent.EcosystemID < 0 || ent.EcosystemID >= registry.NumEcosystems {
			a.InvalidEntities++
		}
	}
	a.OK = a.UnusedRoles == 0 && a.MinRoleUsage >= 3 && a.InvalidEntities == 0
	return a
}

// VerifyReferenceTrace checks that a trace slice has valid tick ordering and non-empty events.
func VerifyReferenceTrace(ticks []int, events []string) error {
	if len(ticks) == 0 || len(ticks) != len(events) {
		return fmt.Errorf("invalid trace length: ticks=%d events=%d", len(ticks), len(events))
	}
	prev := -1
	for i, tk := range ticks {
		if tk < prev || tk < 0 || tk >= registry.NumTimeSteps {
			return fmt.Errorf("invalid trace tick at %d: %d (prev=%d)", i, tk, prev)
		}
		if events[i] == "" {
			return fmt.Errorf("empty event at %d", i)
		}
		prev = tk
	}
	return nil
}
