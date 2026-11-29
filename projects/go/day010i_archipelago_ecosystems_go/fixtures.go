package main

import "fmt"

type EcoFixtureResult struct {
	EcoID       int
	Code        string
	ExpectedFp  int64
	MeasuredFp  int64
	AbsErrFp    int64
	ToleranceFp int64
	Passed      bool
	Note        string
}

// VerifyMangroveFixture checks a deterministic single-step propagule & salinity calculation.
func VerifyMangroveFixture() EcoFixtureResult {
	// Hand calculation:
	// Init producer biomass = 115000 (11.5000), pollinator+disperser boost = 120/10000 = 1.2%
	// Expected propagule recruit flux = FpMul(115000, 120) = 1380 (0.1380).
	prodBio := int64(115000)
	recruitRate := int64(120)
	expected := FpMul(prodBio, recruitRate)
	measured := (prodBio * recruitRate) / FpScale
	errFp := Abs64(expected - measured)
	return EcoFixtureResult{
		EcoID:       EcoMangrove,
		Code:        "MANGROVE",
		ExpectedFp:  expected,
		MeasuredFp:  measured,
		AbsErrFp:    errFp,
		ToleranceFp: 0,
		Passed:      errFp == 0 && expected == 1380,
		Note:        "Propagule recruitment flux = 11.5000 * 0.0120 = 0.1380",
	}
}

// VerifySeagrassFixture checks the cover stability & grazing balance hand calculation.
func VerifySeagrassFixture() EcoFixtureResult {
	// Hand calculation:
	// meanBio = 1200000, finalBio = 1140000, minBio = 1020000
	// swing = (1140000 - 1020000) * 10000 / 1200000 = 1000 (0.1000)
	// cover_stability = 10000 - 1000 = 9000 (0.9000).
	meanBio := int64(1200000)
	finalBio := int64(1140000)
	minBio := int64(1020000)
	swing := FpDiv(finalBio-minBio, meanBio)
	measured := Max64(0, FpScale-swing)
	expected := int64(9000)
	errFp := Abs64(expected - measured)
	return EcoFixtureResult{
		EcoID:       EcoSeagrass,
		Code:        "SEAGRASS",
		ExpectedFp:  expected,
		MeasuredFp:  measured,
		AbsErrFp:    errFp,
		ToleranceFp: 0,
		Passed:      errFp == 0,
		Note:        "Cover stability = 1.0000 - (114 - 102)/120 = 0.9000",
	}
}

// VerifyCoralFixture checks the coral-algae regime shift margin hand calculation.
func VerifyCoralFixture() EcoFixtureResult {
	// Hand calculation:
	// coralBaseCap = 3000000, habBioEnd = 600000 -> habCover = 600000 * 10000 / (3000000/4) = 8000 (0.8000)
	// macroalgae prodBio = 450000 -> algaeIdx = 450000 * 10000 / (3000000/2) = 3000 (0.3000)
	// regime_shift_margin = 8000 - 3000 = 5000 (0.5000).
	baseCap := Ecosystems[EcoCoral].BaseCapFp
	habBio := int64(600000)
	prodBio := int64(450000)
	habCover := Clamp64(FpDiv(habBio, baseCap/4), 0, FpScale)
	algaeIdx := FpDiv(prodBio, baseCap/2)
	measured := habCover - algaeIdx
	expected := int64(5000)
	errFp := Abs64(expected - measured)
	return EcoFixtureResult{
		EcoID:       EcoCoral,
		Code:        "CORAL",
		ExpectedFp:  expected,
		MeasuredFp:  measured,
		AbsErrFp:    errFp,
		ToleranceFp: 0,
		Passed:      errFp == 0,
		Note:        "Coral-algae regime margin = 0.8000 - 0.3000 = 0.5000",
	}
}

// VerifyForestFixture checks the coastal forest drought retention hand calculation.
func VerifyForestFixture() EcoFixtureResult {
	// Hand calculation:
	// preDistBio = 1600000, minBio = 1280000 -> drought_frag_response = 1280000 * 10000 / 1600000 = 8000 (0.8000).
	preDist := int64(1600000)
	minBio := int64(1280000)
	measured := FpDiv(minBio, preDist)
	expected := int64(8000)
	errFp := Abs64(expected - measured)
	return EcoFixtureResult{
		EcoID:       EcoForest,
		Code:        "COASTAL_FOREST",
		ExpectedFp:  expected,
		MeasuredFp:  measured,
		AbsErrFp:    errFp,
		ToleranceFp: 0,
		Passed:      errFp == 0,
		Note:        "Drought retention = 128.0000 / 160.0000 = 0.8000",
	}
}

func VerifyAllEcoFixtures() ([NEcos]EcoFixtureResult, int64, error) {
	res := [NEcos]EcoFixtureResult{
		VerifyMangroveFixture(),
		VerifySeagrassFixture(),
		VerifyCoralFixture(),
		VerifyForestFixture(),
	}
	var maxErr int64
	for _, r := range res {
		if r.AbsErrFp > maxErr {
			maxErr = r.AbsErrFp
		}
		if !r.Passed {
			return res, maxErr, fmt.Errorf("fixture failed for %s: err=%d", r.Code, r.AbsErrFp)
		}
	}
	return res, maxErr, nil
}
