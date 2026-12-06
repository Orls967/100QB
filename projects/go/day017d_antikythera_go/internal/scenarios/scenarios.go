package scenarios

import "fmt"

const (
	NumDisruptions = 10
	NumLoads       = 9
	NumTariffs     = 5
	NumCaps        = 4
	NumRules       = 6
	NumPolicies    = 9
	TotalScenarios = NumDisruptions * NumLoads * NumTariffs * NumCaps * NumRules * NumPolicies // 97,200
)

// ScenarioSpec defines one point in the 97,200-scenario grid.
type ScenarioSpec struct {
	ID         uint32
	Disruption uint8
	LoadRegime uint8
	Tariff     uint8
	CapLevel   uint8
	Rule       uint8
	Policy     uint8
	Seed       uint64
	IsSentinel bool
}

// Label returns the canonical scenario identifier, e.g., SC_00000.
func (s ScenarioSpec) Label() string {
	return fmt.Sprintf("SC_%05d", s.ID)
}

var DisruptionNames = [NumDisruptions]string{
	"D0_Nominal",
	"D1_HeatWaveCluster",
	"D2_ChillerOutage",
	"D3_TariffSpike",
	"D4_WorkloadBurst",
	"D5_GridOutageBackupDraw",
	"D6_MigrationLinkDegraded",
	"D7_SensorDrift",
	"D8_MaintenanceWindowClash",
	"D9_CompoundHeatTariffOutage",
}

var LoadNames = [NumLoads]string{
	"LOAD_0_LowSteady",
	"LOAD_1_HighSteady",
	"LOAD_2_DailyBatchWave",
	"LOAD_3_ShortSpikes",
	"LOAD_4_RightTailBurst",
	"LOAD_5_LatencyDominant",
	"LOAD_6_BatchDominant",
	"LOAD_7_DelayedPulse",
	"LOAD_8_ClusterCorrelated",
}

var TariffNames = [NumTariffs]string{
	"TARIFF_0_Flat",
	"TARIFF_1_TwoTier",
	"TARIFF_2_ThreeTier",
	"TARIFF_3_ShortSpike",
	"TARIFF_4_ClusterFluct",
}

var CapNames = [NumCaps]string{
	"CAP_0_Tight",
	"CAP_1_Balanced",
	"CAP_2_Buffered",
	"CAP_3_Headroom",
}

var RuleNames = [NumRules]string{
	"RULE_0_LatencyFirst",
	"RULE_1_CostFirst",
	"RULE_2_CoolingFirst",
	"RULE_3_ReliabilityFirst",
	"RULE_4_ThermalAwareMigration",
	"RULE_5_AdaptiveBudgetQueue",
}

var PolicyNames = [NumPolicies]string{
	"POL_0_Control",
	"POL_1_BatchTariffShift",
	"POL_2_RaiseCoolingSetpoint",
	"POL_3_HotHallMigration",
	"POL_4_ThermalPreCooling",
	"POL_5_BackupPeakShaving",
	"POL_6_PredictiveHorizon",
	"POL_7_HeatReuseLoop",
	"POL_8_ShiftPlusPreCool",
}

// CrnKey returns the Common Random Numbers base seed shared across all 9 policies for a given scenario configuration.
func (s ScenarioSpec) CrnKey() uint64 {
	return uint64(s.Disruption)*1000003 +
		uint64(s.LoadRegime)*100003 +
		uint64(s.Tariff)*10007 +
		uint64(s.CapLevel)*1009 +
		uint64(s.Rule)*101 +
		0x51a71f3b9c2d4e11
}

// BuildFullGrid returns all 97,200 scenarios in deterministic order.
func BuildFullGrid() []ScenarioSpec {
	out := make([]ScenarioSpec, 0, TotalScenarios)
	var id uint32
	for d := uint8(0); d < NumDisruptions; d++ {
		for l := uint8(0); l < NumLoads; l++ {
			for t := uint8(0); t < NumTariffs; t++ {
				for c := uint8(0); c < NumCaps; c++ {
					for r := uint8(0); r < NumRules; r++ {
						for p := uint8(0); p < NumPolicies; p++ {
							sp := ScenarioSpec{
								ID:         id,
								Disruption: d,
								LoadRegime: l,
								Tariff:     t,
								CapLevel:   c,
								Rule:       r,
								Policy:     p,
								IsSentinel: (l == 1 || l == 4) && (t == 1 || t == 3) && (c == 1) && (r == 0 || r == 2),
							}
							sp.Seed = sp.CrnKey()
							out = append(out, sp)
							id++
						}
					}
				}
			}
		}
	}
	return out
}

// BuildSmallGrid returns a compact representative subset (360 scenarios) covering all 10 disruptions, 9 policies, and 4 capacity levels.
func BuildSmallGrid() []ScenarioSpec {
	out := make([]ScenarioSpec, 0, 360)
	var id uint32
	for d := uint8(0); d < NumDisruptions; d++ {
		for c := uint8(0); c < NumCaps; c++ {
			l := (d*3 + c) % NumLoads
			t := (d + c*2) % NumTariffs
			r := (d + c) % NumRules
			for p := uint8(0); p < NumPolicies; p++ {
				sp := ScenarioSpec{
					ID:         id,
					Disruption: d,
					LoadRegime: l,
					Tariff:     t,
					CapLevel:   c,
					Rule:       r,
					Policy:     p,
					IsSentinel: c == 1,
				}
				sp.Seed = sp.CrnKey()
				out = append(out, sp)
				id++
			}
		}
	}
	return out
}
