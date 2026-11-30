package pairs

import (
	"math"
	"math/bits"

	"day011f_kintsugi_go/internal/registry"
	"day011f_kintsugi_go/internal/rng"
)

const BitmapWords = (registry.NumEntities*registry.NumEntities + 63) / 64 // 11,290 uint64s

type PairsTable struct {
	Count         int
	PairFrom      []int16
	PairTo        []int16
	PairStep      []int16
	EcoFrom       []int16
	EcoTo         []int16
	SameEco       []uint8
	CompatBP      []int32
	BaseOffer     []int32
	BaseDamagePPM []int32
	TolPPM        []int32
	YieldBP       []int32
	DegradeBP     []int32
	CapObjs       []int32
	DirectSalvBP  []int32
	MigrateCost   []int32
	RiskPerK      []int32
	PairJitterBP  []int32
}

type ScenarioResult struct {
	ScID             uint32
	DisID            int
	QualID           int
	CostID           int
	CapID            int
	ContID           int
	PolID            int
	ExpectedPairs    int32
	ObservedPairs    int32
	MissingPairs     int32
	SelfPairs        int32
	ObjectsIn        int64
	Salvaged         int64
	Migrated         int64
	Rejected         int64
	RuleLost         int64
	Stored           int64
	BalanceResidual  int64
	PreserveRatio    float64
	RejectRatio      float64
	QualityLossRatio float64
	TotalCostK       float64
	CapUtilRatio     float64
	SynthRiskImpact  float64
	AvgSalvageSteps  float64
	EquityGini       float64
	AcceptedPairs    int32
	RejectedPairs    int32
	StoredPairs      int32
	EcoIn            [registry.NumEcosystems]int64
	EcoSalvaged      [registry.NumEcosystems]int64
	EcoMigrated      [registry.NumEcosystems]int64
	EcoRejected      [registry.NumEcosystems]int64
	EcoLost          [registry.NumEcosystems]int64
	EcoStored        [registry.NumEcosystems]int64
	EcoDamageSum     [registry.NumEcosystems]int64
	EcoCrossCnt      [registry.NumEcosystems]int64
}

func BuildPairsTable(ents *[registry.NumEntities]registry.EntitySpec, roleCompat *[registry.NumRoles][registry.NumRoles]int32) *PairsTable {
	n := registry.ExpectedDirectedPairs
	t := &PairsTable{
		Count:         n,
		PairFrom:      make([]int16, n),
		PairTo:        make([]int16, n),
		PairStep:      make([]int16, n),
		EcoFrom:       make([]int16, n),
		EcoTo:         make([]int16, n),
		SameEco:       make([]uint8, n),
		CompatBP:      make([]int32, n),
		BaseOffer:     make([]int32, n),
		BaseDamagePPM: make([]int32, n),
		TolPPM:        make([]int32, n),
		YieldBP:       make([]int32, n),
		DegradeBP:     make([]int32, n),
		CapObjs:       make([]int32, n),
		DirectSalvBP:  make([]int32, n),
		MigrateCost:   make([]int32, n),
		RiskPerK:      make([]int32, n),
		PairJitterBP:  make([]int32, n),
	}

	idx := 0
	for i := 0; i < registry.NumEntities; i++ {
		for j := 0; j < registry.NumEntities; j++ {
			if i == j {
				continue
			}
			ef := ents[i].EcoID
			et := ents[j].EcoID
			same := uint8(0)
			if ef == et {
				same = 1
			}
			t.PairFrom[idx] = int16(i)
			t.PairTo[idx] = int16(j)
			t.PairStep[idx] = int16((int64(i)*43 + int64(j)*19 + int64(idx)) % int64(registry.NumSteps))
			t.EcoFrom[idx] = int16(ef)
			t.EcoTo[idx] = int16(et)
			t.SameEco[idx] = same

			c := roleCompat[ents[i].RoleIdx][ents[j].RoleIdx]
			syn := ((registry.Ecosystems[ef].SynergyMask >> uint(et)) & 1) == 1
			if same == 1 {
				c += 1200
			} else if syn {
				c += 450
			} else {
				c -= 1600
			}
			if c < 1500 {
				c = 1500
			}
			if c > 9950 {
				c = 9950
			}
			t.CompatBP[idx] = c

			h := (uint64(i) * 0x9E3779B97F4A7C15) ^ (uint64(j) * 0xBF58476D1CE4E5B9)
			h ^= h >> 29

			t.PairJitterBP[idx] = int32(h%1401) - 700
			t.BaseOffer[idx] = 205 + int32((h>>12)%430)
			dmg := int32(float64(registry.Ecosystems[ef].RejectThreshPPM)*0.36) + int32((h>>20)%840) - 310
			if dmg < 100 {
				dmg = 100
			}
			t.BaseDamagePPM[idx] = dmg
			t.TolPPM[idx] = ents[j].DamageTolPPM
			t.YieldBP[idx] = registry.Ecosystems[ef].BaseYieldBP
			t.DegradeBP[idx] = registry.Ecosystems[ef].BaseDegradeBP
			t.CapObjs[idx] = 185 + (ents[j].CapacityObjs / 6) + int32((h>>28)%205)

			da := 2300
			if same == 1 {
				da = 3900
			}
			da += (ents[j].RoleIdx % 11) * 150
			if da > 7500 {
				da = 7500
			}
			t.DirectSalvBP[idx] = int32(da)

			diffEco := ef - et
			if diffEco < 0 {
				diffEco = -diffEco
			}
			distPen := int32(46 + diffEco*3)
			if same == 1 {
				distPen = 16
			}
			t.MigrateCost[idx] = (ents[i].UnitCost+ents[j].UnitCost)/2 + distPen
			t.RiskPerK[idx] = registry.Ecosystems[ef].BaseRiskPerK
			idx++
		}
	}
	return t
}

// AuditBitmapCounts computes observed_pairs, missing_pairs, and self_pairs from a bitmap buffer.
func AuditBitmapCounts(bitmap *[BitmapWords]uint64, selfHits int32) (observed, missing, self int32) {
	var obs int32
	for w := 0; w < BitmapWords; w++ {
		obs += int32(bits.OnesCount64(bitmap[w]))
	}
	return obs, int32(registry.ExpectedDirectedPairs) - obs, selfHits
}

// TestHoledPairTableNegativeControl verifies that punching a 1-pair hole in a table yields missing_pairs == 1.
func TestHoledPairTableNegativeControl(t *PairsTable) bool {
	var bmp [BitmapWords]uint64
	var selfHits int32
	holeIdx := t.Count / 2
	for idx := 0; idx < t.Count; idx++ {
		if idx == holeIdx {
			continue // deliberate hole
		}
		i := int(t.PairFrom[idx])
		j := int(t.PairTo[idx])
		if i == j {
			selfHits++
		}
		flat := i*registry.NumEntities + j
		bmp[flat>>6] |= uint64(1) << uint(flat&63)
	}
	obs, miss, self := AuditBitmapCounts(&bmp, selfHits)
	return obs == int32(registry.ExpectedDirectedPairs-1) && miss == 1 && self == 0
}

func EvaluateScenarioPairs(
	t *PairsTable,
	bitmap *[BitmapWords]uint64,
	scID uint32,
	disID, qualID, costID, capID, contID, polID int,
) ScenarioResult {
	var res ScenarioResult
	res.ScID = scID
	res.DisID = disID
	res.QualID = qualID
	res.CostID = costID
	res.CapID = capID
	res.ContID = contID
	res.PolID = polID
	res.ExpectedPairs = int32(registry.ExpectedDirectedPairs)

	// Clear reusable per-worker bitmap buffer (zero allocations)
	for w := 0; w < BitmapWords; w++ {
		bitmap[w] = 0
	}

	disDropBP := registry.Disruptions[disID].DropBP
	disCapBP := registry.Disruptions[disID].CapBP
	qAddPPM := registry.Qualities[qualID].DamageAdd
	qYieldBP := registry.Qualities[qualID].YieldBP
	costMult := registry.Costs[costID].CostMultBP
	capMult := registry.Capacities[capID].CapMultBP
	cFric := registry.Contracts[contID].FrictionCost
	cMatchBP := registry.Contracts[contID].MatchBonusBP
	pol := &registry.Policies[polID]

	sSeed := rng.DeriveScenarioSeed(registry.MasterSeed, scID)
	scShiftBP := int32(sSeed%301) - 150
	offerScaleBP := 10000 - (disDropBP / 2) + scShiftBP
	if offerScaleBP < 5500 {
		offerScaleBP = 5500
	}
	capScaleBP := int32((int64(disCapBP) * int64(capMult+pol.StorageCoordBP)) / 10000)
	fricEff := int32((int64(cFric) * int64(10000-pol.ContractRedBP)) / 10000)

	var costSum, riskSum, capFitSum, capTotSum, stepAccSum int64
	var selfHits int32

	for idx := 0; idx < t.Count; idx++ {
		pi := int(t.PairFrom[idx])
		pj := int(t.PairTo[idx])
		if pi == pj {
			selfHits++
		}
		flat := pi*registry.NumEntities + pj
		bitmap[flat>>6] |= uint64(1) << uint(flat&63)

		ef := int(t.EcoFrom[idx])
		mIn := int32((int64(t.BaseOffer[idx]) * int64(offerScaleBP)) / 10000)
		if mIn < 50 {
			mIn = 50
		}
		effDmg := t.BaseDamagePPM[idx] + qAddPPM - pol.FixityMitigateBP + (disDropBP / 3)
		if effDmg < 50 {
			effDmg = 50
		}
		effCompat := t.CompatBP[idx] + pol.CompatBoostBP + (cMatchBP - 10000) + (t.PairJitterBP[idx] / 2)
		effCap := int32((int64(t.CapObjs[idx]) * int64(capScaleBP)) / 10000)
		if effCap < 0 {
			effCap = 0
		}
		refCost := int32((int64(t.MigrateCost[idx]+145) * int64(costMult)) / 10000)
		netCost := t.MigrateCost[idx] + fricEff - pol.MigrateSubsidy - (pol.NeglectPenalty / 2)

		accepted := (effCompat >= 5100) && (effDmg <= t.TolPPM[idx]) && (netCost <= refCost+60)

		fit := mIn
		if effCap < mIn {
			fit = effCap
		}
		capTotSum += int64(effCap)

		var st, rej, u, lost, salv, mig int32
		if accepted {
			res.AcceptedPairs++
			capFitSum += int64(fit)
			stepAccSum += int64(t.PairStep[idx])
			if t.SameEco[idx] == 0 {
				res.EcoCrossCnt[ef]++
			}
			st = mIn - fit
			if st > 0 {
				res.StoredPairs++
			}
			tolDen := t.TolPPM[idx]
			if tolDen <= 0 {
				tolDen = 1
			}
			pen := int32((int64(effDmg) * 1150) / int64(tolDen))
			ey := int32((int64(t.YieldBP[idx])*int64(qYieldBP))/10000) - pen - (t.DegradeBP[idx] / 3) + (pol.FixityMitigateBP / 4)
			if ey < 2500 {
				ey = 2500
			}
			if ey > 9900 {
				ey = 9900
			}
			u = int32((int64(fit) * int64(ey)) / 10000)
			lost = fit - u

			ds := t.DirectSalvBP[idx] + pol.DirectSalvageBP
			if ds < 500 {
				ds = 500
			}
			if ds > 8500 {
				ds = 8500
			}
			salv = int32((int64(u) * int64(ds)) / 10000)
			mig = u - salv

			nc := netCost
			if nc < 20 {
				nc = 20
			}
			costSum += (int64(u) * int64(nc)) / 1000
			riskSum += (int64(u) * int64(t.RiskPerK[idx])) / 1000
		} else {
			res.RejectedPairs++
			rej = mIn
			costSum += (int64(mIn) * int64(36+pol.NeglectPenalty)) / 1000
			riskSum += (int64(mIn) * int64(t.RiskPerK[idx]) * 3) / 2000
		}

		res.ObjectsIn += int64(mIn)
		res.Salvaged += int64(salv)
		res.Migrated += int64(mig)
		res.Rejected += int64(rej)
		res.RuleLost += int64(lost)
		res.Stored += int64(st)

		res.EcoIn[ef] += int64(mIn)
		res.EcoSalvaged[ef] += int64(salv)
		res.EcoMigrated[ef] += int64(mig)
		res.EcoRejected[ef] += int64(rej)
		res.EcoLost[ef] += int64(lost)
		res.EcoStored[ef] += int64(st)
		res.EcoDamageSum[ef] += int64(effDmg)
	}

	// Lesson 1: compute observed_pairs, missing_pairs, self_pairs from actual bitmap + loop counts
	obsBmp, missBmp, selfBmp := AuditBitmapCounts(bitmap, selfHits)
	loopPairs := res.AcceptedPairs + res.RejectedPairs
	if obsBmp != loopPairs {
		res.ObservedPairs = loopPairs
		res.MissingPairs = int32(registry.ExpectedDirectedPairs) - obsBmp
	} else {
		res.ObservedPairs = obsBmp
		res.MissingPairs = missBmp
	}
	res.SelfPairs = selfBmp

	res.BalanceResidual = res.ObjectsIn - (res.Salvaged + res.Migrated + res.Rejected + res.RuleLost + res.Stored)
	fin := float64(res.ObjectsIn)
	if fin < 1.0 {
		fin = 1.0
	}
	res.PreserveRatio = float64(res.Salvaged+res.Migrated) / fin
	res.RejectRatio = float64(res.Rejected) / fin
	res.QualityLossRatio = float64(res.RuleLost) / fin
	res.TotalCostK = (float64(costSum) + float64(pol.AdminCost)) / 1000.0
	if capTotSum > 0 {
		res.CapUtilRatio = float64(capFitSum) / float64(capTotSum)
		if res.CapUtilRatio > 1.0 {
			res.CapUtilRatio = 1.0
		}
	}
	res.SynthRiskImpact = float64(riskSum) / 1000.0
	if res.AcceptedPairs > 0 {
		res.AvgSalvageSteps = float64(stepAccSum) / float64(res.AcceptedPairs)
	} else {
		res.AvgSalvageSteps = float64(registry.NumSteps)
	}

	var er [registry.NumEcosystems]float64
	erSum := 0.0
	for e := 0; e < registry.NumEcosystems; e++ {
		d := float64(res.EcoIn[e])
		if d < 1.0 {
			d = 1.0
		}
		er[e] = float64(res.EcoSalvaged[e]+res.EcoMigrated[e]) / d
		erSum += er[e]
	}
	for a := 0; a < registry.NumEcosystems-1; a++ {
		for b := a + 1; b < registry.NumEcosystems; b++ {
			if er[b] < er[a] {
				er[a], er[b] = er[b], er[a]
			}
		}
	}
	gNum := 0.0
	for e := 0; e < registry.NumEcosystems; e++ {
		gNum += rng.MulNoFMA(float64(2*(e+1)-registry.NumEcosystems-1), er[e])
	}
	if erSum > 1e-9 {
		res.EquityGini = math.Abs(gNum / rng.MulNoFMA(float64(registry.NumEcosystems), erSum))
	}
	return res
}
