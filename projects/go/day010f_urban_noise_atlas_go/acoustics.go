package main

import "math"

// LinearEnergyFromDB converts sound pressure level (dB) to linear energy E = 10^(L/10).
func LinearEnergyFromDB(db float64) float64 {
	return math.Pow(10.0, db/10.0)
}

// DBFromLinearEnergy converts linear energy E back to dB = 10 * log10(E).
func DBFromLinearEnergy(e float64) float64 {
	floorE := LinearEnergyFromDB(NoiseFloorDB)
	if e < floorE {
		e = floorE
	}
	return 10.0 * math.Log10(e)
}

// SumDBViaLinearEnergy combines multiple dB levels via linear energy + explicit ambient floor.
func SumDBViaLinearEnergy(levelsDB []float64) float64 {
	e := LinearEnergyFromDB(NoiseFloorDB)
	for _, lv := range levelsDB {
		e += LinearEnergyFromDB(lv)
	}
	return 10.0 * math.Log10(e)
}

// RoadEmissionDB computes synthetic road segment source level L_W,road (dB).
func RoadEmissionDB(flowVehH, speedKmh, heavyFrac, surfDeltaDB float64) float64 {
	if flowVehH <= 0 {
		return -999.0
	}
	if speedKmh < 20.0 {
		speedKmh = 20.0
	}
	heavyCorr := 1.0 + 3.2*heavyFrac
	return 34.0 + 10.0*math.Log10(flowVehH*heavyCorr) + 18.0*math.Log10(speedKmh/50.0) + surfDeltaDB
}

// DistanceAttenDB computes geometric spreading + synthetic air absorption (dB).
func DistanceAttenDB(distM float64, isRoad bool) float64 {
	if isRoad {
		if distM < MinRoadDistM {
			distM = MinRoadDistM
		}
		return 10.0*math.Log10(distM/MinRoadDistM) + AirAbsDBPerKm*(distM/1000.0)
	}
	if distM < MinFixedDistM {
		distM = MinFixedDistM
	}
	return 20.0*math.Log10(distM/MinFixedDistM) + AirAbsDBPerKm*(distM/1000.0)
}

// WindCorrectionDB computes synthetic downwind enhancement / upwind attenuation (dB).
func WindCorrectionDB(dirX, dirY float64, w WindSpec, shiftDB float64) float64 {
	if w.Gain == 0 && shiftDB == 0 {
		return 0
	}
	dot := dirX*w.DirX + dirY*w.DirY
	return w.Gain*dot + shiftDB*0.35
}

// BlockDiurnalTrafficFactor returns synthetic relative traffic flow multiplier for block b (0..7).
func BlockDiurnalTrafficFactor(tp TrafficProfileSpec, b int) float64 {
	base := [NBlocks]float64{0.28, 0.24, 1.15, 1.05, 1.00, 1.22, 0.90, 0.52}
	f := base[b]
	switch tp.Idx {
	case 2: // MorningCommute
		if b == 2 || b == 3 {
			f *= 1.35
		}
	case 3: // EveningPeak
		if b == 5 || b == 6 {
			f *= 1.38
		}
	case 4: // FreightNight
		if IsNightBlock[b] {
			f = 0.72 + tp.NightRatio*0.35
		}
	default:
		if IsNightBlock[b] {
			f *= (0.75 + 0.65*tp.NightRatio)
		}
	}
	return f * tp.BaseScale
}

// BlockFixedFactor returns synthetic activity multiplier for fixed source k in block b.
func BlockFixedFactor(tp TrafficProfileSpec, fs FixedSource, b int) float64 {
	f := 1.0
	if IsNightBlock[b] {
		f = fs.NightScale
	}
	return f
}
