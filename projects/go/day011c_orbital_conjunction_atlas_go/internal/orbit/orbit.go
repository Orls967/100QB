package orbit

import (
	"fmt"
	"math"
	"strings"

	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/config"
	"github.com/Orls967/100QB/go/day011c_orbital_conjunction_atlas_go/internal/rng"
)

const SyntheticEarthRadiusKm = 6371.0

type OrbitElements struct {
	AltKm     float64
	IncRad    float64
	Ecc       float64
	Phase0Rad float64
	OmegaRad  float64
	DragCoeff float64
}

type Vec3 struct {
	X float64
	Y float64
	Z float64
}

type OrbitFixtureResult struct {
	FixtureID    string
	ObservedDist float64
	ExpectedDist float64
	RiskProb     float64
	Passed       bool
}

func PropagateSynthetic(el OrbitElements, step int, weatherDragMult float64) Vec3 {
	r := SyntheticEarthRadiusKm + el.AltKm*(1.0-0.00015*el.DragCoeff*weatherDragMult*float64(step)/256.0)
	if el.Ecc > 0.01 {
		r = r * (1.0 - el.Ecc*0.25*math.Cos(el.Phase0Rad+0.04*float64(step)))
	}
	theta := el.Phase0Rad + el.OmegaRad*float64(step)
	x := r * math.Cos(theta)
	y := r * math.Sin(theta) * math.Cos(el.IncRad)
	z := r * math.Sin(theta) * math.Sin(el.IncRad)
	return Vec3{X: x, Y: y, Z: z}
}

func DistanceKm(a, b Vec3) float64 {
	dx := a.X - b.X
	dy := a.Y - b.Y
	dz := a.Z - b.Z
	return math.Sqrt(dx*dx + dy*dy + dz*dz)
}

// SyntheticPc estimates bounded synthetic collision probability in [0, 1] from miss distance and combined uncertainty.
func SyntheticPc(missKm, combinedSigmaKm float64) float64 {
	if combinedSigmaKm <= 1e-6 {
		if missKm < 0.1 {
			return 1.0
		}
		return 0.0
	}
	z := missKm / combinedSigmaKm
	p := math.Exp(-0.5 * z * z)
	if p < 0 {
		return 0
	}
	if p > 1 {
		return 1
	}
	return p
}

func VerifyOrbitFixtures() []OrbitFixtureResult {
	// 1. Co-located identical state -> distance = 0
	e1 := OrbitElements{AltKm: 550, IncRad: 0.9, Ecc: 0, Phase0Rad: 0, OmegaRad: 0.05, DragCoeff: 0}
	p1 := PropagateSynthetic(e1, 0, 1.0)
	dZero := DistanceKm(p1, p1)

	// 2. Opposite-direction head-on at phase 0 vs pi -> distance = 2 * R
	eOpp := OrbitElements{AltKm: 550, IncRad: 0.9, Ecc: 0, Phase0Rad: math.Pi, OmegaRad: -0.05, DragCoeff: 0}
	pOpp := PropagateSynthetic(eOpp, 0, 1.0)
	dOpp := DistanceKm(p1, pOpp)
	expOpp := 2.0 * (SyntheticEarthRadiusKm + 550.0)

	// 3. Zenith / polar separation (phase pi/2, equatorial vs polar)
	eEq := OrbitElements{AltKm: 720, IncRad: 0, Ecc: 0, Phase0Rad: math.Pi / 2, OmegaRad: 0.05, DragCoeff: 0}
	ePol := OrbitElements{AltKm: 720, IncRad: math.Pi / 2, Ecc: 0, Phase0Rad: math.Pi / 2, OmegaRad: 0.05, DragCoeff: 0}
	dZen := DistanceKm(PropagateSynthetic(eEq, 0, 1.0), PropagateSynthetic(ePol, 0, 1.0))
	expZen := math.Sqrt(2.0) * (SyntheticEarthRadiusKm + 720.0)

	// 4. Bounded probability check
	pcClose := SyntheticPc(0.2, 0.5)
	pcFar := SyntheticPc(50.0, 0.5)

	return []OrbitFixtureResult{
		{"FIX_COLOCATED_ZERO", dZero, 0.0, SyntheticPc(dZero, 0.5), math.Abs(dZero) < 1e-9},
		{"FIX_OPPOSITE_HEAD_ON", dOpp, expOpp, pcFar, math.Abs(dOpp-expOpp) < 1e-6},
		{"FIX_ZENITH_POLAR_ORTHO", dZen, expZen, pcFar, math.Abs(dZen-expZen) < 1e-6},
		{"FIX_PC_BOUNDED_CLOSE", 0.2, 0.2, pcClose, pcClose > 0.8 && pcClose <= 1.0},
		{"FIX_PC_BOUNDED_FAR", 50.0, 50.0, pcFar, pcFar >= 0.0 && pcFar < 1e-6},
	}
}

func FormatOrbitFixturesCSV(rows []OrbitFixtureResult) string {
	var sb strings.Builder
	sb.WriteString("fixture_id,observed_dist_km,expected_dist_km,synthetic_pc,passed\n")
	for _, r := range rows {
		sb.WriteString(fmt.Sprintf("%s,%.6f,%.6f,%.6f,%t\n", r.FixtureID, r.ObservedDist, r.ExpectedDist, r.RiskProb, r.Passed))
	}
	return sb.String()
}

func RiskFpFromApproach(missFp, sigmaFp int64) int64 {
	missKm := float64(missFp) / float64(config.FpScale)
	sigKm := float64(sigmaFp) / float64(config.FpScale)
	return rng.FpClamp(int64(SyntheticPc(missKm, sigKm)*float64(config.FpScale)), 0, config.FpScale)
}
