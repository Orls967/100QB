package registry

import "fmt"

const (
	NumEntities      = 1020
	NumRoles         = 330
	NumFamilies      = 22
	RolesPerFamily   = 15
	NumEcosystems    = 30
	EntitiesPerEco   = 34
	DirectedPairs    = NumEntities * (NumEntities - 1) // 1,039,380
	NumTimeSteps     = 630
	NumStages        = 165
)

// PairRelation enumerates explicit operational graph edge categories.
type PairRelation uint8

const (
	RelNoProcessRoute PairRelation = iota
	RelSharedCorridor
	RelRebalancingRoute
	RelChargingDependency
	RelDownhillFlow
	RelEventCluster
)

// String returns the domain reason string for a PairRelation.
func (r PairRelation) String() string {
	switch r {
	case RelSharedCorridor:
		return "shared_corridor"
	case RelRebalancingRoute:
		return "rebalancing_route"
	case RelChargingDependency:
		return "charging_dependency"
	case RelDownhillFlow:
		return "downhill_flow"
	case RelEventCluster:
		return "event_cluster"
	default:
		return "no_process_route"
	}
}

// Role describes one of the 330 canonical operational roles.
type Role struct {
	ID            int
	Code          string
	Family        string
	Name          string
	Jobdesk       string
	Authorization string
	Action        string
}

// EcosystemSpec holds synthetic metadata, distributions, and control benchmarks for each ecosystem.
type EcosystemSpec struct {
	ID               int
	Name             string
	ClusterID        int
	IsDock           bool
	BaseElevation    float64
	BaseCapacity     int
	TargetFill       float64
	Objective        string
	PrimaryMetric    string
	ProcessRule      string
	DemandDist       string
	DurationDist     string
	FillDist         string
	VehicleDist      string
	ControlBenchmark float64
	FixtureTarget    float64
}

// Entity represents one of the 1,020 federated fleet/dock/corridor/depot entities.
type Entity struct {
	ID               int
	Code             string
	RoleID           int
	EcosystemID      int
	ClusterID        int
	Elevation        float64
	SlopeBias        float64
	BaseCapacity     int
	InitialStock     int
	InitialCharge    int
	HasChargeCabinet bool
	IsElectric       bool
	Sensitivity      float64
}

// Registry stores all 330 roles, 30 ecosystems, 1,020 entities, and the explicit operational graph.
type Registry struct {
	Roles      [NumRoles]Role
	Ecosystems [NumEcosystems]EcosystemSpec
	Entities   [NumEntities]Entity
	EcoGraph   [NumEcosystems][NumEcosystems]PairRelation
	RoleCounts [NumRoles]int
	EcoCounts  [NumEcosystems]int
}

var ecosystemNames = [NumEcosystems]string{
	"CampusDocks",
	"StationDocks",
	"RiversideDocks",
	"HillDocks",
	"RebalancingTrucks",
	"ChargingCabinets",
	"BatterySwapVans",
	"ScooterZones",
	"BikeLanes",
	"DemandHotspots",
	"CommuterCorridors",
	"TouristLoops",
	"NightEconomyZones",
	"ParkingCorrals",
	"GeofenceDesks",
	"RepairWorkshops",
	"FleetMonitors",
	"PricingDesks",
	"RebalancingDispatchers",
	"WeatherStations",
	"EventVenues",
	"TransitInterchanges",
	"SafetyPatrols",
	"UserSupportDesks",
	"PromotionCampaigns",
	"WarehouseDepots",
	"RoutePlanners",
	"TheftWatchers",
	"CityPermits",
	"LostAndFoundDesks",
}

var familyNames = [NumFamilies]string{
	"DockOperations",
	"CorridorFlow",
	"TruckRebalance",
	"BatteryLogistics",
	"ChargingInfra",
	"DepotControl",
	"DemandSensing",
	"DynamicPricing",
	"GeofenceEnforcement",
	"ParkingCompliance",
	"WeatherResponse",
	"EventSurge",
	"TransitSync",
	"FleetMaintenance",
	"SafetyPatrol",
	"UserIncentive",
	"RouteOptimization",
	"SecurityWatch",
	"PermitGovernance",
	"RecoveryDesk",
	"TelemetryAudit",
	"FederationDispatch",
}

var roleActions = [RolesPerFamily]string{
	"inspect", "dispatch", "rebalance", "charge", "swap",
	"throttle", "reroute", "price", "enforce", "recover",
	"monitor", "forecast", "allocate", "audit", "escalate",
}

// Build constructs the deterministic 330-role, 30-ecosystem, 1020-entity registry and explicit graph.
func Build() *Registry {
	reg := &Registry{}

	// 1. Build 330 canonical roles (22 families x 15 roles)
	for f := 0; f < NumFamilies; f++ {
		for r := 0; r < RolesPerFamily; r++ {
			id := f*RolesPerFamily + r
			act := roleActions[r]
			reg.Roles[id] = Role{
				ID:            id,
				Code:          fmt.Sprintf("ROLE_%03d", id),
				Family:        familyNames[f],
				Name:          fmt.Sprintf("%s_%s", familyNames[f], act),
				Jobdesk:       fmt.Sprintf("Execute %s protocol within %s synthetic domain", act, familyNames[f]),
				Authorization: fmt.Sprintf("AUTH_%s_L%d", familyNames[f], (r%3)+1),
				Action:        act,
			}
		}
	}

	// 2. Build 30 ecosystems with distinct parameters and benchmarks
	isDockEco := func(id int) bool {
		return id <= 3 || id == 7 || id == 9 || id == 11 || id == 12 || id == 13 || id == 20 || id == 21
	}
	elevations := [NumEcosystems]float64{
		18.0, 10.0, 4.0, 42.0, 12.0, 14.0, 12.0, 15.0, 11.0, 16.0,
		13.0, 8.0, 10.0, 12.0, 14.0, 9.0, 15.0, 14.0, 12.0, 22.0,
		17.0, 11.0, 13.0, 12.0, 14.0, 7.0, 15.0, 12.0, 14.0, 11.0,
	}
	for e := 0; e < NumEcosystems; e++ {
		cluster := e % 6
		capBase := 18 + (e*7)%23
		targetFill := 0.38 + float64((e*5)%25)*0.01
		reg.Ecosystems[e] = EcosystemSpec{
			ID:               e,
			Name:             ecosystemNames[e],
			ClusterID:        cluster,
			IsDock:           isDockEco(e),
			BaseElevation:    elevations[e],
			BaseCapacity:     capBase,
			TargetFill:       targetFill,
			Objective:        fmt.Sprintf("Stabilize %s synthetic flow and stock balance", ecosystemNames[e]),
			PrimaryMetric:    fmt.Sprintf("%s_balance_score", ecosystemNames[e]),
			ProcessRule:      fmt.Sprintf("RULE_ECO_%02d", e),
			DemandDist:       "Poisson(lambda_eco)",
			DurationDist:     "LogNormal(mu_corridor, sigma_corridor)",
			FillDist:         "Beta(alpha_dock, beta_dock)",
			VehicleDist:      "Categorical(bike, ebike, scooter)",
			ControlBenchmark: 100.0 + float64(e)*7.35 + float64(cluster)*4.1,
			FixtureTarget:    float64(capBase) * targetFill,
		}
	}

	// 3. Build 1,020 entities (34 per ecosystem), covering all 330 roles >= 3 times
	for i := 0; i < NumEntities; i++ {
		ecoID := i / EntitiesPerEco
		localIdx := i % EntitiesPerEco
		roleID := i % NumRoles // 1020 / 330 = 3 remainder 30 -> every role used 3 or 4 times
		eco := reg.Ecosystems[ecoID]
		elev := eco.BaseElevation + float64((localIdx%7)-3)*1.8
		slope := (elev - 14.0) / 30.0
		capVal := eco.BaseCapacity + (localIdx % 9)
		initStock := int(float64(capVal) * (0.35 + float64(localIdx%5)*0.1))
		if initStock > capVal {
			initStock = capVal
		}
		isElec := (i%3 != 0) // ~2/3 e-bike or scooter requiring battery
		initCharge := 0
		if isElec {
			initCharge = 60 + (i*7)%35 // synthetic charge-units in [60, 94]
		}
		reg.Entities[i] = Entity{
			ID:               i,
			Code:             fmt.Sprintf("ENT_%04d", i),
			RoleID:           roleID,
			EcosystemID:      ecoID,
			ClusterID:        eco.ClusterID,
			Elevation:        elev,
			SlopeBias:        slope,
			BaseCapacity:     capVal,
			InitialStock:     initStock,
			InitialCharge:    initCharge,
			HasChargeCabinet: ecoID == 5 || (isDockEco(ecoID) && localIdx%3 == 0) || ecoID == 25,
			IsElectric:       isElec,
			Sensitivity:      0.65 + float64((i*11)%40)*0.015,
		}
		reg.RoleCounts[roleID]++
		reg.EcoCounts[ecoID]++
	}

	// 4. Build explicit operational graph across the 30 ecosystems
	for a := 0; a < NumEcosystems; a++ {
		for b := 0; b < NumEcosystems; b++ {
			if a == b {
				reg.EcoGraph[a][b] = RelSharedCorridor
				continue
			}
			rel := RelNoProcessRoute
			// HillDocks (3) -> RiversideDocks (2), StationDocks (1), CampusDocks (0) downhill flow
			if a == 3 && (b == 0 || b == 1 || b == 2 || b == 8 || b == 10) {
				rel = RelDownhillFlow
			} else if isDockEco(a) && isDockEco(b) && (a%6 == b%6 || a <= 3 && b <= 3) {
				rel = RelSharedCorridor
			} else if (a == 25 || a == 4 || a == 18 || a == 26) && (isDockEco(b) || b == 4 || b == 6 || b == 25) {
				// WarehouseDepots (25), RebalancingTrucks (4), Dispatchers (18), RoutePlanners (26)
				rel = RelRebalancingRoute
			} else if (b == 25 || b == 4 || b == 18) && isDockEco(a) {
				rel = RelRebalancingRoute
			} else if (a == 5 || a == 6 || a == 15) && (isDockEco(b) || b == 5 || b == 6 || b == 25) {
				// ChargingCabinets (5), BatterySwapVans (6), RepairWorkshops (15)
				rel = RelChargingDependency
			} else if (b == 5 || b == 6) && isDockEco(a) {
				rel = RelChargingDependency
			} else if (a == 20 || a == 21 || a == 12 || a == 9) && (isDockEco(b) || b == 17 || b == 19) {
				// EventVenues (20), TransitInterchanges (21), NightEconomyZones (12), DemandHotspots (9)
				rel = RelEventCluster
			} else if a%6 == b%6 {
				rel = RelSharedCorridor
			}
			reg.EcoGraph[a][b] = rel
		}
	}

	return reg
}
