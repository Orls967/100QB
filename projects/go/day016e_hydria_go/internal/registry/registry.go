package registry

import "fmt"

const (
	NumEntities    = 1020
	NumRoles       = 330
	NumRoleFamily  = 22
	RolesPerFamily = 15
	NumEcosystems  = 30
	EntitiesPerEco = 34
	NumClusters    = 10
	NumSteps       = 630
	NumStages      = 165
	DirectedPairs  = NumEntities * (NumEntities - 1) // 1,039,380
)

// Role defines one of the 330 canonical S11 marine energy roles.
type Role struct {
	ID       uint16
	FamilyID uint8
	Code     string
	Name     string
	Jobdesk  string
	AuthTier uint8
	Action   string
}

// Ecosystem defines one of the 30 synthetic Hydria ecosystems (E00-E29).
type Ecosystem struct {
	ID              uint8
	Code            string
	Name            string
	IsCoreS11       bool
	TidalWeight     float64
	WaveWeight      float64
	CorrosionRate   float64
	ConverterCap    int
	CableCap        int
	BufferCap       int
	LossRate        float64
	BenchmarkTarget float64
}

// Entity defines one of the 1,020 synthetic marine energy/grid assets.
type Entity struct {
	ID         uint16
	Code       string
	RoleID     uint16
	EcoID      uint8
	ClusterID  uint8
	AssetTier  uint8 // 0=Gen(Tidal/Wave), 1=CableLanding, 2=GridBuffer
	BaseCap    int
	CorrSens   float64
	Efficiency float64
}

// Registry holds the complete deterministic 1,020-entity, 330-role, 30-ecosystem catalog.
type Registry struct {
	Roles      [NumRoles]Role
	Ecosystems [NumEcosystems]Ecosystem
	Entities   [NumEntities]Entity
}

var familyNames = [NumRoleFamily]string{
	"ResourceForecaster", "TidalGateOperator", "WaveBuoyTender", "ConverterTech",
	"SubseaCableTech", "SwitchyardLead", "BufferController", "GridDispatcher",
	"CorrosionInspector", "SaltSensorAnalyst", "MaintenancePlanner", "MarineAccessCoord",
	"EnergyAuditor", "LedgerAccountant", "FederationCoord", "MooringRigger",
	"TurbineBalancer", "RampLimiter", "StormProtector", "OutageResponder",
	"SpareQuartermaster", "MeteringVerifier",
}

var ecosystemNames = [NumEcosystems]string{
	"E00_TidalGates", "E01_WaveBuoys", "E02_CableLanding", "E03_GridBuffers",
	"E04_TurbineArrays", "E05_TidalChannelCells", "E06_WaveConverterFloats", "E07_MooringIntegrityNodes",
	"E08_CorrosionInspectionPools", "E09_SaltExposureSensors", "E10_SubseaCableSegments", "E11_CableSwitchyards",
	"E12_ConverterStations", "E13_BatteryStorageBanks", "E14_FlywheelBuffers", "E15_ReserveStorageCells",
	"E16_GridDispatchDesks", "E17_CurtailmentBuffers", "E18_PowerForecastCells", "E19_MarineAccessWindows",
	"E20_MaintenanceDocks", "E21_SpareModuleDepots", "E22_TideGaugeArrays", "E23_WaveSpectrumCells",
	"E24_ExportMeteringNodes", "E25_LoadBalancingPools", "E26_StormProtectionCells", "E27_CorrosionLedgerUnits",
	"E28_OutageRecoveryTeams", "E29_EnergyAuditLabs",
}

// Build constructs the deterministic 330-role, 30-ecosystem, 1,020-entity S11 registry.
func Build() *Registry {
	reg := &Registry{}
	for f := 0; f < NumRoleFamily; f++ {
		for s := 0; s < RolesPerFamily; s++ {
			id := f*RolesPerFamily + s
			tier := uint8((f + s) % 3)
			reg.Roles[id] = Role{
				ID:       uint16(id),
				FamilyID: uint8(f),
				Code:     fmt.Sprintf("ROL_%03d", id),
				Name:     fmt.Sprintf("%s_T%d_S%02d", familyNames[f], tier, s),
				Jobdesk:  fmt.Sprintf("S11 synthetic %s duty slot %02d tier %d", familyNames[f], s, tier),
				AuthTier: tier,
				Action:   fmt.Sprintf("ACT_%s_%02d", familyNames[f], s),
			}
		}
	}

	for e := 0; e < NumEcosystems; e++ {
		fe := float64(e)
		reg.Ecosystems[e] = Ecosystem{
			ID:              uint8(e),
			Code:            fmt.Sprintf("ECO_%02d", e),
			Name:            ecosystemNames[e],
			IsCoreS11:       e < 4,
			TidalWeight:     0.45 + 0.04*float64(e%6),
			WaveWeight:      0.40 + 0.05*float64((e+2)%6),
			CorrosionRate:   0.22 + 0.02*float64(e%8),
			ConverterCap:    18 + (e % 5)*2,
			CableCap:        14 + (e % 4)*2,
			BufferCap:       14 + (e % 6)*2,
			LossRate:        0.04 + 0.005*float64(e%6),
			BenchmarkTarget: 0.72 + 0.005*fe,
		}
	}

	for i := 0; i < NumEntities; i++ {
		ecoID := uint8(i / EntitiesPerEco)
		localIdx := i % EntitiesPerEco
		roleID := uint16(i % NumRoles)
		clusterID := uint8((i*3 + int(ecoID)) % NumClusters)
		tier := uint8(0) // Gen
		if localIdx >= 18 && localIdx < 26 {
			tier = 1 // CableLanding
		} else if localIdx >= 26 {
			tier = 2 // GridBuffer
		}
		reg.Entities[i] = Entity{
			ID:         uint16(i),
			Code:       fmt.Sprintf("ENT_%04d", i),
			RoleID:     roleID,
			EcoID:      ecoID,
			ClusterID:  clusterID,
			AssetTier:  tier,
			BaseCap:    1 + (localIdx % 2),
			CorrSens:   0.80 + 0.06*float64(localIdx%6),
			Efficiency: 0.86 + 0.02*float64(localIdx%5),
		}
	}
	return reg
}

// Audit validates registry invariants.
func Audit(reg *Registry) (unusedRoles int, minRoleCount int, dupJobdesks int, ecoMismatch int) {
	var roleCounts [NumRoles]int
	var ecoCounts [NumEcosystems]int
	seenJob := make(map[string]struct{}, NumRoles)
	for i := 0; i < NumRoles; i++ {
		if _, ok := seenJob[reg.Roles[i].Jobdesk]; ok {
			dupJobdesks++
		}
		seenJob[reg.Roles[i].Jobdesk] = struct{}{}
	}
	for i := 0; i < NumEntities; i++ {
		roleCounts[reg.Entities[i].RoleID]++
		ecoCounts[reg.Entities[i].EcoID]++
	}
	minRoleCount = NumEntities
	for i := 0; i < NumRoles; i++ {
		if roleCounts[i] == 0 {
			unusedRoles++
		}
		if roleCounts[i] < minRoleCount {
			minRoleCount = roleCounts[i]
		}
	}
	for e := 0; e < NumEcosystems; e++ {
		if ecoCounts[e] != EntitiesPerEco {
			ecoMismatch++
		}
	}
	return unusedRoles, minRoleCount, dupJobdesks, ecoMismatch
}
