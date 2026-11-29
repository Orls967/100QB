package main

import (
	"fmt"
	"math"
	"os"
	"path/filepath"
	"strconv"
)

type SimParams struct {
	TrafficIdx   int
	NetworkIdx   int
	MitigIdx     int
	OccIdx       int
	WindIdx      int
	PopIdx       int
	TrafficMult  float64
	SourceJitter float64
	WindShiftDB  float64
	OccJitter    float64
	RecordTrace  bool
}

func DefaultSimParams(ti, ni, mi, oi, wi, pi int) SimParams {
	return SimParams{
		TrafficIdx:  ti,
		NetworkIdx:  ni,
		MitigIdx:    mi,
		OccIdx:      oi,
		WindIdx:     wi,
		PopIdx:      pi,
		TrafficMult: 1.0,
		OccJitter:   1.0,
		RecordTrace: false,
	}
}

type TraceData struct {
	BlockDB         [NBlocks]float64
	BlockMaxDB      [NBlocks]float64
	BlockNightFlag  [NBlocks]int
	BlockAboveCount [NBlocks]int
	BlockLinearE    [NBlocks]float64
}

type SimResult struct {
	LDayEqDB          float64
	LNightDB          float64
	LMaxDB            float64
	MeanHoursAbove55  float64
	OccExposureIdx    float64
	DistrictMeanDB    [NDistricts]float64
	DistrictDisparity float64
	JainDistrict      float64
	GiniDistrict      float64
	TotalLinearE      float64
	ReceiverDayEq     [NReceivers]float64
	CostUnits         float64
	Trace             *TraceData
}

func RunSimulation(city *CityModel, p SimParams) SimResult {
	res, blockDB := runSimulationCore(city, p)
	res.OccExposureIdx = evalOccExposure(city, &blockDB, p.OccIdx, p.PopIdx, p.OccJitter)
	return res
}

func evalOccExposure(city *CityModel, blockDB *[NReceivers][NBlocks]float64, oi, pi int, occJitter float64) float64 {
	oc := OccupancyProfiles[oi]
	pp := PopWeightMaps[pi]
	occWeightedNum := 0.0
	occWeightedDen := 0.0
	for i := 0; i < NReceivers; i++ {
		rc := city.Receivers[i]
		popW := pp.DistMults[rc.District]
		for b := 0; b < NBlocks; b++ {
			ow := oc.Weights[b]
			if rc.Kind == RecvSchool {
				ow = oc.SchoolW[b]
			} else if rc.Kind == RecvMixed {
				ow = 0.5 * (oc.Weights[b] + oc.SchoolW[b])
			}
			w := popW * ow * occJitter
			occWeightedNum += w * blockDB[i][b]
			occWeightedDen += w
		}
	}
	if occWeightedDen > 0 {
		return occWeightedNum / occWeightedDen
	}
	return 0.0
}

func runSimulationCore(city *CityModel, p SimParams) (SimResult, [NReceivers][NBlocks]float64) {
	tp := TrafficProfiles[p.TrafficIdx]
	ns := NetworkShapes[p.NetworkIdx]
	mt := Mitigations[p.MitigIdx]

	floorE := LinearEnergyFromDB(NoiseFloorDB)

	// Precompute source emission per block (32 sources x 8 blocks)
	var srcEmit [NSources][NBlocks]float64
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
		for b := 0; b < NBlocks; b++ {
			flow := r.BaseFlowVehH * netMult * BlockDiurnalTrafficFactor(tp, b) * p.TrafficMult
			srcEmit[j][b] = RoadEmissionDB(flow, spd, tp.HeavyFrac, surf) + p.SourceJitter
		}
	}
	for k := 0; k < NFixed; k++ {
		fs := city.Fixed[k]
		sIdx := NRoads + k
		for b := 0; b < NBlocks; b++ {
			act := BlockFixedFactor(tp, fs, b) * p.TrafficMult
			if act <= 0 {
				srcEmit[sIdx][b] = -999.0
			} else {
				srcEmit[sIdx][b] = fs.BasePowerW + tp.FixedGain + 10.0*math.Log10(act) + p.SourceJitter
			}
		}
	}

	var trace *TraceData
	if p.RecordTrace {
		trace = &TraceData{}
	}

	var recvDayEq [NReceivers]float64
	var recvBlockDB [NReceivers][NBlocks]float64
	var distSumDB [NDistricts]float64
	var distCnt [NDistricts]int
	var blockSumE [NBlocks]float64
	var blockMax [NBlocks]float64
	var blockAbove [NBlocks]int
	for b := 0; b < NBlocks; b++ {
		blockMax[b] = NoiseFloorDB
	}

	lMax := NoiseFloorDB
	totalAboveHours := 0.0
	totalLinearE := 0.0

	for i := 0; i < NReceivers; i++ {
		rc := city.Receivers[i]
		eDaySum := 0.0
		eNightSum := 0.0
		distArr := &city.DistAtten[i]
		scrArr := &city.MitigScr[p.MitigIdx][i]
		windArr := &city.WindBase[p.WindIdx][i]
		wShift := p.WindShiftDB * 0.35

		for b := 0; b < NBlocks; b++ {
			eBlock := floorE
			for s := 0; s < NSources; s++ {
				lw := srcEmit[s][b]
				if lw < -100.0 {
					continue
				}
				lp := lw - distArr[s] - scrArr[s] + (windArr[s] + wShift)
				eBlock += LinearEnergyFromDB(lp)
			}
			db := 10.0 * math.Log10(eBlock)
			recvBlockDB[i][b] = db
			if db > lMax {
				lMax = db
			}
			if db > blockMax[b] {
				blockMax[b] = db
			}
			if db >= StudyThreshDB {
				totalAboveHours += BlockHours
				blockAbove[b]++
			}
			blockSumE[b] += eBlock
			eDaySum += BlockHours * eBlock
			if IsNightBlock[b] {
				eNightSum += BlockHours * eBlock
			}
		}

		eDayMean := eDaySum / TotalHours
		dayDB := 10.0 * math.Log10(eDayMean)
		recvDayEq[i] = dayDB
		distSumDB[rc.District] += dayDB
		distCnt[rc.District]++
		totalLinearE += eDayMean
		_ = eNightSum
	}

	// Citywide energy-averaged L_day_eq and L_night
	eCityDay := 0.0
	eCityNight := 0.0
	for b := 0; b < NBlocks; b++ {
		eMeanB := blockSumE[b] / float64(NReceivers)
		eCityDay += BlockHours * eMeanB
		if IsNightBlock[b] {
			eCityNight += BlockHours * eMeanB
		}
		if trace != nil {
			trace.BlockDB[b] = 10.0 * math.Log10(eMeanB)
			trace.BlockMaxDB[b] = blockMax[b]
			if IsNightBlock[b] {
				trace.BlockNightFlag[b] = 1
			}
			trace.BlockAboveCount[b] = blockAbove[b]
			trace.BlockLinearE[b] = eMeanB
		}
	}
	lDayEq := 10.0 * math.Log10(eCityDay/TotalHours)
	lNight := 10.0 * math.Log10(eCityNight/NightHours)

	var dMeans [NDistricts]float64
	dMin, dMax := 1e9, -1e9
	for d := 0; d < NDistricts; d++ {
		dMeans[d] = distSumDB[d] / float64(distCnt[d])
		if dMeans[d] < dMin {
			dMin = dMeans[d]
		}
		if dMeans[d] > dMax {
			dMax = dMeans[d]
		}
	}
	return SimResult{
		LDayEqDB:          lDayEq,
		LNightDB:          lNight,
		LMaxDB:            lMax,
		MeanHoursAbove55:  totalAboveHours / float64(NReceivers),
		DistrictMeanDB:    dMeans,
		DistrictDisparity: dMax - dMin,
		JainDistrict:      JainEquity(dMeans[:]),
		GiniDistrict:      GiniCoeff(dMeans[:]),
		TotalLinearE:      totalLinearE,
		ReceiverDayEq:     recvDayEq,
		CostUnits:         mt.CostUnits,
		Trace:             trace,
	}, recvBlockDB
}

type FactorialJob struct {
	ScNum int
	Ti    int
	Ni    int
	Mi    int
	Oi    int
	Wi    int
	Pi    int
}

type ScenarioRecord struct {
	ScNum             int
	Ti, Ni, Mi        int
	Oi, Wi, Pi        int
	LDayEqDB          float64
	LNightDB          float64
	LMaxDB            float64
	MeanHoursAbove55  float64
	OccExposureIdx    float64
	DistrictDisparity float64
	JainDistrict      float64
	ImprovedCount     int
	EnergyDeltaPct    float64
	CostUnits         float64
	TotalLinearE      float64
	DistrictMeanDB    [NDistricts]float64
}

var ScenarioHeaders = []string{
	"scenario_id", "traffic_id", "network_id", "mitig_id", "occ_id", "wind_id", "pop_id",
	"l_day_eq_db", "l_night_db", "l_max_db", "hours_above_55", "occ_exposure_idx",
	"district_disparity_db", "jain_district", "improved_receivers", "energy_delta_pct", "cost_units",
}

func BuildFactorialJobs(small bool) []FactorialJob {
	tIDs := []int{0, 1, 2, 3, 4, 5, 6, 7}
	nIDs := []int{0, 1, 2, 3}
	mIDs := []int{0, 1, 2, 3, 4}
	oIDs := []int{0, 1, 2, 3}
	wIDs := []int{0, 1, 2}
	pIDs := []int{0, 1, 2, 3, 4, 5, 6, 7}
	if small {
		tIDs = []int{0, 2, 4, 7}
		nIDs = []int{0, 2}
		oIDs = []int{0, 1}
		pIDs = []int{0, 2}
	}
	jobs := make([]FactorialJob, 0, len(tIDs)*len(nIDs)*len(mIDs)*len(oIDs)*len(wIDs)*len(pIDs))
	sc := 1
	for _, ti := range tIDs {
		for _, ni := range nIDs {
			for _, mi := range mIDs {
				for _, oi := range oIDs {
					for _, wi := range wIDs {
						for _, pi := range pIDs {
							jobs = append(jobs, FactorialJob{sc, ti, ni, mi, oi, wi, pi})
							sc++
						}
					}
				}
			}
		}
	}
	return jobs
}

func RunFactorial(city *CityModel, jobs []FactorialJob, workers int) []ScenarioRecord {
	// Acoustic fields depend only on (ti, ni, mi, wi) -> 480 unique fields instead of 15,360.
	type fieldKey struct{ ti, ni, mi, wi int }
	type jobEntry struct {
		outIdx int
		job    FactorialJob
	}
	fieldMap := make(map[fieldKey]int, 512)
	var fieldKeys []fieldKey
	var groups [][]jobEntry
	for i, j := range jobs {
		fk := fieldKey{j.Ti, j.Ni, j.Mi, j.Wi}
		gi, ok := fieldMap[fk]
		if !ok {
			gi = len(fieldKeys)
			fieldMap[fk] = gi
			fieldKeys = append(fieldKeys, fk)
			groups = append(groups, nil)
		}
		groups[gi] = append(groups[gi], jobEntry{outIdx: i, job: j})
		// Ensure M0 baseline field key exists too
		bk := fieldKey{j.Ti, j.Ni, 0, j.Wi}
		if _, okB := fieldMap[bk]; !okB {
			fieldMap[bk] = len(fieldKeys)
			fieldKeys = append(fieldKeys, bk)
			groups = append(groups, nil)
		}
	}

	type fieldResult struct {
		res     SimResult
		blockDB [NReceivers][NBlocks]float64
	}
	fields := ParallelMap(fieldKeys, workers, func(fk fieldKey) fieldResult {
		r, bdb := runSimulationCore(city, DefaultSimParams(fk.ti, fk.ni, fk.mi, 0, fk.wi, 0))
		return fieldResult{res: r, blockDB: bdb}
	})

	type outPair struct {
		outIdx int
		rec    ScenarioRecord
	}
	groupResults := ParallelMap(groups, workers, func(g []jobEntry) []outPair {
		if len(g) == 0 {
			return nil
		}
		first := g[0].job
		fr := &fields[fieldMap[fieldKey{first.Ti, first.Ni, first.Mi, first.Wi}]]
		br := &fields[fieldMap[fieldKey{first.Ti, first.Ni, 0, first.Wi}]].res
		imp := 0
		if first.Mi != 0 {
			for r := 0; r < NReceivers; r++ {
				if fr.res.ReceiverDayEq[r] < br.ReceiverDayEq[r]-0.25 {
					imp++
				}
			}
		}
		eDelta := 0.0
		if br.TotalLinearE > 0 {
			eDelta = 100.0 * (fr.res.TotalLinearE - br.TotalLinearE) / br.TotalLinearE
		}
		out := make([]outPair, len(g))
		for idx, item := range g {
			j := item.job
			occIdx := evalOccExposure(city, &fr.blockDB, j.Oi, j.Pi, 1.0)
			out[idx] = outPair{
				outIdx: item.outIdx,
				rec: ScenarioRecord{
					ScNum:             j.ScNum,
					Ti:                j.Ti,
					Ni:                j.Ni,
					Mi:                j.Mi,
					Oi:                j.Oi,
					Wi:                j.Wi,
					Pi:                j.Pi,
					LDayEqDB:          fr.res.LDayEqDB,
					LNightDB:          fr.res.LNightDB,
					LMaxDB:            fr.res.LMaxDB,
					MeanHoursAbove55:  fr.res.MeanHoursAbove55,
					OccExposureIdx:    occIdx,
					DistrictDisparity: fr.res.DistrictDisparity,
					JainDistrict:      fr.res.JainDistrict,
					ImprovedCount:     imp,
					EnergyDeltaPct:    eDelta,
					CostUnits:         fr.res.CostUnits,
					TotalLinearE:      fr.res.TotalLinearE,
					DistrictMeanDB:    fr.res.DistrictMeanDB,
				},
			}
		}
		return out
	})

	recs := make([]ScenarioRecord, len(jobs))
	for _, gOut := range groupResults {
		for _, p := range gOut {
			recs[p.outIdx] = p.rec
		}
	}
	return recs
}

func WriteScenarioBatch(ctx *RunContext, recs []ScenarioRecord) {
	ctx.EnsureDir(ctx.OutPath("out/scenarios/sc_00001.csv"))
	hdr := ""
	for i, h := range ScenarioHeaders {
		if i > 0 {
			hdr += ","
		}
		hdr += h
	}
	hdr += "\n"
	small := ctx.Small

	type meta struct {
		rel   string
		bytes int
		h     uint64
	}
	metas := ParallelMap(recs, ctx.Workers, func(r ScenarioRecord) meta {
		rel := fmt.Sprintf("out/scenarios/sc_%05d.csv", r.ScNum)
		disk := rel
		if small {
			disk = filepath.Join("out_small", rel[4:])
		}
		buf := make([]byte, 0, len(hdr)+192)
		buf = append(buf, hdr...)
		buf = append(buf, "sc_"...)
		n := r.ScNum
		buf = append(buf, byte('0'+(n/10000)%10), byte('0'+(n/1000)%10), byte('0'+(n/100)%10), byte('0'+(n/10)%10), byte('0'+n%10))
		buf = append(buf, ',')
		buf = append(buf, TrafficProfiles[r.Ti].Code...)
		buf = append(buf, ',')
		buf = append(buf, NetworkShapes[r.Ni].Code...)
		buf = append(buf, ',')
		buf = append(buf, Mitigations[r.Mi].Code...)
		buf = append(buf, ',')
		buf = append(buf, OccupancyProfiles[r.Oi].Code...)
		buf = append(buf, ',')
		buf = append(buf, WindConditions[r.Wi].Code...)
		buf = append(buf, ',')
		buf = append(buf, PopWeightMaps[r.Pi].Code...)
		buf = append(buf, ',')
		buf = strconv.AppendFloat(buf, r.LDayEqDB, 'f', 6, 64)
		buf = append(buf, ',')
		buf = strconv.AppendFloat(buf, r.LNightDB, 'f', 6, 64)
		buf = append(buf, ',')
		buf = strconv.AppendFloat(buf, r.LMaxDB, 'f', 6, 64)
		buf = append(buf, ',')
		buf = strconv.AppendFloat(buf, r.MeanHoursAbove55, 'f', 6, 64)
		buf = append(buf, ',')
		buf = strconv.AppendFloat(buf, r.OccExposureIdx, 'f', 6, 64)
		buf = append(buf, ',')
		buf = strconv.AppendFloat(buf, r.DistrictDisparity, 'f', 6, 64)
		buf = append(buf, ',')
		buf = strconv.AppendFloat(buf, r.JainDistrict, 'f', 6, 64)
		buf = append(buf, ',')
		buf = strconv.AppendInt(buf, int64(r.ImprovedCount), 10)
		buf = append(buf, ',')
		buf = strconv.AppendFloat(buf, r.EnergyDeltaPct, 'f', 6, 64)
		buf = append(buf, ',')
		buf = strconv.AppendFloat(buf, r.CostUnits, 'f', 1, 64)
		buf = append(buf, '\n')

		if err := os.WriteFile(disk, buf, 0o644); err != nil {
			panic(err)
		}
		return meta{rel: rel, bytes: len(buf), h: FNV1aBytes(buf, FNVOffset)}
	})

	for _, m := range metas {
		hex := fmt.Sprintf("%016x", m.h)
		ctx.Files = append(ctx.Files, FileEntry{
			Path:   m.rel,
			Kind:   "csv",
			Family: "scenario_csv",
			Bytes:  m.bytes,
			Rows:   1,
			Cols:   len(ScenarioHeaders),
			FNV1a:  hex,
		})
		ctx.DetHash = FNV1aBytes([]byte(m.rel), ctx.DetHash)
		ctx.DetHash = FNV1aBytes([]byte(hex), ctx.DetHash)
	}
}
