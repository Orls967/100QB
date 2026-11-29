package main

import "math"

const (
	EarthRadiusKm  = 6371.0
	MuEarthKm3S2   = 398600.4418
	OmegaEarthRadS = 7.2921159e-5
	StepSec        = 300.0
	NSteps         = 288
	NSites         = 5
	NominalMaskDeg = 15.0
	DegToRad       = math.Pi / 180.0
	RadToDeg       = 180.0 / math.Pi
)

type Vec3 struct {
	X, Y, Z float64
}

func (v Vec3) Norm() float64 {
	return math.Sqrt(v.X*v.X + v.Y*v.Y + v.Z*v.Z)
}

func (v Vec3) Sub(o Vec3) Vec3 {
	return Vec3{v.X - o.X, v.Y - o.Y, v.Z - o.Z}
}

func (v Vec3) Dot(o Vec3) float64 {
	return v.X*o.X + v.Y*o.Y + v.Z*o.Z
}

type ConstellationArch struct {
	Idx         int
	Code        string
	Name        string
	Planes      int
	SatsPerPl   int
	AltKm       float64
	MaxSlantKm  float64
}

var Constellations = []ConstellationArch{
	{0, "A0", "3x4_550km", 3, 4, 550.0, 2100.0},
	{1, "A1", "4x4_600km", 4, 4, 600.0, 2250.0},
	{2, "A2", "4x6_550km", 4, 6, 550.0, 2100.0},
	{3, "A3", "6x4_800km", 6, 4, 800.0, 2750.0},
	{4, "A4", "6x6_600km", 6, 6, 600.0, 2250.0},
	{5, "A5", "3x8_1000km", 3, 8, 1000.0, 3250.0},
	{6, "A6", "8x4_550km", 8, 4, 550.0, 2100.0},
	{7, "A7", "6x8_750km", 6, 8, 750.0, 2650.0},
}

type InclinationSpec struct {
	Idx    int
	Code   string
	IncDeg float64
}

var Inclinations = []InclinationSpec{
	{0, "I0", 25.0},
	{1, "I1", 45.0},
	{2, "I2", 65.0},
	{3, "I3", 86.0},
}

type PhasingSpec struct {
	Idx     int
	Code    string
	FactorF int
}

var PhasingSchemes = []PhasingSpec{
	{0, "PH0", 0},
	{1, "PH1", 1},
	{2, "PH2", 2},
	{3, "PH3", 3},
}

type EpochSpec struct {
	Idx      int
	Code     string
	ThetaDeg float64
}

var Epochs = []EpochSpec{
	{0, "E0", 0.0},
	{1, "E1", 90.0},
	{2, "E2", 180.0},
	{3, "E3", 270.0},
}

func AngularRate(rKm float64) float64 {
	return math.Sqrt(MuEarthKm3S2 / (rKm * rKm * rKm))
}

func KeplerPeriodSec(rKm float64) float64 {
	return 2.0 * math.Pi / AngularRate(rKm)
}

func HorizonMaxSlantKm(rKm, maskDeg float64) float64 {
	eps := maskDeg * DegToRad
	re := EarthRadiusKm
	return -re*math.Sin(eps) + math.Sqrt(rKm*rKm-re*re*math.Cos(eps)*math.Cos(eps))
}

func SatPosECEF(rKm, incRad, raanRad, u0Rad, nRadS, theta0Rad, tSec float64) Vec3 {
	u := u0Rad + nRadS*tSec
	cu := math.Cos(u)
	su := math.Sin(u)
	co := math.Cos(raanRad)
	so := math.Sin(raanRad)
	ci := math.Cos(incRad)
	si := math.Sin(incRad)

	xECI := rKm * (co*cu - so*su*ci)
	yECI := rKm * (so*cu + co*su*ci)
	zECI := rKm * (su * si)

	thetaG := theta0Rad + OmegaEarthRadS*tSec
	cg := math.Cos(thetaG)
	sg := math.Sin(thetaG)

	return Vec3{
		X: xECI*cg + yECI*sg,
		Y: -xECI*sg + yECI*cg,
		Z: zECI,
	}
}

func SiteECEF(latDeg, lonDeg float64) (Vec3, Vec3) {
	lat := latDeg * DegToRad
	lon := lonDeg * DegToRad
	ux := math.Cos(lat) * math.Cos(lon)
	uy := math.Cos(lat) * math.Sin(lon)
	uz := math.Sin(lat)
	return Vec3{EarthRadiusKm * ux, EarthRadiusKm * uy, EarthRadiusKm * uz}, Vec3{ux, uy, uz}
}

func ElevationAndSlant(sat, sitePos, siteZenith Vec3) (float64, float64) {
	d := sat.Sub(sitePos)
	slant := d.Norm()
	if slant <= 1e-12 {
		return 90.0, 0.0
	}
	sinE := d.Dot(siteZenith) / slant
	if sinE > 1.0 {
		sinE = 1.0
	} else if sinE < -1.0 {
		sinE = -1.0
	}
	return math.Asin(sinE) * RadToDeg, slant
}
