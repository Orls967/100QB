package main

import "math"

type RoadClass int

const (
	RoadArterial RoadClass = iota
	RoadRing
	RoadCross
)

type RoadSegment struct {
	ID           int
	Code         string
	X1, Y1       float64
	X2, Y2       float64
	MidX, MidY   float64
	Class        RoadClass
	BaseFlowVehH float64
	BaseSpeedKmh float64
	SpeedTreated bool // eligible for M1 (12 segments) or M4 (4 segments)
	SpeedBlend   bool
	SurfTreated  bool // eligible for M2 (8 segments) or M4 (3 segments)
	SurfBlend    bool
	BarrierID    int // 0..5 for 6 barrier-eligible corridors in M3 (0..1 in M4), -1 otherwise
}

type FixedSource struct {
	ID         int
	Code       string
	Kind       string // "Port", "Depot", "PowerGen", "Factory", "Terminal"
	X, Y       float64
	BasePowerW float64 // synthetic base sound power level L_W (dB)
	NightScale float64 // relative linear multiplier during night blocks
}

type ReceiverKind int

const (
	RecvResidential ReceiverKind = iota
	RecvSchool
	RecvMixed
)

type Receiver struct {
	ID       int
	Code     string
	District int // 0..3
	Kind     ReceiverKind
	X, Y     float64
}

type CityModel struct {
	Roads     [NRoads]RoadSegment
	Fixed     [NFixed]FixedSource
	Receivers [NReceivers]Receiver
	// Precomputed geometry: [receiver][source]
	DistM     [NReceivers][NSources]float64
	DirX      [NReceivers][NSources]float64 // unit vector from source to receiver
	DirY      [NReceivers][NSources]float64
	BaseScrDB [NReceivers][NSources]float64 // synthetic building diffraction screening (>= 0)
	CrossBar  [NReceivers][NSources][6]bool // whether LoS crosses barrier corridor 0..5
	// Precomputed static propagation tables for zero-log10 inner loops
	DistAtten [NReceivers][NSources]float64
	MitigScr  [5][NReceivers][NSources]float64
	WindBase  [3][NReceivers][NSources]float64
}

func BuildKotaSenandika() CityModel {
	var c CityModel

	// 24 deterministic road segments on [0, 2400] x [0, 2400] m
	type rawRoad struct {
		x1, y1, x2, y2 float64
		cls            RoadClass
		flow           float64
		spd            float64
		sp1, sp4       bool
		sf2, sf4       bool
		bar            int
	}
	rawRoads := [NRoads]rawRoad{
		// Central East-West & North-South arterials (8)
		{200, 1200, 800, 1200, RoadArterial, 1350, 60, true, true, true, true, 0},
		{800, 1200, 1600, 1200, RoadArterial, 1650, 65, true, true, true, true, 1},
		{1600, 1200, 2200, 1200, RoadArterial, 1300, 60, true, false, true, false, 2},
		{1200, 200, 1200, 800, RoadArterial, 1250, 60, true, false, true, false, -1},
		{1200, 800, 1200, 1600, RoadArterial, 1600, 65, true, true, true, true, 3},
		{1200, 1600, 1200, 2200, RoadArterial, 1200, 60, true, false, true, false, -1},
		{600, 600, 1200, 1200, RoadArterial, 1100, 55, true, false, false, false, 4},
		{1200, 1200, 1800, 1800, RoadArterial, 1150, 55, true, false, false, false, 5},
		// Outer Ring Bypass segments (8)
		{300, 300, 1200, 300, RoadRing, 950, 70, true, false, true, false, -1},
		{1200, 300, 2100, 300, RoadRing, 980, 70, true, false, true, false, -1},
		{2100, 300, 2100, 1200, RoadRing, 1020, 70, true, true, false, false, -1},
		{2100, 1200, 2100, 2100, RoadRing, 940, 70, false, false, false, false, -1},
		{2100, 2100, 1200, 2100, RoadRing, 900, 70, false, false, false, false, -1},
		{1200, 2100, 300, 2100, RoadRing, 920, 70, false, false, false, false, -1},
		{300, 2100, 300, 1200, RoadRing, 960, 70, false, false, false, false, -1},
		{300, 1200, 300, 300, RoadRing, 980, 70, true, false, false, false, -1},
		// Cross / Connector streets (8)
		{300, 750, 1200, 750, RoadCross, 620, 45, false, false, false, false, -1},
		{1200, 750, 2100, 750, RoadCross, 650, 45, false, false, false, false, -1},
		{300, 1650, 1200, 1650, RoadCross, 640, 45, false, false, false, false, -1},
		{1200, 1650, 2100, 1650, RoadCross, 610, 45, false, false, false, false, -1},
		{750, 300, 750, 1200, RoadCross, 680, 50, false, false, false, false, -1},
		{750, 1200, 750, 2100, RoadCross, 660, 50, false, false, false, false, -1},
		{1650, 300, 1650, 1200, RoadCross, 670, 50, false, false, false, false, -1},
		{1650, 1200, 1650, 2100, RoadCross, 630, 50, false, false, false, false, -1},
	}

	codes := [NRoads]string{
		"R00", "R01", "R02", "R03", "R04", "R05", "R06", "R07",
		"R08", "R09", "R10", "R11", "R12", "R13", "R14", "R15",
		"R16", "R17", "R18", "R19", "R20", "R21", "R22", "R23",
	}
	for i, rr := range rawRoads {
		c.Roads[i] = RoadSegment{
			ID:           i,
			Code:         codes[i],
			X1:           rr.x1,
			Y1:           rr.y1,
			X2:           rr.x2,
			Y2:           rr.y2,
			MidX:         0.5 * (rr.x1 + rr.x2),
			MidY:         0.5 * (rr.y1 + rr.y2),
			Class:        rr.cls,
			BaseFlowVehH: rr.flow,
			BaseSpeedKmh: rr.spd,
			SpeedTreated: rr.sp1,
			SpeedBlend:   rr.sp4,
			SurfTreated:  rr.sf2,
			SurfBlend:    rr.sf4,
			BarrierID:    rr.bar,
		}
	}

	// 8 Fixed sources (synthetic port, depots, generators, plants)
	c.Fixed = [NFixed]FixedSource{
		{0, "F00", "PortEast", 2050, 1050, 70.5, 0.85},
		{1, "F01", "FreightDepotW", 380, 520, 67.0, 0.90},
		{2, "F02", "PowerGenNW", 520, 1980, 69.5, 0.95},
		{3, "F03", "RailYardC", 1320, 1120, 68.0, 0.75},
		{4, "F04", "FactoryNE", 1920, 1880, 67.5, 0.55},
		{5, "F05", "TerminalSW", 640, 420, 65.5, 0.45},
		{6, "F06", "SubstationSE", 1780, 560, 64.5, 0.92},
		{7, "F07", "LogisticsN", 1120, 1960, 66.5, 0.80},
	}

	// 64 Receivers: 16 per district (4x4 grid inside each quadrant)
	// D0: x<1200, y<1200 (SW); D1: x<1200, y>=1200 (NW); D2: x>=1200, y>=1200 (NE); D3: x>=1200, y<1200 (SE)
	quadOffsets := [NDistricts][2]float64{
		{150, 150},   // D0 SW
		{150, 1350},  // D1 NW
		{1350, 1350}, // D2 NE
		{1350, 150},  // D3 SE
	}
	idx := 0
	for d := 0; d < NDistricts; d++ {
		ox, oy := quadOffsets[d][0], quadOffsets[d][1]
		for gy := 0; gy < 4; gy++ {
			for gx := 0; gx < 4; gx++ {
				x := ox + float64(gx)*280.0
				y := oy + float64(gy)*280.0
				kind := RecvResidential
				if (gx+gy)%5 == 0 {
					kind = RecvSchool
				} else if gx == 2 && gy == 2 {
					kind = RecvMixed
				}
				c.Receivers[idx] = Receiver{
					ID:       idx,
					Code:     "P" + twoDigits(idx),
					District: d,
					Kind:     kind,
					X:        x,
					Y:        y,
				}
				idx++
			}
		}
	}

	// Barrier corridor lines (slightly offset parallel to the 6 barrier-eligible roads)
	type seg struct{ x1, y1, x2, y2 float64 }
	var barLines [6]seg
	for _, r := range c.Roads {
		if r.BarrierID >= 0 && r.BarrierID < 6 {
			barLines[r.BarrierID] = seg{r.X1, r.Y1, r.X2, r.Y2}
		}
	}

	// Precompute receiver-to-source distances, unit directions, building screening, and barrier intersections
	for i := 0; i < NReceivers; i++ {
		rx, ry := c.Receivers[i].X, c.Receivers[i].Y
		for j := 0; j < NRoads; j++ {
			r := c.Roads[j]
			d, px, py := PointToSegmentDist(rx, ry, r.X1, r.Y1, r.X2, r.Y2)
			if d < MinRoadDistM {
				d = MinRoadDistM
			}
			c.DistM[i][j] = d
			dx, dy := rx-px, ry-py
			norm := math.Hypot(dx, dy)
			if norm > 1e-9 {
				c.DirX[i][j] = dx / norm
				c.DirY[i][j] = dy / norm
			}
			// Synthetic urban building diffraction proxy: grows smoothly with distance up to 4.5 dB
			c.BaseScrDB[i][j] = 4.5 * (1.0 - math.Exp(-d/450.0))
			for b := 0; b < 6; b++ {
				if SegmentsIntersect(rx, ry, r.MidX, r.MidY, barLines[b].x1, barLines[b].y1, barLines[b].x2, barLines[b].y2) || r.BarrierID == b {
					if d < 650.0 {
						c.CrossBar[i][j][b] = true
					}
				}
			}
		}
		for k := 0; k < NFixed; k++ {
			fs := c.Fixed[k]
			sIdx := NRoads + k
			dx, dy := rx-fs.X, ry-fs.Y
			d := math.Hypot(dx, dy)
			if d < MinFixedDistM {
				d = MinFixedDistM
			}
			c.DistM[i][sIdx] = d
			norm := math.Hypot(dx, dy)
			if norm > 1e-9 {
				c.DirX[i][sIdx] = dx / norm
				c.DirY[i][sIdx] = dy / norm
			}
			c.BaseScrDB[i][sIdx] = 4.5 * (1.0 - math.Exp(-d/450.0))
			for b := 0; b < 6; b++ {
				if SegmentsIntersect(rx, ry, fs.X, fs.Y, barLines[b].x1, barLines[b].y1, barLines[b].x2, barLines[b].y2) {
					c.CrossBar[i][sIdx][b] = true
				}
			}
		}
	}

	// Precompute static distance attenuation, mitigation screening, and base wind correction
	for i := 0; i < NReceivers; i++ {
		for s := 0; s < NSources; s++ {
			c.DistAtten[i][s] = DistanceAttenDB(c.DistM[i][s], s < NRoads)
			for mi := 0; mi < 5; mi++ {
				mt := Mitigations[mi]
				scr := c.BaseScrDB[i][s]
				if mt.BarrierCount > 0 {
					for bar := 0; bar < mt.BarrierCount; bar++ {
						if c.CrossBar[i][s][bar] {
							scr += mt.BarrierAttDB
							break
						}
					}
				}
				c.MitigScr[mi][i][s] = scr
			}
			for wi := 0; wi < 3; wi++ {
				c.WindBase[wi][i][s] = WindCorrectionDB(c.DirX[i][s], c.DirY[i][s], WindConditions[wi], 0.0)
			}
		}
	}
	return c
}

func twoDigits(n int) string {
	return string([]byte{byte('0' + n/10), byte('0' + n%10)})
}

// PointToSegmentDist returns Euclidean distance from (px, py) to segment (x1,y1)-(x2,y2) and closest point.
func PointToSegmentDist(px, py, x1, y1, x2, y2 float64) (float64, float64, float64) {
	vx, vy := x2-x1, y2-y1
	wx, wy := px-x1, py-y1
	len2 := vx*vx + vy*vy
	if len2 <= 1e-12 {
		return math.Hypot(wx, wy), x1, y1
	}
	t := (wx*vx + wy*vy) / len2
	if t < 0 {
		t = 0
	} else if t > 1 {
		t = 1
	}
	cx, cy := x1+t*vx, y1+t*vy
	return math.Hypot(px-cx, py-cy), cx, cy
}

func orient2D(ax, ay, bx, by, cx, cy float64) float64 {
	return (bx-ax)*(cy-ay) - (by-ay)*(cx-ax)
}

// SegmentsIntersect checks strict/proper segment crossing for barrier line-of-sight screening.
func SegmentsIntersect(ax, ay, bx, by, cx, cy, dx, dy float64) bool {
	o1 := orient2D(ax, ay, bx, by, cx, cy)
	o2 := orient2D(ax, ay, bx, by, dx, dy)
	o3 := orient2D(cx, cy, dx, dy, ax, ay)
	o4 := orient2D(cx, cy, dx, dy, bx, by)
	return (o1*o2 < 0) && (o3*o4 < 0)
}
