package main

// Synthetic constants and factor definitions for Kota Senandika (UrbanNoiseAtlas).
// All geometry, traffic flows, emission levels, occupancy, wind, and costs are synthetic.

const (
	NRoads         = 24
	NFixed         = 8
	NSources       = NRoads + NFixed // 32 total sources
	NReceivers     = 64
	NDistricts     = 4
	NBlocks        = 8
	BlockHours     = 3.0
	TotalHours     = 24.0
	NightHours     = 9.0 // blocks B0 (00-03), B1 (03-06), B7 (21-24)
	NoiseFloorDB   = 35.0
	StudyThreshDB  = 55.0
	MinRoadDistM   = 12.0
	MinFixedDistM  = 15.0
	AirAbsDBPerKm  = 2.5
	MaxWindGainDB  = 2.2
	EqualBudgetCap = 120.0
	CitySizeM      = 2400.0
)

type TrafficProfileSpec struct {
	Idx        int
	Code       string
	Name       string
	BaseScale  float64
	NightRatio float64
	FixedGain  float64
	HeavyFrac  float64
}

var TrafficProfiles = []TrafficProfileSpec{
	{0, "T0", "LowQuiet", 0.60, 0.30, 0.0, 0.08},
	{1, "T1", "BalancedUrban", 1.00, 0.35, 1.5, 0.12},
	{2, "T2", "MorningCommute", 1.25, 0.28, 1.0, 0.14},
	{3, "T3", "EveningPeak", 1.35, 0.42, 2.0, 0.15},
	{4, "T4", "FreightNight", 1.15, 0.85, 3.0, 0.28},
	{5, "T5", "IndustrialSurge", 1.20, 0.55, 6.5, 0.22},
	{6, "T6", "HighArterial", 1.55, 0.40, 2.5, 0.18},
	{7, "T7", "ExtremeLoad", 1.85, 0.50, 5.5, 0.25},
}

type NetworkShapeSpec struct {
	Idx        int
	Code       string
	Name       string
	RingMult   float64
	CentralMul float64
	CrossMult  float64
}

var NetworkShapes = []NetworkShapeSpec{
	{0, "N0", "GridUniform", 1.00, 1.00, 1.00},
	{1, "N1", "RingBypass", 1.45, 0.72, 0.95},
	{2, "N2", "CentralArterial", 0.75, 1.48, 1.05},
	{3, "N3", "DualCorridor", 1.15, 1.22, 0.78},
}

type MitigationSpec struct {
	Idx           int
	Code          string
	Name          string
	CostUnits     float64
	SpeedDeltaKmh float64 // applied to treated speed segments
	SpeedSegments int
	SurfDeltaDB   float64 // applied to treated surface segments
	SurfSegments  int
	BarrierAttDB  float64 // extra screening on barrier corridors
	BarrierCount  int
}

var Mitigations = []MitigationSpec{
	{0, "M0", "Baseline_NoAction", 0.0, 0.0, 0, 0.0, 0, 0.0, 0},
	{1, "M1", "SpeedControl", 120.0, -15.0, 12, 0.0, 0, 0.0, 0},
	{2, "M2", "LowNoiseSurface", 120.0, 0.0, 0, -3.5, 8, 0.0, 0},
	{3, "M3", "CorridorBarrier", 120.0, 0.0, 0, 0.0, 0, 5.5, 6},
	{4, "M4", "CombinedBalanced", 120.0, -12.0, 4, -3.0, 3, 4.5, 2},
}

type OccupancyProfileSpec struct {
	Idx     int
	Code    string
	Name    string
	Weights [NBlocks]float64 // normalized block weights for residential/general receivers
	SchoolW [NBlocks]float64 // school-hour emphasis
}

var OccupancyProfiles = []OccupancyProfileSpec{
	{0, "O0", "ResidentialNightHeavy",
		[NBlocks]float64{0.16, 0.16, 0.10, 0.08, 0.08, 0.11, 0.15, 0.16},
		[NBlocks]float64{0.02, 0.02, 0.24, 0.28, 0.26, 0.12, 0.04, 0.02}},
	{1, "O1", "SchoolDaytimeFocus",
		[NBlocks]float64{0.09, 0.09, 0.16, 0.18, 0.18, 0.14, 0.09, 0.07},
		[NBlocks]float64{0.01, 0.01, 0.28, 0.30, 0.28, 0.09, 0.02, 0.01}},
	{2, "O2", "Mixed24Hour",
		[NBlocks]float64{0.125, 0.125, 0.125, 0.125, 0.125, 0.125, 0.125, 0.125},
		[NBlocks]float64{0.05, 0.05, 0.20, 0.22, 0.22, 0.14, 0.07, 0.05}},
	{3, "O3", "NightShiftHub",
		[NBlocks]float64{0.19, 0.18, 0.08, 0.07, 0.07, 0.10, 0.14, 0.17},
		[NBlocks]float64{0.04, 0.04, 0.22, 0.24, 0.22, 0.12, 0.07, 0.05}},
}

type WindSpec struct {
	Idx  int
	Code string
	Name string
	DirX float64
	DirY float64
	Gain float64
}

var WindConditions = []WindSpec{
	{0, "W0", "Calm", 0.0, 0.0, 0.0},
	{1, "W1", "WestToEast", 1.0, 0.0, MaxWindGainDB},
	{2, "W2", "NorthToSouth", 0.0, -1.0, MaxWindGainDB},
}

type PopWeightSpec struct {
	Idx       int
	Code      string
	Name      string
	DistMults [NDistricts]float64 // D0=SW, D1=NW, D2=NE, D3=SE
}

var PopWeightMaps = []PopWeightSpec{
	{0, "P0", "Uniform", [NDistricts]float64{1.0, 1.0, 1.0, 1.0}},
	{1, "P1", "CentralDense", [NDistricts]float64{1.2, 1.2, 0.8, 0.8}},
	{2, "P2", "WestHeavy", [NDistricts]float64{1.7, 1.5, 0.4, 0.4}},
	{3, "P3", "NorthSchoolCluster", [NDistricts]float64{0.6, 1.7, 1.3, 0.4}},
	{4, "P4", "EastPortWorkers", [NDistricts]float64{0.5, 0.6, 1.6, 1.3}},
	{5, "P5", "SouthSuburb", [NDistricts]float64{1.4, 0.5, 0.5, 1.6}},
	{6, "P6", "RingPeriphery", [NDistricts]float64{1.1, 0.9, 1.1, 0.9}},
	{7, "P7", "PolarizedHighLow", [NDistricts]float64{1.9, 0.4, 1.3, 0.4}},
}

var DistrictNames = [NDistricts]string{"D0_BaratDaya", "D1_BaratLaut", "D2_TimurLaut", "D3_Tenggara"}

var BlockLabels = [NBlocks]string{
	"B0_00-03", "B1_03-06", "B2_06-09", "B3_09-12",
	"B4_12-15", "B5_15-18", "B6_18-21", "B7_21-24",
}

var IsNightBlock = [NBlocks]bool{true, true, false, false, false, false, false, true}
