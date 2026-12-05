// Package registry builds the 30 mining/closure ecosystems (4 locked + 26 synthetic),
// 330 canonical roles (22 families x 15), 1020 unique entities, and 10 operational
// facility clusters with explicit process and drainage connectivity.
package registry

import "fmt"

const (
	NumEntities     = 1020
	NumEcosystems   = 30
	EntitiesPerEco  = 34
	NumRoleFamilies = 22
	RolesPerFamily  = 15
	NumRoles        = 330
	NumClusters     = 10
)

type DistKind int

const (
	DistLognormal DistKind = iota
	DistGamma
	DistBeta
	DistPoisson
	DistCategorical
)

type EcosystemSpec struct {
	ID                  int
	Code                string
	ProcessTier         int // 0=extraction/wash, 1=tailings storage, 2=seepage/treatment, 3=closure/reclaim/assurance
	Dist                DistKind
	ParamA              float64
	ParamB              float64
	BaseTailingsUnit    int64
	BaseSeepageUnit     int64
	BaseAssuranceCredit int64
	TailingsGenRate     float64
	SeepageGenRate      float64
	TreatmentCapWeight  float64
	ClosureWorkWeight   float64
	TargetStock         float64
	Objective           string
	PrimaryMetric       string
}

type RoleSpec struct {
	ID            int
	Code          string
	FamilyID      int
	FamilyName    string
	Name          string
	Jobdesk       string
	Authorization string
	Action        string
}

type EntitySpec struct {
	ID                     int
	Code                   string
	EcosystemID            int
	RoleID                 int
	ClusterID              int
	Tier                   int
	IsProtectedSeepageNode bool
	IsDownstreamNeighbor   bool
	IsHighPriorityClosure  bool
	InitialTailingsUnit    int64
	InitialSeepageUnit     int64
	InitialAssuranceUnit   int64
	ObligationCreditUnit   int64
	FacilityCapUnit        int64
}

type ClusterGraph struct {
	ID                  int
	Code                string
	Neighbors           []int
	DownstreamDrainage  []int
	ProcessConnected    [NumClusters]bool
	DrainageConnected   [NumClusters]bool
	PathDistance        [NumClusters]int
	SeepagePulseWeight  float64
}

type Registry struct {
	Ecosystems      []EcosystemSpec
	Roles           []RoleSpec
	Entities        []EntitySpec
	Clusters        []ClusterGraph
	RoleUsageCounts []int
}

var familyNames = [NumRoleFamilies]string{
	"PitClosureLead",
	"TailingDamEngineer",
	"WashPlantDispatcher",
	"SeepageDrainKeeper",
	"WaterTreatmentOperator",
	"EffluentVerifier",
	"CoverStockpileManager",
	"CappingCrewLead",
	"RevegetationSpecialist",
	"SlopeStabilityAuditor",
	"DiversionChannelKeeper",
	"StormwaterPondOperator",
	"PermitMilestoneClerk",
	"AssuranceTrustOfficer",
	"BondReviewPanelist",
	"IndependentInspector",
	"StewardshipMonitor",
	"ReprocessingOperator",
	"EmergencyPondController",
	"ClosureCostAuditor",
	"PoreWaterAnalyst",
	"MonitoringRouteLead",
}

var authorizations = [5]string{
	"tailings_routing_auth",
	"seepage_treatment_auth",
	"closure_milestone_auth",
	"bond_release_auth",
	"independent_verify_auth",
}

var actions = [6]string{
	"route_tailings",
	"collect_seepage",
	"treat_effluent",
	"advance_capping",
	"verify_milestone",
	"release_bond",
}

func BuildEcosystems() []EcosystemSpec {
	type ecoDef struct {
		code   string
		tier   int
		dist   DistKind
		pa, pb float64
		tail   int64
		seep   int64
		cred   int64
		tGen   float64
		sGen   float64
		tCap   float64
		cWork  float64
		target float64
		obj    string
		metric string
	}
	defs := [NumEcosystems]ecoDef{
		{"OpenPits", 0, DistGamma, 3.2, 24.0, 960, 310, 1200, 0.42, 0.22, 0.25, 0.85, 820, "Stabilize pit walls and phase closure", "closure_stage_completion_ratio"},
		{"TailingDams", 1, DistLognormal, 5.4, 0.45, 1850, 520, 1650, 0.14, 0.36, 0.40, 0.72, 1520, "Contain tailings mass and curb seepage", "tailings_stock_unit"},
		{"WashPlants", 0, DistGamma, 3.8, 28.0, 740, 410, 980, 0.68, 0.34, 0.32, 0.65, 680, "Route wash residue safely to dams", "generated_tailings_unit"},
		{"ReclaimedLands", 3, DistBeta, 4.4, 1.7, 220, 140, 1420, 0.02, 0.08, 0.55, 0.92, 210, "Sustain vegetation cover and stewardship", "reclamation_cover_unit"},
		{"PitClosureCells", 3, DistBeta, 3.8, 2.0, 620, 240, 1180, 0.10, 0.16, 0.45, 0.88, 560, "Execute staged pit backfilling and cap", "closure_stage_completion_ratio"},
		{"TailingsBeachZones", 1, DistLognormal, 5.1, 0.40, 1340, 390, 1120, 0.10, 0.30, 0.36, 0.70, 1200, "Dewater beaches prior to capping", "secured_removed_tailings_unit"},
		{"TailingsPoreWaterStores", 2, DistLognormal, 5.0, 0.48, 580, 760, 920, 0.04, 0.52, 0.48, 0.55, 540, "Drain pore water to collection drains", "generated_seepage_unit"},
		{"SeepageCollectionDrains", 2, DistGamma, 3.4, 26.0, 260, 820, 880, 0.02, 0.28, 0.78, 0.60, 250, "Intercept basal seepage before leakage", "uncontrolled_leakage_unit"},
		{"SeepageMonitoringWells", 2, DistPoisson, 6.0, 1.0, 180, 320, 760, 0.01, 0.12, 0.50, 0.68, 175, "Detect plume excursion across clusters", "uncontrolled_leakage_unit"},
		{"WaterTreatmentCells", 2, DistGamma, 4.0, 30.0, 240, 890, 1060, 0.02, 0.14, 0.95, 0.62, 230, "Treat collected seepage to effluent spec", "treated_seepage_unit"},
		{"EffluentVerificationStations", 3, DistPoisson, 7.2, 1.0, 150, 280, 840, 0.01, 0.08, 0.62, 0.74, 145, "Verify treated effluent compliance", "treated_seepage_unit"},
		{"CoverMaterialStockpiles", 3, DistGamma, 3.1, 22.0, 380, 170, 910, 0.04, 0.10, 0.40, 0.86, 360, "Supply clay/topsoil for capping fronts", "reclamation_cover_unit"},
		{"CappingWorkfronts", 3, DistBeta, 3.5, 2.1, 440, 220, 1080, 0.05, 0.14, 0.52, 0.90, 410, "Place low-permeability cap layers", "closure_stage_completion_ratio"},
		{"RevegetationPlots", 3, DistBeta, 4.1, 1.8, 280, 160, 1140, 0.02, 0.10, 0.58, 0.89, 270, "Establish native cover on capped cells", "reclamation_cover_unit"},
		{"SlopeStabilityCells", 1, DistBeta, 4.6, 1.5, 890, 340, 1260, 0.08, 0.24, 0.44, 0.78, 820, "Maintain geotechnical dam slope factor", "uncontrolled_release_tailings_unit"},
		{"DiversionChannels", 2, DistGamma, 3.0, 20.0, 210, 460, 820, 0.02, 0.18, 0.72, 0.64, 200, "Divert clean runoff away from dams", "generated_seepage_unit"},
		{"StormwaterContactPonds", 2, DistLognormal, 4.9, 0.44, 340, 720, 940, 0.03, 0.32, 0.76, 0.58, 320, "Buffer contact stormwater surges", "uncontrolled_leakage_unit"},
		{"NonContactWaterChannels", 2, DistGamma, 2.8, 18.0, 140, 220, 720, 0.01, 0.07, 0.68, 0.62, 138, "Preserve clean bypass hydrology", "treated_seepage_unit"},
		{"ClosureWorkCrews", 3, DistPoisson, 8.0, 1.0, 310, 190, 1160, 0.03, 0.11, 0.48, 0.96, 295, "Provide labor capacity for closure tasks", "closure_work_wait_tick"},
		{"PermitMilestoneDesks", 3, DistCategorical, 3.0, 1.5, 160, 130, 1280, 0.01, 0.06, 0.42, 0.82, 155, "Audit stage prerequisites before release", "released_bond_credit_unit"},
		{"AssuranceFundTrusts", 3, DistGamma, 3.6, 35.0, 190, 150, 1950, 0.01, 0.05, 0.50, 0.80, 185, "Hold closure financial assurance credits", "assurance_contribution_credit_unit"},
		{"BondReviewPanels", 3, DistPoisson, 6.5, 1.0, 170, 140, 1540, 0.01, 0.06, 0.46, 0.78, 165, "Approve bond release after verification", "released_bond_credit_unit"},
		{"IndependentInspectors", 3, DistPoisson, 6.8, 1.0, 155, 135, 1320, 0.01, 0.05, 0.44, 0.84, 150, "Conduct third-party milestone checks", "closure_work_wait_tick"},
		{"LongTermMonitoringRoutes", 3, DistCategorical, 2.8, 1.6, 200, 180, 1100, 0.02, 0.09, 0.52, 0.76, 195, "Track post-closure seepage stability", "closure_stage_completion_ratio"},
		{"ReclamationMaterialYards", 3, DistGamma, 3.3, 24.0, 360, 185, 960, 0.04, 0.12, 0.45, 0.85, 345, "Stage rockfill and soil cover materials", "reclamation_cover_unit"},
		{"WashResidueCells", 0, DistLognormal, 5.2, 0.42, 820, 440, 990, 0.56, 0.38, 0.34, 0.66, 760, "Hold fine wash-plant slurry before routing", "generated_tailings_unit"},
		{"TailingsReprocessingLines", 1, DistGamma, 3.5, 25.0, 690, 330, 1150, 0.18, 0.22, 0.42, 0.75, 640, "Recover reclaimable tailings volume", "secured_removed_tailings_unit"},
		{"EmergencyStoragePonds", 2, DistLognormal, 5.1, 0.50, 480, 680, 1020, 0.03, 0.26, 0.82, 0.56, 455, "Absorb overflow when treatment bottlenecks", "uncontrolled_leakage_unit"},
		{"ClosureCostAuditors", 3, DistCategorical, 3.2, 1.4, 175, 145, 1480, 0.01, 0.06, 0.45, 0.80, 170, "Track spending vs unfunded obligations", "unfunded_obligation_credit_unit"},
		{"PostClosureStewardshipDesks", 3, DistBeta, 4.3, 1.6, 230, 165, 1380, 0.02, 0.08, 0.56, 0.87, 220, "Maintain long-term post-closure oversight", "closure_stage_completion_ratio"},
	}

	out := make([]EcosystemSpec, NumEcosystems)
	for i, d := range defs {
		out[i] = EcosystemSpec{
			ID:                  i,
			Code:                d.code,
			ProcessTier:         d.tier,
			Dist:                d.dist,
			ParamA:              d.pa,
			ParamB:              d.pb,
			BaseTailingsUnit:    d.tail,
			BaseSeepageUnit:     d.seep,
			BaseAssuranceCredit: d.cred,
			TailingsGenRate:     d.tGen,
			SeepageGenRate:      d.sGen,
			TreatmentCapWeight:  d.tCap,
			ClosureWorkWeight:   d.cWork,
			TargetStock:         d.target,
			Objective:           d.obj,
			PrimaryMetric:       d.metric,
		}
	}
	return out
}

func BuildRoles() []RoleSpec {
	roles := make([]RoleSpec, 0, NumRoles)
	for fam := 0; fam < NumRoleFamilies; fam++ {
		fName := familyNames[fam]
		for sub := 0; sub < RolesPerFamily; sub++ {
			id := fam*RolesPerFamily + sub
			auth := authorizations[(fam+sub)%len(authorizations)]
			act := actions[(fam*3+sub)%len(actions)]
			roles = append(roles, RoleSpec{
				ID:            id,
				Code:          fmt.Sprintf("ROLE_%03d", id),
				FamilyID:      fam,
				FamilyName:    fName,
				Name:          fmt.Sprintf("%s_%02d", fName, sub+1),
				Jobdesk:       fmt.Sprintf("Execute %s protocol #%02d in %s (%s)", act, sub+1, fName, auth),
				Authorization: auth,
				Action:        act,
			})
		}
	}
	return roles
}

func BuildClusters() []ClusterGraph {
	clusters := make([]ClusterGraph, NumClusters)
	for cid := 0; cid < NumClusters; cid++ {
		var neigh, down []int
		if cid > 0 {
			neigh = append(neigh, cid-1)
		}
		if cid+1 < NumClusters {
			neigh = append(neigh, cid+1)
			down = append(down, cid+1)
		}
		cross := (cid + 3) % NumClusters
		if cross != cid && cross != cid-1 && cross != cid+1 {
			neigh = append(neigh, cross)
		}
		if cid+2 < NumClusters && cid%2 == 0 {
			down = append(down, cid+2)
		}

		var procConn, drainConn [NumClusters]bool
		var dist [NumClusters]int
		for other := 0; other < NumClusters; other++ {
			d := cid - other
			if d < 0 {
				d = -d
			}
			for _, nb := range neigh {
				if nb == other && d > 1 {
					d = 1
				}
			}
			dist[other] = d
			procConn[other] = cid == other || d <= 2
			drainConn[other] = cid == other || other == cid+1
			for _, dn := range down {
				if dn == other {
					drainConn[other] = true
				}
			}
		}

		clusters[cid] = ClusterGraph{
			ID:                 cid,
			Code:               fmt.Sprintf("CL_%d", cid),
			Neighbors:          neigh,
			DownstreamDrainage: down,
			ProcessConnected:   procConn,
			DrainageConnected:  drainConn,
			PathDistance:       dist,
			SeepagePulseWeight: 0.86 + 0.05*float64(cid%5),
		}
	}
	return clusters
}

func BuildRegistry() Registry {
	ecosystems := BuildEcosystems()
	roles := BuildRoles()
	clusters := BuildClusters()
	entities := make([]EntitySpec, 0, NumEntities)
	roleCounts := make([]int, NumRoles)

	for id := 0; id < NumEntities; id++ {
		ecoID := id / EntitiesPerEco
		local := id % EntitiesPerEco
		// 17 is coprime to 330 -> every role used >= 3 times
		roleID := (id * 17) % NumRoles
		clusterID := (local + ecoID*3) % NumClusters
		roleCounts[roleID]++

		eco := ecosystems[ecoID]
		tier := eco.ProcessTier
		jitter := int64(local%5) - 2
		tail := eco.BaseTailingsUnit + jitter*18
		if tail < 50 {
			tail = 50
		}
		seep := eco.BaseSeepageUnit + jitter*12
		if seep < 40 {
			seep = 40
		}
		cred := eco.BaseAssuranceCredit + jitter*25
		if cred < 200 {
			cred = 200
		}
		oblig := cred + 350 + int64(tier)*80
		capUnit := 100 + int64(local%4)*20

		entities = append(entities, EntitySpec{
			ID:                     id,
			Code:                   fmt.Sprintf("ENT_%04d", id),
			EcosystemID:            ecoID,
			RoleID:                 roleID,
			ClusterID:              clusterID,
			Tier:                   tier,
			IsProtectedSeepageNode: clusterID >= 2 && clusterID <= 4 && tier <= 2,
			IsDownstreamNeighbor:   (clusterID == 1 || clusterID == 5) && tier >= 1,
			IsHighPriorityClosure:  tier == 0 || tier == 1,
			InitialTailingsUnit:    tail,
			InitialSeepageUnit:     seep,
			InitialAssuranceUnit:   cred,
			ObligationCreditUnit:   oblig,
			FacilityCapUnit:        capUnit,
		})
	}

	return Registry{
		Ecosystems:      ecosystems,
		Roles:           roles,
		Entities:        entities,
		Clusters:        clusters,
		RoleUsageCounts: roleCounts,
	}
}
