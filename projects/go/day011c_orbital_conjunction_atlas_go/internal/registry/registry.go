package registry

import (
	"fmt"

	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/catalog"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/config"
)

type RoleSpec struct {
	ID             int
	FamilyID       int
	Code           string
	Name           string
	FamilyName     string
	Jobdesk        string
	AllowedActions string
	ScreenWFp      int64
	CoordWFp       int64
	ManeuverWFp    int64
	FuelWFp        int64
}

type EntitySpec struct {
	ID          int
	EntityID    string
	EcosystemID int
	RoleID      int
	Jobdesk     string
	AltKm       int64
	IncDegFp    int64
	UncertFp    int64
	FuelCapFp   int64
	PriorityFp  int64
}

type Registry struct {
	Roles        [config.NumRoles]RoleSpec
	Entities     [config.NumEntities]EntitySpec
	RoleUsage    [config.NumRoles]int
	EcoCounts    [config.NumEcosystems]int
	CompatMatrix [config.NumRoles][config.NumRoles]int64
}

func BuildCanonicalRegistry() Registry {
	var reg Registry
	rc := catalog.BuildRoleCatalog136()
	for r := 0; r < config.NumRoles; r++ {
		reg.Roles[r] = RoleSpec{
			ID:             rc[r].ID,
			FamilyID:       rc[r].FamilyID,
			Code:           rc[r].Code,
			Name:           rc[r].Name,
			FamilyName:     rc[r].FamilyName,
			Jobdesk:        rc[r].Jobdesk,
			AllowedActions: rc[r].AllowedActions,
			ScreenWFp:      rc[r].ScreenWFp,
			CoordWFp:       rc[r].CoordWFp,
			ManeuverWFp:    rc[r].ManeuverWFp,
			FuelWFp:        rc[r].FuelWFp,
		}
	}

	ec := catalog.BuildEntityCatalog432()
	for i := 0; i < config.NumEntities; i++ {
		e := ec[i]
		reg.Entities[i] = EntitySpec{
			ID:          e.ID,
			EntityID:    e.Code,
			EcosystemID: e.EcosystemID,
			RoleID:      e.RoleID,
			Jobdesk:     fmt.Sprintf("%s [%s:node-%03d]", reg.Roles[e.RoleID].Jobdesk, config.Ecosystems[e.EcosystemID].Code, e.ID),
			AltKm:       e.AltKm,
			IncDegFp:    e.IncDegFp,
			UncertFp:    e.UncertFp,
			FuelCapFp:   e.FuelCapFp,
			PriorityFp:  e.PriorityFp,
		}
		reg.RoleUsage[e.RoleID]++
		reg.EcoCounts[e.EcosystemID]++
	}

	for i := 0; i < config.NumRoles; i++ {
		fi := reg.Roles[i].FamilyID
		for j := 0; j < config.NumRoles; j++ {
			fj := reg.Roles[j].FamilyID
			w := int64(8400)
			if fi == fj {
				w = 10800
			} else if fi == 8 || fj == 8 || fi == 12 || fj == 12 {
				w = 11500 // Traffic coordination & Safety boost screening compatibility
			} else if (fi+fj)%3 == 0 {
				w = 9600
			}
			reg.CompatMatrix[i][j] = w
		}
	}
	return reg
}

var CanonicalRegistry = BuildCanonicalRegistry()

func (r *Registry) Validate() error {
	for i := 0; i < config.NumRoles; i++ {
		if r.Roles[i].ID != i || r.RoleUsage[i] < 1 || r.Roles[i].Jobdesk == "" {
			return fmt.Errorf("invalid or unused role %d", i)
		}
	}
	total := 0
	for e := 0; e < config.NumEcosystems; e++ {
		if r.EcoCounts[e] != config.EntitiesPerEco {
			return fmt.Errorf("ecosystem %d count %d != %d", e, r.EcoCounts[e], config.EntitiesPerEco)
		}
		total += r.EcoCounts[e]
	}
	if total != config.NumEntities {
		return fmt.Errorf("total entities %d != %d", total, config.NumEntities)
	}
	return nil
}
