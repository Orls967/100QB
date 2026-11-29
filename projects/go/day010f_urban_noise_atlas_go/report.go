package main

import (
	"math"
	"sort"
)

// SourceAttribution decomposes received linear energy into ambient floor, road segments, and fixed sources.
type SourceAttribution struct {
	MitigCode      string
	TotalLinearE   float64
	RoadSharePct   float64
	FixedSharePct  float64
	FloorSharePct  float64
	TopRoadCode    string
	TopRoadShare   float64
	TopFixedCode   string
	TopFixedShare  float64
	DistrictRoadDB [NDistricts]float64
	DistrictFixDB  [NDistricts]float64
}

// ComputeSourceAttribution quantifies road vs fixed source shares under a given scenario configuration.
func ComputeSourceAttribution(city *CityModel, p SimParams) SourceAttribution {
	tp := TrafficProfiles[p.TrafficIdx]
	ns := NetworkShapes[p.NetworkIdx]
	mt := Mitigations[p.MitigIdx]
	wn := WindConditions[p.WindIdx]

	floorE := LinearEnergyFromDB(NoiseFloorDB)
	var srcE [NSources]float64
	var distRoadE [NDistricts]float64
	var distFixE [NDistricts]float64
	totFloorE := 0.0

	for i := 0; i < NReceivers; i++ {
		d := city.Receivers[i].District
		for b := 0; b < NBlocks; b++ {
			totFloorE += floorE
			for j := 0; j < NRoads; j++ {
				r := city.Roads[j]
				netMult := ns.CrossMult
				if r.Class == RoadRing {
					netMult = ns.RingMult
				} else if r.Class == RoadArterial {
					netMult = ns.CentralMul
				}
				spd := r.BaseSpeedKmh
				surf := 0.0
				if mt.Idx == 1 && r.SpeedTreated {
					spd += mt.SpeedDeltaKmh
				} else if mt.Idx == 4 && r.SpeedBlend {
					spd += mt.SpeedDeltaKmh
				}
				if mt.Idx == 2 && r.SurfTreated {
					surf += mt.SurfDeltaDB
				} else if mt.Idx == 4 && r.SurfBlend {
					surf += mt.SurfDeltaDB
				}
				flow := r.BaseFlowVehH * netMult * BlockDiurnalTrafficFactor(tp, b) * p.TrafficMult
				lw := RoadEmissionDB(flow, spd, tp.HeavyFrac, surf) + p.SourceJitter
				aDist := DistanceAttenDB(city.DistM[i][j], true)
				aScr := city.BaseScrDB[i][j]
				if mt.BarrierCount > 0 {
					for bar := 0; bar < mt.BarrierCount; bar++ {
						if city.CrossBar[i][j][bar] {
							aScr += mt.BarrierAttDB
							break
						}
					}
				}
				wCorr := WindCorrectionDB(city.DirX[i][j], city.DirY[i][j], wn, p.WindShiftDB)
				e := LinearEnergyFromDB(lw - aDist - aScr + wCorr)
				srcE[j] += e
				distRoadE[d] += e
			}
			for k := 0; k < NFixed; k++ {
				fs := city.Fixed[k]
				sIdx := NRoads + k
				act := BlockFixedFactor(tp, fs, b) * p.TrafficMult
				if act <= 0 {
					continue
				}
				lw := fs.BasePowerW + tp.FixedGain + 10.0*math.Log10(act) + p.SourceJitter
				aDist := DistanceAttenDB(city.DistM[i][sIdx], false)
				aScr := city.BaseScrDB[i][sIdx]
				if mt.BarrierCount > 0 {
					for bar := 0; bar < mt.BarrierCount; bar++ {
						if city.CrossBar[i][sIdx][bar] {
							aScr += mt.BarrierAttDB
							break
						}
					}
				}
				wCorr := WindCorrectionDB(city.DirX[i][sIdx], city.DirY[i][sIdx], wn, p.WindShiftDB)
				e := LinearEnergyFromDB(lw - aDist - aScr + wCorr)
				srcE[sIdx] += e
				distFixE[d] += e
			}
		}
	}

	roadSum, fixSum := 0.0, 0.0
	topRoadIdx, topRoadVal := 0, -1.0
	for j := 0; j < NRoads; j++ {
		roadSum += srcE[j]
		if srcE[j] > topRoadVal {
			topRoadVal = srcE[j]
			topRoadIdx = j
		}
	}
	topFixIdx, topFixVal := 0, -1.0
	for k := 0; k < NFixed; k++ {
		fixSum += srcE[NRoads+k]
		if srcE[NRoads+k] > topFixVal {
			topFixVal = srcE[NRoads+k]
			topFixIdx = k
		}
	}
	tot := totFloorE + roadSum + fixSum
	if tot <= 0 {
		tot = 1.0
	}

	var dRoadDB, dFixDB [NDistricts]float64
	denom := float64(16 * NBlocks)
	for d := 0; d < NDistricts; d++ {
		dRoadDB[d] = DBFromLinearEnergy(distRoadE[d] / denom)
		dFixDB[d] = DBFromLinearEnergy(distFixE[d] / denom)
	}

	return SourceAttribution{
		MitigCode:      mt.Code,
		TotalLinearE:   tot,
		RoadSharePct:   100.0 * roadSum / tot,
		FixedSharePct:  100.0 * fixSum / tot,
		FloorSharePct:  100.0 * totFloorE / tot,
		TopRoadCode:    city.Roads[topRoadIdx].Code,
		TopRoadShare:   100.0 * topRoadVal / tot,
		TopFixedCode:   city.Fixed[topFixIdx].Code,
		TopFixedShare:  100.0 * topFixVal / tot,
		DistrictRoadDB: dRoadDB,
		DistrictFixDB:  dFixDB,
	}
}

// ReceiverBandHistogram counts receivers into 5 synthetic dB bands: <50, 50-55, 55-62, 62-70, >=70.
func ReceiverBandHistogram(recvDB [NReceivers]float64) [5]int {
	var bins [5]int
	for _, db := range recvDB {
		switch {
		case db < 50.0:
			bins[0]++
		case db < 55.0:
			bins[1]++
		case db < 62.0:
			bins[2]++
		case db < 70.0:
			bins[3]++
		default:
			bins[4]++
		}
	}
	return bins
}

// RankScenariosByDayEq returns topK lowest and highest scenarios by LDayEqDB.
func RankScenariosByDayEq(recs []ScenarioRecord, topK int) (best, worst []ScenarioRecord) {
	cp := append([]ScenarioRecord(nil), recs...)
	sort.Slice(cp, func(i, j int) bool {
		if cp[i].LDayEqDB == cp[j].LDayEqDB {
			return cp[i].ScNum < cp[j].ScNum
		}
		return cp[i].LDayEqDB < cp[j].LDayEqDB
	})
	if topK > len(cp) {
		topK = len(cp)
	}
	best = append(best, cp[:topK]...)
	for i := 0; i < topK; i++ {
		worst = append(worst, cp[len(cp)-1-i])
	}
	return best, worst
}

// DistrictTradeoff summarizes per-district mitigation gains and band shifts for S47.
type DistrictTradeoff struct {
	MitigCode     string
	DistrictIdx   int
	DistrictName  string
	MeanDayEqDB   float64
	DeltaVsM0DB   float64
	RoadShareDB   float64
	FixedShareDB  float64
	Above55Count  int
	LowBandCount  int
	HighBandCount int
}

// EvaluateDistrictTradeoffs computes district-level mitigation gains and receiver band shifts.
func EvaluateDistrictTradeoffs(city *CityModel, ti, ni, oi, wi, pi int) []DistrictTradeoff {
	baseRes := RunSimulation(city, DefaultSimParams(ti, ni, 0, oi, wi, pi))
	var out []DistrictTradeoff
	for mi := range Mitigations {
		p := DefaultSimParams(ti, ni, mi, oi, wi, pi)
		res := RunSimulation(city, p)
		attr := ComputeSourceAttribution(city, p)
		for d := 0; d < NDistricts; d++ {
			above55 := 0
			lowBand := 0
			highBand := 0
			for i := 0; i < NReceivers; i++ {
				if city.Receivers[i].District != d {
					continue
				}
				db := res.ReceiverDayEq[i]
				if db >= StudyThreshDB {
					above55++
				}
				if db < 50.0 {
					lowBand++
				} else if db >= 62.0 {
					highBand++
				}
			}
			out = append(out, DistrictTradeoff{
				MitigCode:     Mitigations[mi].Code,
				DistrictIdx:   d,
				DistrictName:  DistrictNames[d],
				MeanDayEqDB:   res.DistrictMeanDB[d],
				DeltaVsM0DB:   res.DistrictMeanDB[d] - baseRes.DistrictMeanDB[d],
				RoadShareDB:   attr.DistrictRoadDB[d],
				FixedShareDB:  attr.DistrictFixDB[d],
				Above55Count:  above55,
				LowBandCount:  lowBand,
				HighBandCount: highBand,
			})
		}
	}
	return out
}

// SummarizeNetworkInteraction computes mean L_day_eq across (network, mitigation) pairs.
func SummarizeNetworkInteraction(recs []ScenarioRecord) [][]any {
	var rows [][]any
	for _, ns := range NetworkShapes {
		for _, mt := range Mitigations {
			sub := filterRecs10f(recs, func(r *ScenarioRecord) bool { return r.Ni == ns.Idx && r.Mi == mt.Idx })
			if len(sub) == 0 {
				continue
			}
			vals := make([]float64, len(sub))
			imps := make([]float64, len(sub))
			for i, r := range sub {
				vals[i] = r.LDayEqDB
				imps[i] = float64(r.ImprovedCount)
			}
			med, iqr := MedianIQR(vals)
			rows = append(rows, []any{ns.Code, mt.Code, len(sub), Mean(vals), med, iqr, Mean(imps)})
		}
	}
	return rows
}

// ComputeCityBandSummary returns receiver counts across the 5 dB bands for a given simulation result.
func ComputeCityBandSummary(res *SimResult) (below50, b50_55, b55_62, b62_70, above70 int) {
	bins := ReceiverBandHistogram(res.ReceiverDayEq)
	return bins[0], bins[1], bins[2], bins[3], bins[4]
}
