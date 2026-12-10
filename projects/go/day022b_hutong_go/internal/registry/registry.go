package registry

import (
	"fmt"

	"github.com/Orls967/100QB/go/day022b_hutong_go/internal/rng"
)

const (
	NumEcosystems = 30
	EntitiesPerEo = 34
	TotalEntities = NumEcosystems * EntitiesPerEo // 1020
	NumClusters   = 10
	NumRoles      = 330 // 22 functions x 15 tiers
	TotalPairs    = TotalEntities * (TotalEntities - 1) // 1039380
)

// RouteKind encodes explicit topology edge types between entities.
type RouteKind uint8

const (
	RouteNone RouteKind = iota
	RouteLaneAdjacent
	RouteSharedRoof
	RouteWaterLink
	RouteDispatchRoute
	RouteEvacuationRoute
)

func (r RouteKind) Label() string {
	switch r {
	case RouteLaneAdjacent:
		return "lane_adjacent"
	case RouteSharedRoof:
		return "shared_roof"
	case RouteWaterLink:
		return "water_link"
	case RouteDispatchRoute:
		return "dispatch_route"
	case RouteEvacuationRoute:
		return "evacuation_route"
	default:
		return "no_process_route"
	}
}

// FuelClass represents synthetic structural combustibility.
type FuelClass uint8

const (
	FuelBrickStone FuelClass = iota
	FuelMixedTimber
	FuelDenseTimber
	FuelMarketCanopy
)

// EcosystemSpec describes one of the 30 fire-safety ecosystems.
type EcosystemSpec struct {
	ID              int
	Name            string
	Category        string
	BaseDensity     float64
	LaneWidthMeters float64
	TimberShare     float64
	HydrantDensity  float64
	BaseOccupancy   int
	WaterQuota      int64
}

// Entity represents one of the 1,020 federated actors/structures.
type Entity struct {
	ID            int
	Code          string
	EcosystemID   int
	ClusterID     int
	RoleID        int
	Fuel          FuelClass
	DensityWeight float64
	LaneWidth     float64
	HydrantAccess float64
	Occupancy     int64
	BaseBuildings int64
}

// Registry holds all ecosystems, roles, entities, and explicit graph routes.
type Registry struct {
	Ecosystems [NumEcosystems]EcosystemSpec
	Roles      [NumRoles]string
	Entities   [TotalEntities]Entity
	Routes     []RouteKind // flattened TotalEntities * TotalEntities
}

var lockedEcosystemNames = [NumEcosystems]string{
	"OldAlleys",
	"TimberRows",
	"MarketLanes",
	"CourtyardHomes",
	"FireStations",
	"HydrantNetworks",
	"WaterTanks",
	"LaneWardens",
	"AlleyGates",
	"RoofCommons",
	"StorageYards",
	"CookingStalls",
	"ElectricalPanels",
	"NightWatches",
	"VolunteerBrigades",
	"EvacuationRoutes",
	"ClinicPosts",
	"SchoolShelters",
	"TempleCourts",
	"CanalIntakes",
	"FirebreakWalls",
	"InspectionDesks",
	"DispatchCenters",
	"AlarmBells",
	"RepairGuilds",
	"InsuranceMutuals",
	"DemolitionCrews",
	"LandlordAssociations",
	"TenantCommittees",
	"SmokeWatchers",
}

var roleFunctions = [22]string{
	"AlleyWarden", "HydrantSteward", "PumpOperator", "HoseRunner", "RoofSpotter",
	"EvacMarshal", "GateKeeper", "ShelterHost", "TankCustodian", "PanelInspector",
	"NightBellWatch", "SmokeScout", "FirebreakCrew", "CanalSiphoner", "ClinicTriage",
	"StallCoordinator", "CourtyardElder", "DispatchRouter", "SalvageTeam", "RepairMason",
	"MutualityClerk", "HazardAuditor",
}

var roleTiers = [15]string{
	"T01_Apprentice", "T02_Junior", "T03_Core", "T04_Senior", "T05_Lead",
	"T06_Sector", "T07_Corridor", "T08_District", "T09_Night", "T10_Peak",
	"T11_Reserve", "T12_Mobile", "T13_Rapid", "T14_Command", "T15_Federation",
}

// BuildRegistry constructs the deterministic 30-ecosystem, 1,020-entity, 330-role federation graph.
func BuildRegistry() *Registry {
	reg := &Registry{
		Routes: make([]RouteKind, TotalEntities*TotalEntities),
	}

	for r := 0; r < NumRoles; r++ {
		reg.Roles[r] = fmt.Sprintf("%s_%s", roleFunctions[r/15], roleTiers[r%15])
	}

	g := rng.NewXoshiro256pp(rng.BaseSeed ^ 0x4855544f4e4701)
	categories := [5]string{"residential_core", "commercial_alley", "response_dispatch", "water_supply", "shelter_civic"}

	for e := 0; e < NumEcosystems; e++ {
		cat := categories[e%5]
		baseDens := 0.42 + 0.016*float64(e)
		if e < 4 {
			baseDens = 0.72 + 0.05*float64(3-e)
		}
		laneW := 2.4 + 0.14*float64((e*7)%11)
		if e == 0 || e == 1 {
			laneW = 1.8 + 0.25*float64(e)
		}
		timber := 0.35 + 0.02*float64((e*3)%15)
		if e == 1 {
			timber = 0.88
		}
		hydrant := 0.40 + 0.018*float64((e*5)%19)
		if e == 5 || e == 6 || e == 15 {
			hydrant = 0.92
		}
		occ := 14 + (e%6)*4
		if e == 3 || e == 13 || e == 14 {
			occ += 10
		}
		reg.Ecosystems[e] = EcosystemSpec{
			ID:              e,
			Name:            lockedEcosystemNames[e],
			Category:        cat,
			BaseDensity:     baseDens,
			LaneWidthMeters: laneW,
			TimberShare:     timber,
			HydrantDensity:  hydrant,
			BaseOccupancy:   occ,
			WaterQuota:      int64(180 + (e%7)*35),
		}
	}

	for id := 0; id < TotalEntities; id++ {
		eco := id / EntitiesPerEo
		localIdx := id % EntitiesPerEo
		cluster := (eco*3 + localIdx) % NumClusters
		role := (eco*11 + localIdx*7) % NumRoles
		spec := reg.Ecosystems[eco]

		fuelRoll := g.NextFloat()
		fuel := FuelMixedTimber
		if fuelRoll < spec.TimberShare*0.55 {
			fuel = FuelDenseTimber
		} else if fuelRoll < spec.TimberShare {
			fuel = FuelMarketCanopy
		} else if fuelRoll > 0.82 {
			fuel = FuelBrickStone
		}

		dens := spec.BaseDensity * (0.85 + 0.30*g.NextFloat())
		laneW := spec.LaneWidthMeters * (0.80 + 0.40*g.NextFloat())
		hyd := spec.HydrantDensity * (0.75 + 0.45*g.NextFloat())
		if hyd > 1.0 {
			hyd = 1.0
		}
		bldg := int64(2 + (localIdx % 4))
		occ := int64(spec.BaseOccupancy) * bldg

		reg.Entities[id] = Entity{
			ID:            id,
			Code:          fmt.Sprintf("ENT_%04d", id),
			EcosystemID:   eco,
			ClusterID:     cluster,
			RoleID:        role,
			Fuel:          fuel,
			DensityWeight: dens,
			LaneWidth:     laneW,
			HydrantAccess: hyd,
			Occupancy:     occ,
			BaseBuildings: bldg,
		}
	}

	// Explicit deterministic graph edges: intra-ecosystem rings, cluster corridors, and functional links.
	for i := 0; i < TotalEntities; i++ {
		ei := &reg.Entities[i]
		for j := 0; j < TotalEntities; j++ {
			if i == j {
				continue
			}
			ej := &reg.Entities[j]
			idx := i*TotalEntities + j
			if ei.EcosystemID == ej.EcosystemID {
				diff := (j - i + TotalEntities) % EntitiesPerEo
				if diff <= 3 || diff >= EntitiesPerEo-3 {
					reg.Routes[idx] = RouteLaneAdjacent
					continue
				}
				if diff == 7 || diff == 11 {
					reg.Routes[idx] = RouteSharedRoof
					continue
				}
			}
			if ei.ClusterID == ej.ClusterID {
				switch {
				case ei.EcosystemID == 4 || ej.EcosystemID == 4 || ei.EcosystemID == 22 || ej.EcosystemID == 22:
					reg.Routes[idx] = RouteDispatchRoute
				case ei.EcosystemID == 5 || ei.EcosystemID == 6 || ei.EcosystemID == 15 || ej.EcosystemID == 5 || ej.EcosystemID == 6 || ej.EcosystemID == 15:
					reg.Routes[idx] = RouteWaterLink
				case ej.EcosystemID == 12 || ej.EcosystemID == 13 || ej.EcosystemID == 14:
					reg.Routes[idx] = RouteEvacuationRoute
				case (i+j)%9 == 0:
					reg.Routes[idx] = RouteLaneAdjacent
				}
			}
		}
	}

	return reg
}

// RouteAt returns the explicit process route between i and j.
func (reg *Registry) RouteAt(i, j int) RouteKind {
	return reg.Routes[i*TotalEntities+j]
}
