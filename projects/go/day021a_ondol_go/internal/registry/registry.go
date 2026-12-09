package registry

import "fmt"

const (
	NumEntities   = 1020
	NumRoles      = 330
	NumFamilies   = 22
	RolesPerFam   = 15
	NumEcosystems = 30
	EntitiesPerEc = 34
	NumClusters   = 10
	DirectedPairs = NumEntities * (NumEntities - 1) // 1,039,380
)

// RouteKind encodes the explicit directed federation graph edge type between two entities.
type RouteKind uint8

const (
	RouteNone RouteKind = iota
	RouteThermalLoop
	RouteRetrofitQueue
	RouteGridCoupling
	RouteSubsidyLink
	RouteCapacityConflict
)

// RoleFamily defines one of the 22 canonical role families.
type RoleFamily struct {
	ID          int
	Code        string
	DomainGroup string
	BaseAuth    int
}

// Role defines one of the 330 canonical roles generated at runtime.
type Role struct {
	ID            int
	Code          string
	Name          string
	FamilyID      int
	Jobdesk       string
	Authorization string
	ActionVerb    string
}

// Ecosystem defines one of the 30 Ondol federation ecosystems.
type Ecosystem struct {
	ID               int
	Name             string
	SectorGroup      string
	Goal             string
	PrimaryMetric    string
	DistFamily       string
	BaseThermalCap   float64
	BaseLossCoeff    float64
	BaseRetrofitRate float64
	ControlBenchmark float64
}

// Entity defines one of the 1,020 entities in the Ondol federation.
type Entity struct {
	ID            int
	Code          string
	RoleID        int
	EcoID         int
	ClusterID     int
	IsOldBlock    bool
	InitialLoss   float64
	ThermalCap    float64
	RetrofitPower float64
}

// Registry holds all generated roles, ecosystems, entities, and SoA arrays for fast hot-loop access.
type Registry struct {
	Families   []RoleFamily
	Roles      []Role
	Ecosystems []Ecosystem
	Entities   []Entity
	RoleUsage  []int

	// Struct-of-Arrays (SoA) attributes for zero-alloc all-pairs hot loop.
	EntEco         []uint8
	EntCluster     []uint8
	EntFamily      []uint8
	EntSector      []uint8
	EntIsOld       []uint8
	EntLoss        []float64
	EntCap         []float64
	EntRetPow      []float64
	RouteMatrix    []uint8 // NumEntities * NumEntities flattened directed route kind
}

// Build constructs the complete Ondol registry deterministically at runtime.
func Build() *Registry {
	reg := &Registry{
		Families:    make([]RoleFamily, 0, NumFamilies),
		Roles:       make([]Role, 0, NumRoles),
		Ecosystems:  make([]Ecosystem, 0, NumEcosystems),
		Entities:    make([]Entity, 0, NumEntities),
		RoleUsage:   make([]int, NumRoles),
		EntEco:      make([]uint8, NumEntities),
		EntCluster:  make([]uint8, NumEntities),
		EntFamily:   make([]uint8, NumEntities),
		EntSector:   make([]uint8, NumEntities),
		EntIsOld:    make([]uint8, NumEntities),
		EntLoss:     make([]float64, NumEntities),
		EntCap:      make([]float64, NumEntities),
		EntRetPow:   make([]float64, NumEntities),
		RouteMatrix: make([]uint8, NumEntities*NumEntities),
	}

	familySpecs := []struct {
		code  string
		group string
		auth  int
	}{
		{"BOIL", "source", 3}, {"PUMP", "source", 3}, {"CHPU", "source", 3}, {"WSTE", "source", 2},
		{"PEAK", "source", 3}, {"LOOP", "network", 3}, {"BUFF", "network", 2}, {"SUBS", "network", 3},
		{"PIPE", "network", 2}, {"EXCH", "network", 2}, {"OLDB", "demand", 1}, {"NEWB", "demand", 1},
		{"METR", "monitor", 2}, {"THER", "monitor", 2}, {"LEAK", "monitor", 2}, {"AUDT", "retrofit", 3},
		{"CREW", "retrofit", 2}, {"WALL", "retrofit", 2}, {"GLAZ", "retrofit", 2}, {"ROOF", "retrofit", 2},
		{"GRID", "govern", 3}, {"SUBD", "govern", 3},
	}
	actions := []string{
		"dispatch", "balance", "insulate", "audit", "pressurize",
		"buffer", "glaze", "seal", "forecast", "tariff",
		"subsidize", "reroute", "maintain", "monitor", "schedule",
	}
	for fIdx, fs := range familySpecs {
		reg.Families = append(reg.Families, RoleFamily{
			ID: fIdx, Code: fs.code, DomainGroup: fs.group, BaseAuth: fs.auth,
		})
		for rIdx := 0; rIdx < RolesPerFam; rIdx++ {
			id := fIdx*RolesPerFam + rIdx
			act := actions[(fIdx+rIdx)%len(actions)]
			reg.Roles = append(reg.Roles, Role{
				ID:            id,
				Code:          fmt.Sprintf("ROLE_%03d", id),
				Name:          fmt.Sprintf("%s_%s_%02d", fs.code, act, rIdx),
				FamilyID:      fIdx,
				Jobdesk:       fmt.Sprintf("Execute %s operations in %s tier %d", act, fs.group, rIdx+1),
				Authorization: fmt.Sprintf("AUTH_%s_L%d", fs.code, fs.auth+(rIdx%2)),
				ActionVerb:    act,
			})
		}
	}

	ecoNames := []struct {
		name   string
		sector string
		dist   string
	}{
		{"DistrictLoops", "network", "weibull"},
		{"OldBlocks", "demand", "beta"},
		{"NewBlocks", "demand", "beta"},
		{"HeatPumps", "source", "weibull"},
		{"BoilerPlants", "source", "weibull"},
		{"ThermalBuffers", "network", "gamma"},
		{"ChpUnits", "source", "weibull"},
		{"WasteHeatSources", "source", "gamma"},
		{"Substations", "network", "weibull"},
		{"PipeSegments", "network", "poisson"},
		{"InsulatedWalls", "retrofit", "beta"},
		{"WindowGlaziers", "retrofit", "gamma"},
		{"RoofRetrofitters", "retrofit", "gamma"},
		{"ThermalAuditors", "retrofit", "poisson"},
		{"RetrofitCrews", "retrofit", "gamma"},
		{"MaterialDepots", "retrofit", "poisson"},
		{"SmartMeters", "monitor", "poisson"},
		{"HeatExchangers", "network", "beta"},
		{"ThermostatControls", "monitor", "beta"},
		{"PeakBoilers", "source", "weibull"},
		{"GridOperators", "govern", "categorical"},
		{"TariffDesks", "govern", "categorical"},
		{"SubsidyOffices", "govern", "categorical"},
		{"TenantCouncils", "govern", "categorical"},
		{"HousingTrusts", "govern", "categorical"},
		{"WeatherForecasters", "monitor", "gamma"},
		{"ColdSnapWatchers", "monitor", "poisson"},
		{"LeakDetectors", "monitor", "poisson"},
		{"MaintenanceTeams", "retrofit", "gamma"},
		{"EnergyCooperatives", "govern", "categorical"},
	}

	for eIdx, es := range ecoNames {
		capVal := 48.0 + float64((eIdx*7)%19)*4.2
		lossVal := 0.08 + float64((eIdx*5)%13)*0.018
		retRate := 0.25 + float64((eIdx*3)%11)*0.045
		bench := 120.0 + float64(eIdx)*17.5 + capVal*0.6
		reg.Ecosystems = append(reg.Ecosystems, Ecosystem{
			ID:               eIdx,
			Name:             es.name,
			SectorGroup:      es.sector,
			Goal:             fmt.Sprintf("Optimize %s contribution under winter thermal stress", es.name),
			PrimaryMetric:    fmt.Sprintf("%s_efficiency_index", es.sector),
			DistFamily:       es.dist,
			BaseThermalCap:   capVal,
			BaseLossCoeff:    lossVal,
			BaseRetrofitRate: retRate,
			ControlBenchmark: bench,
		})
	}

	sectorCode := func(s string) uint8 {
		switch s {
		case "source":
			return 0
		case "network":
			return 1
		case "demand":
			return 2
		case "retrofit":
			return 3
		case "monitor":
			return 4
		default:
			return 5 // govern
		}
	}

	for i := 0; i < NumEntities; i++ {
		ecoID := i / EntitiesPerEc
		localIdx := i % EntitiesPerEc
		roleID := (i*7 + ecoID*3) % NumRoles
		// Guarantee full 330 role coverage >= 3x: 1020 = 3*330 + 30
		if i < NumRoles*3 {
			roleID = i % NumRoles
		}
		clusterID := (localIdx + ecoID*3) % NumClusters
		isOld := ecoID == 1 || (ecoID != 2 && clusterID < 4 && localIdx%2 == 0)
		eco := reg.Ecosystems[ecoID]
		loss := eco.BaseLossCoeff * (0.85 + float64(clusterID)*0.04)
		if isOld {
			loss *= 1.35
		}
		capV := eco.BaseThermalCap * (0.80 + float64(localIdx%7)*0.07)
		retP := eco.BaseRetrofitRate * (0.90 + float64(localIdx%5)*0.06)

		ent := Entity{
			ID:            i,
			Code:          fmt.Sprintf("ENT_%04d", i),
			RoleID:        roleID,
			EcoID:         ecoID,
			ClusterID:     clusterID,
			IsOldBlock:    isOld,
			InitialLoss:   loss,
			ThermalCap:    capV,
			RetrofitPower: retP,
		}
		reg.Entities = append(reg.Entities, ent)
		reg.RoleUsage[roleID]++
		reg.EntEco[i] = uint8(ecoID)
		reg.EntCluster[i] = uint8(clusterID)
		reg.EntFamily[i] = uint8(reg.Roles[roleID].FamilyID)
		reg.EntSector[i] = sectorCode(eco.SectorGroup)
		if isOld {
			reg.EntIsOld[i] = 1
		}
		reg.EntLoss[i] = loss
		reg.EntCap[i] = capV
		reg.EntRetPow[i] = retP
	}

	// Build explicit directed federation graph routes (non-hash topology).
	for i := 0; i < NumEntities; i++ {
		si := reg.EntSector[i]
		ci := reg.EntCluster[i]
		for j := 0; j < NumEntities; j++ {
			if i == j {
				continue
			}
			sj := reg.EntSector[j]
			cj := reg.EntCluster[j]
			var rk RouteKind
			switch {
			case (si == 0 && sj == 1) || (si == 1 && sj == 2) || (si == 0 && sj == 2 && ci == cj):
				rk = RouteThermalLoop
			case (si == 3 && sj == 2) || (si == 2 && sj == 3 && ci == cj):
				rk = RouteRetrofitQueue
			case (si == 5 && (sj == 0 || sj == 1)) || (si == 4 && sj == 1 && ci == cj):
				rk = RouteGridCoupling
			case (si == 5 && sj == 2) || (si == 5 && sj == 3 && ci == cj):
				rk = RouteSubsidyLink
			case si == sj && ci == cj && si != 4:
				rk = RouteCapacityConflict
			default:
				rk = RouteNone
			}
			reg.RouteMatrix[i*NumEntities+j] = uint8(rk)
		}
	}

	return reg
}
