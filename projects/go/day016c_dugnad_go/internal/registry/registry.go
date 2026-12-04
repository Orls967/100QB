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

// DistKind identifies the synthetic demand/service distribution family of an ecosystem.
type DistKind uint8

const (
	DistCompoundPoisson DistKind = iota
	DistMarkovPoisson
	DistLognormal
	DistGamma
)

// Role defines one of the 330 canonical volunteer roles.
type Role struct {
	ID       uint16
	FamilyID uint8
	Code     string
	Name     string
	Jobdesk  string
	AuthTier uint8
	Action   string
	SkillBit uint32
}

// Ecosystem defines one of the 30 synthetic brigade ecosystems (4 locked + 26 model components).
type Ecosystem struct {
	ID               uint8
	Code             string
	Name             string
	IsCoreS09        bool
	Dist             DistKind
	BaseCallRate     float64
	BatchGeomP       float64
	MarkovP01        float64
	LognormalMu      float64
	LognormalSigma   float64
	GammaShape       float64
	GammaScale       float64
	FatigueSens      float64
	EquipCapacity    int
	InterClusterAidW float64
	BenchmarkTarget  float64
}

// Entity defines one of the 1,020 synthetic brigade/volunteer units.
type Entity struct {
	ID         uint16
	Code       string
	RoleID     uint16
	EcoID      uint8
	ClusterID  uint8
	Tier       uint8 // 0=LocalPost, 1=CoordNode, 2=InterClusterAid
	ShiftGroup uint8 // 0, 1, 2
	BaseCap    int
	SkillMask  uint32
	BaseSpeed  float64
}

// Registry holds the complete deterministic 1,020-entity, 330-role, 30-ecosystem catalog.
type Registry struct {
	Roles      [NumRoles]Role
	Ecosystems [NumEcosystems]Ecosystem
	Entities   [NumEntities]Entity
}

var familyNames = [NumRoleFamily]string{
	"PumpOperator", "HoseCrew", "LadderTech", "SandbagLead",
	"SluiceGuard", "SwiftwaterHelm", "Coxswain", "RopeRigging",
	"TriageLead", "TraumaMedic", "FieldNurse", "LogisticsRunner",
	"CommsRelay", "PowerGenTech", "DroneScout", "NightWatch",
	"ShiftCoordinator", "EquipQuartermaster", "ShelterSteward", "RouteClearance",
	"MutualAidLiaison", "ReserveMobilizer",
}

var lockedEcoNames = [4]string{
	"FireBrigades", "FloodTeams", "RescueBoats", "FirstAidPosts",
}

var extraEcoNames = [26]string{
	"MountainSearchUnits", "RoadClearanceCrews", "PowerLineVolunteers", "ShelterTeams",
	"CommsRelayPosts", "SupplyConvoys", "TriageOutposts", "NightWatchSquads",
	"PumpStations", "LeveePatrols", "IceRescueUnits", "ForestPerimeterCrew",
	"UrbanRubbleTeams", "WaterPurifyPosts", "GeneratorCrews", "AirfieldAuxTeams",
	"BridgeInspectionUnits", "CoastalLookouts", "EvacBusTeams", "HeatwaveCoolingPosts",
	"WinterStormUnits", "LandslideWatch", "RiverCrossingTeams", "DroneReconSquads",
	"FuelDepotGuards", "MutualAidReserves",
}

// Build constructs the deterministic Dugnad registry at runtime.
func Build() *Registry {
	reg := &Registry{}
	for f := 0; f < NumRoleFamily; f++ {
		for s := 0; s < RolesPerFamily; s++ {
			id := f*RolesPerFamily + s
			tier := uint8((f + s) % 3)
			skill := uint32(1) << uint(f%22)
			reg.Roles[id] = Role{
				ID:       uint16(id),
				FamilyID: uint8(f),
				Code:     fmt.Sprintf("ROL_%03d", id),
				Name:     fmt.Sprintf("%s_Tier%d_S%02d", familyNames[f], tier, s),
				Jobdesk:  fmt.Sprintf("Synthetic volunteer duty %s slot %02d tier %d", familyNames[f], s, tier),
				AuthTier: tier,
				Action:   fmt.Sprintf("ACT_%s_%02d", familyNames[f], s),
				SkillBit: skill,
			}
		}
	}

	for e := 0; e < NumEcosystems; e++ {
		var name string
		var isCore bool
		var dist DistKind
		if e < 4 {
			name = lockedEcoNames[e]
			isCore = true
			dist = DistKind(e)
		} else {
			name = extraEcoNames[e-4]
			isCore = false
			dist = DistKind(e % 4)
		}
		fe := float64(e)
		reg.Ecosystems[e] = Ecosystem{
			ID:               uint8(e),
			Code:             fmt.Sprintf("ECO_%02d", e),
			Name:             name,
			IsCoreS09:        isCore,
			Dist:             dist,
			BaseCallRate:     9.5 + 0.45*float64(e%7) + 0.14*fe,
			BatchGeomP:       0.52 + 0.02*float64(e%5),
			MarkovP01:        0.05 + 0.012*float64(e%6),
			LognormalMu:      1.65 + 0.06*float64(e%8),
			LognormalSigma:   0.38 + 0.03*float64(e%4),
			GammaShape:       2.2 + 0.15*float64(e%5),
			GammaScale:       2.4 + 0.25*float64(e%6),
			FatigueSens:      0.90 + 0.05*float64(e%9),
			EquipCapacity:    3 + (e % 4),
			InterClusterAidW: 0.70 + 0.05*float64(e%6),
			BenchmarkTarget:  0.76 + 0.005*fe,
		}
	}

	for i := 0; i < NumEntities; i++ {
		ecoID := uint8(i / EntitiesPerEco)
		localIdx := i % EntitiesPerEco
		roleID := uint16(i % NumRoles)
		clusterID := uint8((i*7 + int(ecoID)) % NumClusters)
		tier := uint8(0)
		if localIdx >= 22 && localIdx < 30 {
			tier = 1
		} else if localIdx >= 30 {
			tier = 2
		}
		shiftGroup := uint8((i + int(ecoID)) % 3)
		skillMask := reg.Roles[roleID].SkillBit | (uint32(1) << uint((int(ecoID)+localIdx)%22))
		baseCap := 1
		if localIdx%5 == 0 {
			baseCap = 2
		}
		reg.Entities[i] = Entity{
			ID:         uint16(i),
			Code:       fmt.Sprintf("ENT_%04d", i),
			RoleID:     roleID,
			EcoID:      ecoID,
			ClusterID:  clusterID,
			Tier:       tier,
			ShiftGroup: shiftGroup,
			BaseCap:    baseCap,
			SkillMask:  skillMask,
			BaseSpeed:  1.0 + 0.08*float64(localIdx%5),
		}
	}
	return reg
}

// Audit validates registry invariants (1020 entities, 330 roles used >=3x, unique jobdesks, 30 ecos x 34).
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
