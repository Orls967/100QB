package registry

import "fmt"

const (
	NumEntities    = 1020
	NumRoles       = 330
	NumFamilies    = 22
	RolesPerFamily = 15
	NumEcosystems  = 30
	EntitiesPerEco = 34
	DirectedPairs  = NumEntities * (NumEntities - 1) // 1,039,380
	NumTimeSteps   = 630
	NumStages      = 165
)

// PairRelation enumerates explicit S20 operational graph edge categories.
type PairRelation uint8

const (
	RelNoProcessRoute PairRelation = iota
	RelSharedRoute
	RelColdChainDependency
	RelDonationMatch
	RelCalendarWindow
	RelSpoilageRisk
)

// String returns the domain reason string for a PairRelation.
func (r PairRelation) String() string {
	switch r {
	case RelSharedRoute:
		return "shared_route"
	case RelColdChainDependency:
		return "cold_chain_dependency"
	case RelDonationMatch:
		return "donation_match"
	case RelCalendarWindow:
		return "calendar_window"
	case RelSpoilageRisk:
		return "spoilage_risk"
	default:
		return "no_process_route"
	}
}

// EcoCategory classifies the operational role of each ecosystem in the food federation.
type EcoCategory uint8

const (
	CatRecipient EcoCategory = iota
	CatHubStorage
	CatDonorSource
	CatLogistics
	CatGovernanceSupport
)

// Role describes one of the 330 canonical S20 operational roles.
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
	Category         EcoCategory
	ClusterID        int
	BaseColdCap      int
	BaseStockCap     int
	BaseShelfLife    float64
	TargetUtil       float64
	Objective        string
	PrimaryMetric    string
	ProcessRule      string
	DemandDist       string
	DonationDist     string
	ShelfLifeDist    string
	UtilDist         string
	FoodTypeDist     string
	ControlBenchmark float64
	FixtureTarget    float64
}

// Entity represents one of the 1,020 federated food bank, kitchen, donor, or logistics entities.
type Entity struct {
	ID             int
	Code           string
	RoleID         int
	EcosystemID    int
	ClusterID      int
	ColdTier       float64
	Perishability  float64
	BaseCapacity   int
	InitialStock   int
	AllergenStrict bool
	NeedWeight     float64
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
	"SchoolKitchens",
	"FoodBanks",
	"MarketSurplus",
	"Pantries",
	"ColdStorageRooms",
	"DryGoodsStores",
	"ProduceCrates",
	"DonorNetworks",
	"GroceryPartners",
	"FarmGleaners",
	"DeliveryRoutes",
	"VolunteerShifts",
	"NutritionistDesks",
	"MenuPlanners",
	"AllergenControls",
	"StudentRegistries",
	"WeekendPackPrograms",
	"HolidayGapMeals",
	"FoodSafetyInspectors",
	"ExpiryAuditors",
	"RefrigeratedVans",
	"PackingLines",
	"CommunityFridges",
	"CashDonationFunds",
	"ProcurementDesks",
	"SurplusBrokers",
	"DistributionCalendars",
	"DemandForecasters",
	"WasteDiversionBins",
	"PartnerCoordinators",
}

var familyNames = [NumFamilies]string{
	"KitchenService",
	"FoodBankHub",
	"ColdChain",
	"DonorIntake",
	"SurplusRescue",
	"PantryDistribution",
	"RouteDispatch",
	"VolunteerCrew",
	"ShelfLifeAudit",
	"ExpiryTriage",
	"NutritionPlanning",
	"AllergenScreening",
	"WeekendGapCare",
	"HolidayCoverage",
	"ColdVanFleet",
	"PackingLineOps",
	"CommunityFridgeOps",
	"CashProcurement",
	"BrokerMatching",
	"CalendarWindow",
	"DemandForecasting",
	"WasteDiversion",
}

var roleActions = [RolesPerFamily]string{
	"receive", "inspect", "chill", "rotate", "match",
	"pack", "schedule", "dispatch", "serve", "audit",
	"forecast", "procure", "divert", "coordinate", "escalate",
}

func classifyEcosystem(id int) EcoCategory {
	switch id {
	case 0, 3, 15, 16, 17, 22:
		return CatRecipient
	case 1, 4, 5, 6, 21:
		return CatHubStorage
	case 2, 7, 8, 9, 23, 25:
		return CatDonorSource
	case 10, 11, 20, 26:
		return CatLogistics
	default:
		return CatGovernanceSupport
	}
}

// Build constructs the deterministic 330-role, 30-ecosystem, 1020-entity registry and explicit S20 graph.
func Build() *Registry {
	reg := &Registry{}

	for f := 0; f < NumFamilies; f++ {
		for r := 0; r < RolesPerFamily; r++ {
			id := f*RolesPerFamily + r
			act := roleActions[r]
			reg.Roles[id] = Role{
				ID:            id,
				Code:          fmt.Sprintf("ROLE_%03d", id),
				Family:        familyNames[f],
				Name:          fmt.Sprintf("%s_%s", familyNames[f], act),
				Jobdesk:       fmt.Sprintf("Execute %s protocol within %s food federation", act, familyNames[f]),
				Authorization: fmt.Sprintf("AUTH_%s_L%d", familyNames[f], (r%3)+1),
				Action:        act,
			}
		}
	}

	shelfLives := [NumEcosystems]float64{
		14.0, 28.0, 10.0, 16.0, 38.0, 65.0, 9.0, 15.0, 12.0, 11.0,
		18.0, 18.0, 24.0, 22.0, 26.0, 20.0, 16.0, 16.0, 25.0, 22.0,
		20.0, 18.0, 12.0, 30.0, 28.0, 14.0, 22.0, 24.0, 8.0, 22.0,
	}

	for e := 0; e < NumEcosystems; e++ {
		cat := classifyEcosystem(e)
		cluster := e % 5
		stockCap := 40 + (e*9)%35
		coldCap := 24 + (e*7)%25
		util := 0.55 + float64((e*4)%25)*0.01
		reg.Ecosystems[e] = EcosystemSpec{
			ID:               e,
			Name:             ecosystemNames[e],
			Category:         cat,
			ClusterID:        cluster,
			BaseColdCap:      coldCap,
			BaseStockCap:     stockCap,
			BaseShelfLife:    shelfLives[e],
			TargetUtil:       util,
			Objective:        fmt.Sprintf("Minimize spoilage and unmet meal demand in %s", ecosystemNames[e]),
			PrimaryMetric:    fmt.Sprintf("%s_meal_fulfillment", ecosystemNames[e]),
			ProcessRule:      fmt.Sprintf("RULE_KIMJANG_%02d", e),
			DemandDist:       "Poisson(lambda_meal)",
			DonationDist:     "ZeroInflatedPoisson_LogNormal(mass)",
			ShelfLifeDist:    "Weibull(shape_perish, scale_ticks)",
			UtilDist:         "Beta(alpha_cold, beta_cold)",
			FoodTypeDist:     "Categorical(produce, dairy, protein, dry)",
			ControlBenchmark: 120.0 + float64(e)*8.4 + float64(cluster)*5.2,
			FixtureTarget:    float64(stockCap) * util,
		}
	}

	for i := 0; i < NumEntities; i++ {
		ecoID := i / EntitiesPerEco
		localIdx := i % EntitiesPerEco
		roleID := i % NumRoles
		eco := reg.Ecosystems[ecoID]
		capVal := eco.BaseStockCap + (localIdx % 11)
		initStock := int(float64(capVal) * (0.40 + float64(localIdx%5)*0.08))
		if initStock > capVal {
			initStock = capVal
		}
		coldTier := 0.5 + float64((localIdx+eco.ClusterID)%5)*0.12
		perish := 1.0 / eco.BaseShelfLife
		reg.Entities[i] = Entity{
			ID:             i,
			Code:           fmt.Sprintf("ENT_%04d", i),
			RoleID:         roleID,
			EcosystemID:    ecoID,
			ClusterID:      eco.ClusterID,
			ColdTier:       coldTier,
			Perishability:  perish,
			BaseCapacity:   capVal,
			InitialStock:   initStock,
			AllergenStrict: (i%4 == 0),
			NeedWeight:     0.75 + float64((i*13)%35)*0.015,
		}
		reg.RoleCounts[roleID]++
		reg.EcoCounts[ecoID]++
	}

	// Explicit operational graph:
	// DonorNetworks/GroceryPartners/MarketSurplus -> FoodBanks/ColdStorageRooms -> DeliveryRoutes -> SchoolKitchens/Pantries
	for a := 0; a < NumEcosystems; a++ {
		ca := reg.Ecosystems[a].Category
		for b := 0; b < NumEcosystems; b++ {
			cb := reg.Ecosystems[b].Category
			if a == b {
				reg.EcoGraph[a][b] = RelSharedRoute
				continue
			}
			rel := RelNoProcessRoute
			if ca == CatDonorSource && cb == CatHubStorage {
				rel = RelDonationMatch
			} else if ca == CatHubStorage && (cb == CatRecipient || cb == CatLogistics) {
				rel = RelColdChainDependency
			} else if ca == CatLogistics && (cb == CatRecipient || cb == CatHubStorage) {
				rel = RelCalendarWindow
			} else if (a == 18 || a == 19 || a == 28) && (cb == CatHubStorage || cb == CatRecipient || cb == CatDonorSource) {
				rel = RelSpoilageRisk
			} else if ca == CatRecipient && cb == CatRecipient && (a%5 == b%5) {
				rel = RelSharedRoute
			} else if a%5 == b%5 {
				rel = RelSharedRoute
			}
			reg.EcoGraph[a][b] = rel
		}
	}

	return reg
}
