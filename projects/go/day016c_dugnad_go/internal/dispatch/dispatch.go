package dispatch

import (
	"math"

	"github.com/Orls967/100QB/go/day016c_dugnad_go/internal/registry"
	"github.com/Orls967/100QB/go/day016c_dugnad_go/internal/rng"
)

// Disruption defines one of the 10 synthetic disruption profiles (D0-D9).
type Disruption struct {
	ID            uint8
	Code          string
	Magnitude     float64
	Duration      int
	StartStep     int
	ClusterSpan   int
	RoutePenalty  float64
	CommPenalty   float64
	EquipMult     float64
	WaterMult     float64
	InitFatigue   float64
	HandoverAbs   bool
	ShiftCapDrop  float64
}

// Disruptions holds the 10 locked synthetic disruption profiles.
var Disruptions = [10]Disruption{
	{0, "D0_Nominal", 1.00, 0, 0, 0, 0.0, 0.0, 1.00, 1.00, 0.08, false, 0.0},
	{1, "D1_LocalShortBurst", 2.25, 45, 120, 2, 0.5, 0.0, 1.00, 1.00, 0.10, false, 0.0},
	{2, "D2_ProlongedModerate", 1.45, 240, 90, 5, 0.8, 0.2, 0.95, 1.00, 0.12, false, 0.0},
	{3, "D3_CrossClusterBurst", 2.40, 90, 180, 10, 1.2, 0.4, 0.90, 0.95, 0.12, false, 0.0},
	{4, "D4_ShiftHandoverAbsence", 1.20, 180, 100, 10, 0.0, 0.0, 1.00, 1.00, 0.14, true, 0.35},
	{5, "D5_RouteDisruption", 1.15, 150, 150, 6, 6.5, 0.3, 1.00, 1.00, 0.10, false, 0.0},
	{6, "D6_CommDisruption", 1.20, 120, 210, 8, 1.5, 4.0, 1.00, 1.00, 0.10, false, 0.0},
	{7, "D7_EquipmentShortage", 1.10, 210, 130, 10, 0.4, 0.0, 0.60, 1.00, 0.12, false, 0.0},
	{8, "D8_WaterTeamDrop", 1.30, 180, 160, 10, 0.6, 0.0, 0.90, 0.50, 0.12, false, 0.0},
	{9, "D9_HighBaselineFatigueCombo", 1.70, 160, 80, 10, 2.0, 1.2, 0.85, 0.85, 0.42, true, 0.20},
}

// ArrivalRegime defines one of the 5 correlated arrival/concurrency regimes (A0-A4).
type ArrivalRegime struct {
	ID         uint8
	Code       string
	RateMult   float64
	MarkovP01  float64
	MarkovP10  float64
	SurgeMult  float64
}

// ArrivalRegimes holds the 5 locked arrival regimes.
var ArrivalRegimes = [5]ArrivalRegime{
	{0, "A0_Calm", 0.75, 0.04, 0.35, 1.40},
	{1, "A1_Light", 0.95, 0.08, 0.30, 1.60},
	{2, "A2_Moderate", 1.15, 0.13, 0.25, 1.85},
	{3, "A3_Heavy", 1.38, 0.19, 0.20, 2.15},
	{4, "A4_Extreme", 1.65, 0.26, 0.16, 2.50},
}

// CapacityLevels holds the 4 capacity multipliers (CAP0-CAP3).
var CapacityLevels = [4]float64{0.68, 0.88, 1.08, 1.32}

// RuleNames holds the 6 dispatch/shift rules (R0-R5).
var RuleNames = [6]string{
	"R0_FIFO", "R1_NearestCluster", "R2_LowestFatigue",
	"R3_SeverityFirst", "R4_BalancedRotation", "R5_AdaptiveTier",
}

// PolicyConfig defines the 9 policies (POL_0-POL_8) with explicit causal levers.
type PolicyConfig struct {
	ID                    uint8
	Code                  string
	LocalBias             float64
	LocalActivationMult   float64
	FatigueCap            float64
	RestBonusMult         float64
	InterClusterCapBoost  float64
	InterClusterTravelPen float64
	StaggeredShift        bool
	HandoverGapMult       float64
	CrossSkillBonus       float64
	SkillCapMult          float64
	PriorityQueue         bool
	SplitTeamConcurrency  float64
	SplitUnitEfficiency   float64
	SharedCapCeiling      float64
}

// Policies holds the 9 locked SIM-03 policies.
var Policies = [9]PolicyConfig{
	{0, "POL_0_Control", 0.00, 1.00, 0.82, 1.00, 0.00, 5.2, false, 1.00, 0.00, 1.00, false, 0.00, 1.00, 2.00},
	{1, "POL_1_LocalFirstDispatch", 0.42, 0.70, 0.86, 0.92, -0.05, 5.8, false, 1.00, 0.00, 1.00, false, 0.00, 1.00, 2.00},
	{2, "POL_2_FatigueRecoveryThreshold", 0.00, 1.05, 0.58, 1.50, 0.00, 5.2, false, 1.00, 0.00, 1.00, false, 0.00, 1.00, 2.00},
	{3, "POL_3_CrossClusterReserve", -0.10, 1.02, 0.82, 1.00, 0.38, 3.6, false, 1.00, 0.00, 1.00, false, 0.00, 1.00, 2.00},
	{4, "POL_4_StaggeredShift", 0.00, 0.96, 0.82, 1.06, 0.00, 5.2, true, 0.35, 0.00, 1.00, false, 0.00, 1.00, 2.00},
	{5, "POL_5_CrossSkilledLimited", 0.05, 0.98, 0.82, 1.00, 0.12, 4.8, false, 1.00, 0.30, 0.88, false, 0.00, 1.00, 2.00},
	{6, "POL_6_PriorityCallQueue", 0.05, 0.95, 0.82, 1.00, 0.05, 5.0, false, 1.00, 0.00, 1.00, true, 0.00, 1.00, 2.00},
	{7, "POL_7_SplitTeamConcurrent", 0.00, 0.94, 0.84, 0.96, 0.08, 5.0, false, 1.00, 0.00, 1.00, false, 0.42, 0.85, 2.00},
	{8, "POL_8_BalancedPackage", 0.00, 1.02, 0.65, 1.32, 0.20, 4.1, false, 1.00, 0.00, 1.00, false, 0.00, 1.00, 1.12},
}

// ComputeCallArrivals generates simultaneous synthetic emergency calls for an ecosystem at step t.
// Uses ecosystem-specific distributions: Compound Poisson, Markov-modulated Poisson, Lognormal, or Gamma.
func ComputeCallArrivals(
	prng *rng.Xoshiro256,
	eco registry.Ecosystem,
	arr ArrivalRegime,
	dis Disruption,
	step int,
	markovState *uint8,
) (numCalls int, meanActivationTick float64, meanServiceTick float64, multiTeamCalls int) {
	inDis := dis.Duration > 0 && step >= dis.StartStep && step < dis.StartStep+dis.Duration
	disMult := 1.0
	if inDis {
		disMult = dis.Magnitude
	}
	// Markov state transition (correlated arrival dynamics)
	if *markovState == 0 {
		if prng.NextFloat64() < arr.MarkovP01+eco.MarkovP01*0.25 {
			*markovState = 1
		}
	} else {
		if prng.NextFloat64() < arr.MarkovP10 {
			*markovState = 0
		}
	}
	stateMult := 1.0
	if *markovState == 1 {
		stateMult = arr.SurgeMult
	}
	lambda := eco.BaseCallRate * arr.RateMult * disMult * stateMult

	switch eco.Dist {
	case registry.DistCompoundPoisson:
		batches := prng.Poisson(lambda * 0.72)
		for b := 0; b < batches; b++ {
			u := prng.NextFloat64()
			sz := 1
			if u > eco.BatchGeomP {
				sz = 2
			}
			if u > 0.82 {
				sz = 3
			}
			if u > 0.94 {
				sz = 4
			}
			numCalls += sz
			if sz >= 3 {
				multiTeamCalls++
			}
		}
		meanActivationTick = 3.2 + 0.4*float64(numCalls)
		meanServiceTick = 8.0
	case registry.DistMarkovPoisson:
		numCalls = prng.Poisson(lambda * 1.15)
		if numCalls >= 3 {
			multiTeamCalls = numCalls / 3
		}
		meanActivationTick = 4.1 + 0.35*float64(numCalls)
		meanServiceTick = 9.5
	case registry.DistLognormal:
		numCalls = prng.Poisson(lambda * 0.88)
		act := prng.Lognormal(eco.LognormalMu, eco.LognormalSigma)
		if act > 35.0 {
			act = 35.0
		}
		meanActivationTick = act
		meanServiceTick = 10.5
		if numCalls >= 2 {
			multiTeamCalls = numCalls / 2
		}
	case registry.DistGamma:
		numCalls = prng.Poisson(lambda * 0.96)
		srv := prng.Gamma(eco.GammaShape, eco.GammaScale)
		if srv > 40.0 {
			srv = 40.0
		}
		meanActivationTick = 3.6 + 0.25*float64(numCalls)
		meanServiceTick = srv
		if numCalls >= 3 {
			multiTeamCalls = numCalls / 3
		}
	}
	if inDis {
		meanActivationTick += dis.RoutePenalty*0.35 + dis.CommPenalty*0.25
	}
	return numCalls, math.Max(1.0, meanActivationTick), math.Max(2.0, meanServiceTick), multiTeamCalls
}

// ResolveSimultaneousDispatch resolves competing simultaneous calls across the 3-tier directed graph.
func ResolveSimultaneousDispatch(
	callsDue int,
	localAvailCap int,
	coordAvailCap int,
	interAvailCap int,
	pol PolicyConfig,
	ruleID uint8,
	dis Disruption,
	inDis bool,
	baseActivation float64,
) (servedLocal, servedCoord, servedInter, rejected, cancelled int, avgActivation float64) {
	if callsDue <= 0 {
		return 0, 0, 0, 0, 0, baseActivation
	}
	effLocal := int(float64(localAvailCap)*(1.0+pol.LocalBias+pol.SplitTeamConcurrency*0.5)*pol.SkillCapMult + 0.5)
	if effLocal < 0 {
		effLocal = 0
	}
	effCoord := int(float64(coordAvailCap)*(1.0+pol.CrossSkillBonus*0.55)*pol.SkillCapMult + 0.5)
	if pol.PriorityQueue {
		effLocal += 1
		effCoord += 1
	}
	if pol.SharedCapCeiling < 1.5 && effLocal+effCoord > int(float64(localAvailCap+coordAvailCap)*pol.SharedCapCeiling) {
		effCoord = int(float64(coordAvailCap) * pol.SharedCapCeiling * 0.80)
	}
	effInter := int(float64(interAvailCap)*(1.0+pol.InterClusterCapBoost*1.6) + 0.5)
	if pol.InterClusterCapBoost > 0.15 {
		effInter += 2
	}
	if inDis && dis.RoutePenalty > 3.0 {
		effInter = int(float64(effInter) * 0.70)
	}
	if ruleID == 1 { // R1_NearestCluster
		effLocal += 1
	} else if ruleID == 5 { // R5_AdaptiveTier
		effCoord += 1
		effInter += 1
	}

	rem := callsDue
	if effLocal >= rem {
		servedLocal = rem
		rem = 0
	} else {
		servedLocal = effLocal
		rem -= effLocal
	}
	if rem > 0 {
		if effCoord >= rem {
			servedCoord = rem
			rem = 0
		} else {
			servedCoord = effCoord
			rem -= effCoord
		}
	}
	if rem > 0 {
		if effInter >= rem {
			servedInter = rem
			rem = 0
		} else {
			servedInter = effInter
			rem -= effInter
		}
	}

	// Remaining unserved calls: split between rejected_by_model (capacity/comm failure),
	// cancelled_by_model (timeout), and queued (carried over by caller).
	if rem > 1 {
		if inDis && dis.CommPenalty > 2.0 {
			rejected = rem / 4
			if rejected == 0 {
				rejected = 1
			}
			rem -= rejected
		} else if rem > 4 {
			rejected = rem / 10
			rem -= rejected
		}
		if rem > 2 {
			if pol.PriorityQueue {
				cancelled = rem / 9
			} else {
				cancelled = rem / 5
			}
		}
	}

	totServed := servedLocal + servedCoord + servedInter
	if totServed > 0 {
		actSum := float64(servedLocal)*baseActivation*pol.LocalActivationMult +
			float64(servedCoord)*(baseActivation+1.8) +
			float64(servedInter)*(baseActivation+pol.InterClusterTravelPen)
		avgActivation = actSum / float64(totServed)
	} else {
		avgActivation = baseActivation
	}
	return servedLocal, servedCoord, servedInter, rejected, cancelled, avgActivation
}
