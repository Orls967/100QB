package registry

import (
	"fmt"

	"github.com/Orls967/100QB/go/day017d_antikythera_go/internal/rng"
)

const (
	NumEntities    = 1020
	NumRoles       = 330
	NumFamilies    = 22
	RolesPerFamily = 15
	NumEcosystems  = 30
	EntitiesPerEco = 34
	NumClusters    = 10
	DirectedPairs  = NumEntities * (NumEntities - 1) // 1,039,380
)

// Role defines one of the 330 canonical operational roles across 22 families.
type Role struct {
	ID         int
	Code       string
	FamilyID   int
	FamilyName string
	Name       string
	Jobdesk    string
	AuthLevel  int
	Action     string
}

// EcosystemSpec defines one of the 30 synthetic data-center federation ecosystems.
type EcosystemSpec struct {
	ID            int
	Name          string
	Layer         uint8 // 0=compute, 1=cooling, 2=power, 3=network/migration, 4=control/tenant
	Objective     string
	KeyMetric     string
	RuleCode      string
	BaseCapacity  int64
	CtrlBenchmark float64
	FixtureValue  float64
}

// Entity defines one of the 1,020 synthetic federation entities.
type Entity struct {
	ID          int
	Code        string
	RoleID      int
	EcosystemID int
	ClusterID   int
	AssetTier   uint8
	ComputeCap  float64
	CoolingCap  float64
	ThermalMass float64
	Efficiency  float64
}

// OpEdge represents a directed operational graph link between ecosystems.
type OpEdge struct {
	FromEco int
	ToEco   int
	Route   string
	CapUnit int64
}

// Registry holds all generated roles, ecosystems, entities, and operational graph edges.
type Registry struct {
	Roles      [NumRoles]Role
	Ecosystems [NumEcosystems]EcosystemSpec
	Entities   [NumEntities]Entity
	RoleCounts [NumRoles]int
	OpGraph    []OpEdge
	EcoRoute   [NumEcosystems][NumEcosystems]uint8 // 0=none, 1=power, 2=heat, 3=migration, 4=schedule, 5=tariff
}

var ecosystemNames = [NumEcosystems]string{
	"HyperscaleHalls",
	"EdgeRooms",
	"ColdAisles",
	"BackupPower",
	"ChillerPlants",
	"CoolingTowers",
	"RackRows",
	"ImmersionTanks",
	"AirHandlers",
	"HotAisleContainments",
	"ThermalStorageTanks",
	"PowerDistributionUnits",
	"UPSBanks",
	"GridInterconnects",
	"TariffDesks",
	"WorkloadSchedulers",
	"BatchQueues",
	"LatencySensitiveServices",
	"MigrationLinks",
	"StorageArrays",
	"NetworkSpines",
	"MaintenanceCrews",
	"TemperatureSensors",
	"EnergyAuditors",
	"CapacityPlanners",
	"WaterSupplyLines",
	"HeatReuseLoops",
	"FirmwareRollouts",
	"ColocationTenants",
	"IncidentDesks",
}

var ecosystemLayers = [NumEcosystems]uint8{
	0, 0, 1, 2, 1, 1, 0, 1, 1, 1,
	1, 2, 2, 2, 4, 4, 0, 0, 3, 0,
	3, 4, 4, 4, 4, 1, 1, 4, 4, 4,
}

var familyNames = [NumFamilies]string{
	"ComputeDispatch", "ThermalControl", "ChillerOps", "PowerRouting",
	"BackupGenOps", "TariffSettlement", "QueueBroker", "MigrationCtrl",
	"RackProvision", "ImmersionOps", "AirflowMgmt", "SensorTelemetry",
	"StorageIO", "SpineSwitching", "MaintWindow", "EnergyAudit",
	"CapPlanning", "WaterLoop", "HeatRecovery", "FirmwareDeploy",
	"TenantSLA", "IncidentResp",
}

var roleVerbs = [RolesPerFamily]string{
	"Allocator", "Balancer", "Monitor", "Scheduler", "Guard",
	"Dispatcher", "Optimizer", "Auditor", "Coordinator", "Throttle",
	"Router", "Controller", "Verifier", "Estimator", "Steward",
}

// BuildRegistry deterministically constructs 330 roles, 30 ecosystems, 1,020 entities, and the operational graph.
func BuildRegistry() *Registry {
	reg := &Registry{}
	sm := rng.NewSplitMix64(0x414e54494b595448) // "ANTIKYTH"

	for f := 0; f < NumFamilies; f++ {
		for r := 0; r < RolesPerFamily; r++ {
			id := f*RolesPerFamily + r
			fam := familyNames[f]
			verb := roleVerbs[r]
			reg.Roles[id] = Role{
				ID:         id,
				Code:       fmt.Sprintf("RL%03d", id),
				FamilyID:   f,
				FamilyName: fam,
				Name:       fmt.Sprintf("%s_%s", fam, verb),
				Jobdesk:    fmt.Sprintf("Manage synthetic %s %s operations within S16 federation", fam, verb),
				AuthLevel:  1 + (id % 5),
				Action:     fmt.Sprintf("act_%s_%02d", verb, f),
			}
		}
	}

	for e := 0; e < NumEcosystems; e++ {
		layer := ecosystemLayers[e]
		baseCap := int64(420 + (e%7)*65 + int(layer)*35)
		reg.Ecosystems[e] = EcosystemSpec{
			ID:            e,
			Name:          ecosystemNames[e],
			Layer:         layer,
			Objective:     fmt.Sprintf("Optimize synthetic %s throughput and thermal-cost balance", ecosystemNames[e]),
			KeyMetric:     fmt.Sprintf("eco_%02d_eff_unit", e),
			RuleCode:      fmt.Sprintf("ECO_RULE_%02d", e),
			BaseCapacity:  baseCap,
			CtrlBenchmark: float64(baseCap)*0.82 + float64(e)*1.37,
			FixtureValue:  float64(baseCap)*0.75 + float64(layer)*12.5,
		}
	}

	for i := 0; i < NumEntities; i++ {
		ecoID := i / EntitiesPerEco
		roleID := i % NumRoles
		clusterID := i % NumClusters
		reg.RoleCounts[roleID]++
		u1 := float64(sm.Next()%1000) / 1000.0
		u2 := float64(sm.Next()%1000) / 1000.0
		reg.Entities[i] = Entity{
			ID:          i,
			Code:        fmt.Sprintf("ENT_%04d", i),
			RoleID:      roleID,
			EcosystemID: ecoID,
			ClusterID:   clusterID,
			AssetTier:   uint8(i % 3),
			ComputeCap:  45.0 + u1*40.0 + float64(ecoID%5)*3.0,
			CoolingCap:  40.0 + u2*38.0 + float64(clusterID)*1.5,
			ThermalMass: 120.0 + float64((i*7)%60),
			Efficiency:  0.78 + u1*0.18,
		}
	}

	// Build explicit operational graph (no hash-based topology).
	addEdge := func(from, to int, routeCode uint8, routeName string, capU int64) {
		reg.EcoRoute[from][to] = routeCode
		reg.OpGraph = append(reg.OpGraph, OpEdge{
			FromEco: from,
			ToEco:   to,
			Route:   routeName,
			CapUnit: capU,
		})
	}

	// Power paths: GridInterconnects(13)/BackupPower(3) -> PowerDistributionUnits(11)/UPSBanks(12) -> Halls(0)/Edge(1)/Storage(19)/Racks(6)
	for _, src := range []int{13, 3} {
		for _, mid := range []int{11, 12} {
			addEdge(src, mid, 1, "power_path", 1200)
		}
	}
	for _, mid := range []int{11, 12} {
		for _, dst := range []int{0, 1, 6, 19} {
			addEdge(mid, dst, 1, "power_path", 950)
		}
	}

	// Heat paths: ChillerPlants(4)/CoolingTowers(5)/ThermalStorage(10)/Water(25) -> ColdAisles(2)/AirHandlers(8)/Immersion(7) -> Halls(0)/Edge(1)/HotAisle(9)/HeatReuse(26)
	for _, src := range []int{4, 5, 10, 25} {
		for _, mid := range []int{2, 8, 7} {
			addEdge(src, mid, 2, "heat_path", 1100)
		}
	}
	for _, mid := range []int{2, 8, 7} {
		for _, dst := range []int{0, 1, 6, 9, 26} {
			addEdge(mid, dst, 2, "heat_path", 880)
		}
	}

	// Schedule dependencies: WorkloadSchedulers(15) -> BatchQueues(16)/Latency(17) -> Halls(0)/Edge(1)/Tenants(28)
	for _, q := range []int{16, 17} {
		addEdge(15, q, 4, "schedule_dependency", 1000)
		for _, dst := range []int{0, 1, 28} {
			addEdge(q, dst, 4, "schedule_dependency", 900)
		}
	}

	// Migration links: MigrationLinks(18)/NetworkSpines(20) <-> Halls(0)/Edge(1)/Storage(19)
	for _, lnk := range []int{18, 20} {
		for _, hall := range []int{0, 1, 19} {
			addEdge(hall, lnk, 3, "migration_link", 640)
			addEdge(lnk, hall, 3, "migration_link", 640)
		}
	}
	addEdge(0, 1, 3, "migration_link", 520)
	addEdge(1, 0, 3, "migration_link", 520)

	// Tariff & governance windows: TariffDesks(14)/EnergyAuditors(23)/CapacityPlanners(24) <-> Grid(13)/Schedulers(15)/Sensors(22)/Maint(21)/Firmware(27)/Incident(29)
	for _, gov := range []int{14, 23, 24} {
		for _, tgt := range []int{13, 15, 3, 4, 22, 21, 27, 29} {
			addEdge(gov, tgt, 5, "tariff_window", 700)
			addEdge(tgt, gov, 5, "tariff_window", 700)
		}
	}

	return reg
}
