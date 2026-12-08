package registry

import (
	"fmt"
	"math"
)

// Locked 11e15 dimensions for Bottega (S34).
const (
	NumEntities    = 1020
	NumRoles       = 330
	NumFamilies    = 22
	RolesPerFamily = 15
	NumEcosystems  = 30
	EntitiesPerEco = 34
	NumClusters    = 10
	NumTimeSteps   = 630
	SeasonLength   = 210
	NumStages      = 165
	DirectedPairs  = NumEntities * (NumEntities - 1) // 1,039,380
)

// GraphEdgeKind classifies directed process routes between ecosystems.
type GraphEdgeKind uint8

const (
	EdgeNoProcessRoute GraphEdgeKind = iota
	EdgeSeatRoute
	EdgeSharedMentor
	EdgeSkillLink
	EdgePlacementLink
	EdgeCapacityConflict
)

// EdgeKindNames maps GraphEdgeKind to canonical audit strings.
var EdgeKindNames = [6]string{
	"no_process_route",
	"seat_route",
	"shared_mentor",
	"skill_link",
	"placement_link",
	"capacity_conflict",
}

// Role describes one of the 330 canonical roles (22 families x 15).
type Role struct {
	ID            int
	Code          string
	FamilyID      int
	FamilyName    string
	Name          string
	Jobdesk       string
	Authorization string
	Action        string
}

// EcosystemMeta holds structural metadata for one of the 30 ecosystems.
type EcosystemMeta struct {
	ID        int
	Name      string
	ClusterID int
	Category  uint8 // 0=SeatHost, 1=MentorCert, 2=SupplyFund, 3=Matching, 4=SupportTurnover
	BaseSeats int
	BaseHours int
	WageIndex float64
}

// Entity represents one of the 1,020 federated entities (ENT_0000..ENT_1019).
type Entity struct {
	ID          int
	Code        string
	RoleID      int
	EcosystemID int
	ClusterID   int
	SkillInit   float64
	SeatCap     float64
	MentorCap   float64
	WageSignal  float64
	ReferralW   float64
}

// Registry holds the complete runtime-generated federation registry and explicit EcoGraph.
type Registry struct {
	Roles      [NumRoles]Role
	Ecosystems [NumEcosystems]EcosystemMeta
	Entities   [NumEntities]Entity
	RoleCounts [NumRoles]int
	EcoCounts  [NumEcosystems]int
	EcoGraph   [NumEcosystems * NumEcosystems]GraphEdgeKind
}

var familyNames = [NumFamilies]string{
	"WorkshopLead", "AgrarianLead", "ClinicalLead", "OfficeLead",
	"MasterMentor", "SkillAssessor", "VocationalTutor", "ContractClerk",
	"StipendOfficer", "SubsidyAnalyst", "SectorPlanner", "HiringAgent",
	"FairCoordinator", "CareerAdvisor", "PlacementOfficer", "RegistryClerk",
	"CurriculumLead", "ToolCustodian", "SafetyAuditor", "HousingSteward",
	"TransitSteward", "RetentionCoach",
}

var roleVerbs = [RolesPerFamily]string{
	"intake", "screen", "allocate", "schedule", "mentor",
	"coach", "evaluate", "certify", "place", "transfer",
	"audit", "subsidize", "retain", "forecast", "reconcile",
}

var ecoNames = [NumEcosystems]string{
	"WorkshopApprentices", "FarmApprentices", "ClinicApprentices", "OfficeApprentices",
	"MentorPools", "SkillCertifiers", "VocationalSchools", "ApprenticeContracts",
	"StipendFunds", "WageSubsidies", "SectorBoards", "HiringDesks",
	"JobFairs", "CareerCounselors", "PlacementOffices", "LaborRegistries",
	"TrainingCurricula", "ToolLibraries", "WorkplaceSafetyInspectors", "TraineeHousing",
	"TransportPasses", "ChildcareSupport", "LanguageClasses", "RecruitmentAgents",
	"EmployerAssociations", "AlumniNetworks", "DemandForecasters", "PayrollDesks",
	"DropoutCounselors", "ProbationReviewers",
}

// Deterministic cluster assignment for each of the 30 ecosystems (clusters 0..9).
var ecoClusters = [NumEcosystems]int{
	1, 0, 2, 3, // Workshop->1, Farm->0, Clinic->2, Office->3
	4, 4, 5, 1, // MentorPools->4, SkillCertifiers->4, VocationalSchools->5, ApprenticeContracts->1
	6, 6, 6, 8, // StipendFunds->6, WageSubsidies->6, SectorBoards->6, HiringDesks->8
	7, 5, 8, 7, // JobFairs->7, CareerCounselors->5, PlacementOffices->8, LaborRegistries->7
	4, 0, 1, 9, // TrainingCurricula->4, ToolLibraries->0, WorkplaceSafetyInspectors->1, TraineeHousing->9
	9, 2, 3, 7, // TransportPasses->9, ChildcareSupport->2, LanguageClasses->3, RecruitmentAgents->7
	9, 5, 0, 3, // EmployerAssociations->9, AlumniNetworks->5, DemandForecasters->0, PayrollDesks->3
	2, 8, // DropoutCounselors->2, ProbationReviewers->8
}

// Category: 0=SeatHost, 1=MentorCert, 2=SupplyFund, 3=Matching, 4=SupportTurnover
var ecoCategories = [NumEcosystems]uint8{
	0, 0, 0, 0,
	1, 1, 2, 0,
	2, 2, 2, 0,
	3, 3, 4, 3,
	1, 0, 0, 0,
	4, 4, 4, 3,
	0, 2, 2, 4,
	4, 4,
}

// Build constructs the 1,020-entity, 330-role, 30-ecosystem registry from compact rules.
func Build() *Registry {
	reg := &Registry{}

	for f := 0; f < NumFamilies; f++ {
		for r := 0; r < RolesPerFamily; r++ {
			id := f*RolesPerFamily + r
			reg.Roles[id] = Role{
				ID:            id,
				Code:          fmt.Sprintf("ROLE_%03d", id),
				FamilyID:      f,
				FamilyName:    familyNames[f],
				Name:          fmt.Sprintf("%s_%s_%02d", familyNames[f], roleVerbs[r], r+1),
				Jobdesk:       fmt.Sprintf("Execute %s workflow for %s unit #%02d", roleVerbs[r], familyNames[f], r+1),
				Authorization: fmt.Sprintf("AUTH_%s_L%d", familyNames[f], (r%3)+1),
				Action:        roleVerbs[r],
			}
		}
	}

	for e := 0; e < NumEcosystems; e++ {
		reg.Ecosystems[e] = EcosystemMeta{
			ID:        e,
			Name:      ecoNames[e],
			ClusterID: ecoClusters[e],
			Category:  ecoCategories[e],
			BaseSeats: 16 + (e%7)*3 + (ecoClusters[e] % 4),
			BaseHours: 36 + (e%5)*8 + (ecoClusters[e] % 3)*4,
			WageIndex: 0.85 + 0.04*float64(e%8) + 0.03*float64(ecoClusters[e]%3),
		}
	}

	for i := 0; i < NumEntities; i++ {
		ecoID := i / EntitiesPerEco
		localIdx := i % EntitiesPerEco
		roleID := i % NumRoles
		clID := reg.Ecosystems[ecoID].ClusterID

		phase := float64((i*7 + ecoID*13) % 29)
		skillInit := 0.25 + 0.022*phase
		seatCap := float64(reg.Ecosystems[ecoID].BaseSeats) * (0.80 + 0.015*float64(localIdx%11))
		mentorCap := float64(reg.Ecosystems[ecoID].BaseHours) * (0.78 + 0.018*float64((localIdx+3)%13))
		wageSig := reg.Ecosystems[ecoID].WageIndex * (0.92 + 0.01*float64(localIdx%9))
		refW := 0.15 + 0.55*math.Abs(math.Sin(float64(i+1)*0.17))

		reg.Entities[i] = Entity{
			ID:          i,
			Code:        fmt.Sprintf("ENT_%04d", i),
			RoleID:      roleID,
			EcosystemID: ecoID,
			ClusterID:   clID,
			SkillInit:   skillInit,
			SeatCap:     seatCap,
			MentorCap:   mentorCap,
			WageSignal:  wageSig,
			ReferralW:   refW,
		}
		reg.RoleCounts[roleID]++
		reg.EcoCounts[ecoID]++
	}

	buildExplicitGraph(reg)
	return reg
}

func buildExplicitGraph(reg *Registry) {
	for u := 0; u < NumEcosystems; u++ {
		for v := 0; v < NumEcosystems; v++ {
			if u == v {
				reg.EcoGraph[u*NumEcosystems+v] = EdgeCapacityConflict
				continue
			}
			cu := reg.Ecosystems[u].Category
			cv := reg.Ecosystems[v].Category
			clu := reg.Ecosystems[u].ClusterID
			clv := reg.Ecosystems[v].ClusterID

			var kind GraphEdgeKind
			switch {
			case (cu == 2 || cu == 3) && cv == 0:
				kind = EdgeSeatRoute
			case cu == 0 && cv == 1:
				kind = EdgeSharedMentor
			case cu == 1 && (cv == 0 || cv == 4):
				kind = EdgeSkillLink
			case (cu == 0 || cu == 4) && cv == 4:
				kind = EdgePlacementLink
			case clu == clv:
				kind = EdgeCapacityConflict
			default:
				kind = EdgeNoProcessRoute
			}
			reg.EcoGraph[u*NumEcosystems+v] = kind
		}
	}
}
