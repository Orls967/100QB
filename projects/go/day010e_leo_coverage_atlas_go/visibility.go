package main

import (
	"math"
	"sort"
)

type SiteDef struct {
	Name   string
	LatDeg float64
	LonDeg float64
}

type LayoutSpec struct {
	Idx   int
	Code  string
	Name  string
	Sites [NSites]SiteDef
}

// Synthetic Kepulauan Sagara remote ground-station layouts (conceptual coordinates)
var GroundLayouts = []LayoutSpec{
	{0, "L0", "EquatorialCluster", [NSites]SiteDef{
		{"S0_WestAtoll", -1.5, 118.0}, {"S1_NorthReef", 2.0, 121.5}, {"S2_CentralHub", 0.0, 124.0},
		{"S3_EastBay", -2.5, 127.0}, {"S4_SouthCape", -4.0, 129.5},
	}},
	{1, "L1", "ArchipelagicSpread", [NSites]SiteDef{
		{"S0_SumatraRim", 3.5, 98.0}, {"S1_BorneoBay", -1.0, 114.0}, {"S2_SagaraHub", -5.0, 122.0},
		{"S3_BandaIsle", -4.5, 131.0}, {"S4_PapuaEast", -2.0, 139.0},
	}},
	{2, "L2", "MidLatChain", [NSites]SiteDef{
		{"S0_PortAlpha", 22.0, 115.0}, {"S1_PortBeta", 26.0, 120.0}, {"S2_PortGamma", 30.0, 125.0},
		{"S3_PortDelta", 34.0, 130.0}, {"S4_PortEps", 38.0, 135.0},
	}},
	{3, "L3", "HighLatOutposts", [NSites]SiteDef{
		{"S0_OutpostN1", 52.0, 110.0}, {"S1_OutpostN2", 56.0, 120.0}, {"S2_OutpostN3", 60.0, 130.0},
		{"S3_OutpostN4", 63.0, 140.0}, {"S4_OutpostN5", 66.0, 150.0},
	}},
	{4, "L4", "DualHubRemote", [NSites]SiteDef{
		{"S0_EqHub", -3.0, 118.0}, {"S1_EqEast", -2.0, 128.0}, {"S2_MidLink", 18.0, 124.0},
		{"S3_NorthLink", 45.0, 128.0}, {"S4_PolarPost", 64.0, 136.0},
	}},
}

type FailureMode struct {
	Idx  int
	Code string
	Name string
}

var FailureModes = []FailureMode{
	{0, "F0", "Baseline_NoFailure"},
	{1, "F1", "SingleSat_6h_Outage"},
	{2, "F2", "OrbitPlane_4h_Outage"},
	{3, "F3", "GroundStation_3h_Outage"},
}

type HandoverRule struct {
	Idx  int
	Code string
	Name string
}

var HandoverRules = []HandoverRule{
	{0, "R0", "MaxElevation"},
	{1, "R1", "MinSlantRange"},
	{2, "R2", "RetentionAboveMask"},
}

type SimParams struct {
	ArchIdx      int
	IncIdx       int
	PhaseIdx     int
	LayoutIdx    int
	FailureIdx   int
	EpochIdx     int
	MaskDeg      float64
	FailStart    int
	FailDuration int
	FailSatID    int
	FailPlaneID  int
	FailSiteID   int
	RecordTrace  bool
}

func DefaultSimParams(ai, ii, phi, li, fi, ei int) SimParams {
	start := 96 // 08:00 UTC synthetic event onset
	dur := 0
	switch fi {
	case 1:
		dur = 72 // 6h
	case 2:
		dur = 48 // 4h
	case 3:
		dur = 36 // 3h
	}
	return SimParams{
		ArchIdx:      ai,
		IncIdx:       ii,
		PhaseIdx:     phi,
		LayoutIdx:    li,
		FailureIdx:   fi,
		EpochIdx:     ei,
		MaskDeg:      NominalMaskDeg,
		FailStart:    start,
		FailDuration: dur,
		FailSatID:    0,
		FailPlaneID:  0,
		FailSiteID:   2,
		RecordTrace:  false,
	}
}

type RuleMetrics struct {
	ServicePct     float64
	LongestGapMin  float64
	GapCount       int
	HandoverCount  int
	MeanSlantKm    float64
	P95SlantKm     float64
	RecoveryMin    float64
	SiteServicePct [NSites]float64
	JainSite       float64
	GiniSite       float64
	ReconcileErr   int
}

type TraceSeries struct {
	VisCountSite0 []float64
	ServedR0      []float64
	ElevR0        []float64
	SlantR0       []float64
	ActiveFrac    []float64
}

type CoverageResult struct {
	MeanVisSats    float64
	MinVisSats     int
	MaxRadiusErrKm float64
	HorizonViol    int
	NoVisSvcViol   int
	Rules          [3]RuleMetrics
	Trace          *TraceSeries
}

type OrbitGeom struct {
	ArchIdx     int
	NSats       int
	SatPlane    []int
	Pos         []Vec3 // [step * nSats + s]
	MaxRadErrKm float64
}

type SiteGeom struct {
	ArchIdx     int
	NSats       int
	SatPlane    []int
	MaxRadErrKm float64
	Elev        []float64 // [(step * NSites + k) * nSats + s]
	Dist        []float64 // [(step * NSites + k) * nSats + s]
}

// ComputeOrbitGeom precomputes ECEF satellite positions for (arch, inc, phase, epoch).
func ComputeOrbitGeom(ai, ii, phi, ei int) OrbitGeom {
	arch := Constellations[ai]
	incRad := Inclinations[ii].IncDeg * DegToRad
	theta0 := Epochs[ei].ThetaDeg * DegToRad
	rKm := EarthRadiusKm + arch.AltKm
	nRate := AngularRate(rKm)
	nSats := arch.Planes * arch.SatsPerPl
	fFactor := PhasingSchemes[phi].FactorF

	satPlane := make([]int, nSats)
	satRaan := make([]float64, nSats)
	satU0 := make([]float64, nSats)
	idx := 0
	for pl := 0; pl < arch.Planes; pl++ {
		raan := 2.0 * math.Pi * float64(pl) / float64(arch.Planes)
		for s := 0; s < arch.SatsPerPl; s++ {
			satPlane[idx] = pl
			satRaan[idx] = raan
			satU0[idx] = 2.0*math.Pi*float64(s)/float64(arch.SatsPerPl) +
				2.0*math.Pi*float64(pl*fFactor)/float64(nSats)
			idx++
		}
	}

	posArr := make([]Vec3, NSteps*nSats)
	maxRadErr := 0.0
	for step := 0; step < NSteps; step++ {
		tSec := float64(step) * StepSec
		base := step * nSats
		for s := 0; s < nSats; s++ {
			pos := SatPosECEF(rKm, incRad, satRaan[s], satU0[s], nRate, theta0, tSec)
			posArr[base+s] = pos
			rErr := math.Abs(pos.Norm() - rKm)
			if rErr > maxRadErr {
				maxRadErr = rErr
			}
		}
	}
	return OrbitGeom{
		ArchIdx:     ai,
		NSats:       nSats,
		SatPlane:    satPlane,
		Pos:         posArr,
		MaxRadErrKm: maxRadErr,
	}
}

// ComputeSiteGeom precomputes elevation angles and slant ranges for a ground layout.
func ComputeSiteGeom(og *OrbitGeom, li int) SiteGeom {
	layout := GroundLayouts[li]
	var sitePos [NSites]Vec3
	var siteZen [NSites]Vec3
	for k := 0; k < NSites; k++ {
		sitePos[k], siteZen[k] = SiteECEF(layout.Sites[k].LatDeg, layout.Sites[k].LonDeg)
	}
	nSats := og.NSats
	total := NSteps * NSites * nSats
	elev := make([]float64, total)
	dist := make([]float64, total)
	for step := 0; step < NSteps; step++ {
		posBase := step * nSats
		for k := 0; k < NSites; k++ {
			outBase := (step*NSites + k) * nSats
			sp := sitePos[k]
			sz := siteZen[k]
			for s := 0; s < nSats; s++ {
				el, d := ElevationAndSlant(og.Pos[posBase+s], sp, sz)
				elev[outBase+s] = el
				dist[outBase+s] = d
			}
		}
	}
	return SiteGeom{
		ArchIdx:     og.ArchIdx,
		NSats:       nSats,
		SatPlane:    og.SatPlane,
		MaxRadErrKm: og.MaxRadErrKm,
		Elev:        elev,
		Dist:        dist,
	}
}

func SimulateCoverage(p SimParams) CoverageResult {
	og := ComputeOrbitGeom(p.ArchIdx, p.IncIdx, p.PhaseIdx, p.EpochIdx)
	sg := ComputeSiteGeom(&og, p.LayoutIdx)
	return SimulateCoverageWithGeom(p, &sg)
}

func SimulateCoverageWithGeom(p SimParams, sg *SiteGeom) CoverageResult {
	arch := Constellations[p.ArchIdx]
	nSats := sg.NSats
	satPlane := sg.SatPlane

	var trace *TraceSeries
	if p.RecordTrace {
		trace = &TraceSeries{
			VisCountSite0: make([]float64, NSteps),
			ServedR0:      make([]float64, NSteps),
			ElevR0:        make([]float64, NSteps),
			SlantR0:       make([]float64, NSteps),
			ActiveFrac:    make([]float64, NSteps),
		}
	}

	// Per-rule, per-site state
	var curSat [3][NSites]int
	for r := 0; r < 3; r++ {
		for k := 0; k < NSites; k++ {
			curSat[r][k] = -1
		}
	}
	var servedSteps [3][NSites]int
	var gapSteps [3][NSites]int
	var curGap [3][NSites]int
	var maxGap [3][NSites]int
	var gapCount [3][NSites]int
	var handovers [3][NSites]int
	var slants [3][]float64
	var recovMaxSteps [3]int
	var inOutageTail [3][NSites]bool
	var tailSteps [3][NSites]int

	for r := 0; r < 3; r++ {
		slants[r] = make([]float64, 0, NSteps*NSites)
	}

	totalVisSum := 0
	minVis := nSats
	horizonViol := 0
	noVisSvcViol := 0

	satVis := make([]bool, nSats)
	satUp := make([]bool, nSats)

	for step := 0; step < NSteps; step++ {
		inFailWin := p.FailureIdx != 0 && step >= p.FailStart && step < (p.FailStart+p.FailDuration)

		activeSats := 0
		for s := 0; s < nSats; s++ {
			down := false
			if inFailWin {
				if p.FailureIdx == 1 && s == p.FailSatID {
					down = true
				} else if p.FailureIdx == 2 && satPlane[s] == p.FailPlaneID {
					down = true
				}
			}
			satUp[s] = !down
			if !down {
				activeSats++
			}
		}

		for k := 0; k < NSites; k++ {
			siteDown := inFailWin && p.FailureIdx == 3 && k == p.FailSiteID
			visCount := 0
			bestElevIdx := -1
			bestElev := -999.0
			bestSlantIdx := -1
			bestSlant := 1e18

			gBase := (step*NSites + k) * nSats
			elevSlice := sg.Elev[gBase : gBase+nSats]
			distSlice := sg.Dist[gBase : gBase+nSats]

			for s := 0; s < nSats; s++ {
				if !satUp[s] || siteDown {
					satVis[s] = false
					continue
				}
				el := elevSlice[s]
				dist := distSlice[s]
				vis := el >= p.MaskDeg && dist <= arch.MaxSlantKm
				if vis && el < 0.0 {
					horizonViol++
				}
				satVis[s] = vis
				if vis {
					visCount++
					if el > bestElev {
						bestElev = el
						bestElevIdx = s
					}
					if dist < bestSlant {
						bestSlant = dist
						bestSlantIdx = s
					}
				}
			}

			totalVisSum += visCount
			if visCount < minVis {
				minVis = visCount
			}

			// Evaluate 3 handover rules: R0 MaxElev, R1 MinSlant, R2 RetentionAboveMask
			picks := [3]int{bestElevIdx, bestSlantIdx, -1}
			if curSat[2][k] >= 0 && satVis[curSat[2][k]] {
				picks[2] = curSat[2][k]
			} else {
				picks[2] = bestElevIdx
			}

			for r := 0; r < 3; r++ {
				pk := picks[r]
				if visCount == 0 && pk >= 0 {
					noVisSvcViol++
				}
				if pk >= 0 {
					servedSteps[r][k]++
					if curSat[r][k] >= 0 && curSat[r][k] != pk {
						handovers[r][k]++
					}
					curSat[r][k] = pk
					slants[r] = append(slants[r], distSlice[pk])
					if curGap[r][k] > 0 {
						if curGap[r][k] > maxGap[r][k] {
							maxGap[r][k] = curGap[r][k]
						}
						curGap[r][k] = 0
					}
					if inOutageTail[r][k] {
						if tailSteps[r][k] > recovMaxSteps[r] {
							recovMaxSteps[r] = tailSteps[r][k]
						}
						inOutageTail[r][k] = false
						tailSteps[r][k] = 0
					}
				} else {
					gapSteps[r][k]++
					curSat[r][k] = -1
					if curGap[r][k] == 0 {
						gapCount[r][k]++
					}
					curGap[r][k]++
					if p.FailureIdx != 0 && step >= p.FailStart+p.FailDuration {
						if !inOutageTail[r][k] {
							inOutageTail[r][k] = true
						}
						tailSteps[r][k]++
					}
				}
			}

			if trace != nil && k == 0 {
				trace.VisCountSite0[step] = float64(visCount)
				if picks[0] >= 0 {
					trace.ServedR0[step] = 1.0
					trace.ElevR0[step] = elevSlice[picks[0]]
					trace.SlantR0[step] = distSlice[picks[0]]
				}
				trace.ActiveFrac[step] = float64(activeSats) / float64(nSats)
			}
		}
	}

	var out CoverageResult
	out.MeanVisSats = float64(totalVisSum) / float64(NSteps*NSites)
	out.MinVisSats = minVis
	out.MaxRadiusErrKm = sg.MaxRadErrKm
	out.HorizonViol = horizonViol
	out.NoVisSvcViol = noVisSvcViol
	out.Trace = trace

	var sortScratch []float64
	for r := 0; r < 3; r++ {
		totServed := 0
		totGaps := 0
		totGapCnt := 0
		totHO := 0
		longest := 0
		var sitePcts [NSites]float64
		for k := 0; k < NSites; k++ {
			if curGap[r][k] > maxGap[r][k] {
				maxGap[r][k] = curGap[r][k]
			}
			if inOutageTail[r][k] && tailSteps[r][k] > recovMaxSteps[r] {
				recovMaxSteps[r] = tailSteps[r][k]
			}
			totServed += servedSteps[r][k]
			totGaps += gapSteps[r][k]
			totGapCnt += gapCount[r][k]
			totHO += handovers[r][k]
			if maxGap[r][k] > longest {
				longest = maxGap[r][k]
			}
			sitePcts[k] = 100.0 * float64(servedSteps[r][k]) / float64(NSteps)
		}
		p95 := 0.0
		if len(slants[r]) > 0 {
			if cap(sortScratch) < len(slants[r]) {
				sortScratch = make([]float64, len(slants[r]))
			} else {
				sortScratch = sortScratch[:len(slants[r])]
			}
			copy(sortScratch, slants[r])
			sort.Float64s(sortScratch)
			p95 = Quantile(sortScratch, 0.95)
		}
		recErr := (totServed + totGaps) - (NSteps * NSites)
		if recErr < 0 {
			recErr = -recErr
		}
		out.Rules[r] = RuleMetrics{
			ServicePct:     100.0 * float64(totServed) / float64(NSteps*NSites),
			LongestGapMin:  float64(longest) * (StepSec / 60.0),
			GapCount:       totGapCnt,
			HandoverCount:  totHO,
			MeanSlantKm:    Mean(slants[r]),
			P95SlantKm:     p95,
			RecoveryMin:    float64(recovMaxSteps[r]) * (StepSec / 60.0),
			SiteServicePct: sitePcts,
			JainSite:       JainEquity(sitePcts[:]),
			GiniSite:       GiniCoeff(sitePcts[:]),
			ReconcileErr:   recErr,
		}
	}
	return out
}
