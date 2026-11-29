package main

import (
	"fmt"
	"math"
)

func RunSelftest() (int, error) {
	fmt.Println("[selftest] Starting LeoCoverageAtlas (Kepulauan Sagara) self-test suite...")

	// 1. Circular orbit radius & Kepler period match
	rKm := EarthRadiusKm + 600.0
	tPeriod := KeplerPeriodSec(rKm)
	nRate := AngularRate(rKm)
	tExpected := 2.0 * math.Pi * math.Sqrt(math.Pow(rKm, 3)/MuEarthKm3S2)
	if math.Abs(tPeriod-tExpected) > 1e-9 {
		return 0, fmt.Errorf("1. Kepler period mismatch: %g vs %g", tPeriod, tExpected)
	}
	maxRadErr := 0.0
	for k := 0; k < 288; k++ {
		p := SatPosECEF(rKm, 45.0*DegToRad, 0.3, 0.7, nRate, 0.2, float64(k)*StepSec)
		err := math.Abs(p.Norm() - rKm)
		if err > maxRadErr {
			maxRadErr = err
		}
	}
	if maxRadErr > 1e-9 {
		return 0, fmt.Errorf("1. Radius error %g > 1e-9", maxRadErr)
	}
	fmt.Printf("  [OK] 1. Circular radius (max_err=%.2e km) & Kepler period (%.2f s) exact\n", maxRadErr, tPeriod)

	// 2. Zenith 90 deg & below-horizon invisible fixtures
	sitePos, siteZen := SiteECEF(0.0, 0.0)
	zenSat := Vec3{rKm, 0.0, 0.0}
	elZ, distZ := ElevationAndSlant(zenSat, sitePos, siteZen)
	antiSat := Vec3{-rKm, 0.0, 0.0}
	elA, _ := ElevationAndSlant(antiSat, sitePos, siteZen)
	if math.Abs(elZ-90.0) > 1e-9 || math.Abs(distZ-600.0) > 1e-9 || elA >= 0.0 {
		return 0, fmt.Errorf("2. Zenith/horizon fixture failed: elZ=%g distZ=%g elA=%g", elZ, distZ, elA)
	}
	fmt.Printf("  [OK] 2. Zenith elevation=%.6f deg (slant=%.1f km) & antipode=%.2f deg\n", elZ, distZ, elA)

	// 3. Impossible mask (89.9 deg) zero service & outage monotonicity
	pZero := DefaultSimParams(0, 0, 0, 0, 0, 0)
	pZero.MaskDeg = 89.9
	rZero := SimulateCoverage(pZero)
	if rZero.Rules[0].ServicePct > 0.5 || rZero.NoVisSvcViol > 0 {
		return 0, fmt.Errorf("3. High mask fixture failed: svc=%g noVisViol=%d", rZero.Rules[0].ServicePct, rZero.NoVisSvcViol)
	}
	pBase := DefaultSimParams(0, 1, 1, 1, 0, 0)
	pFail := DefaultSimParams(0, 1, 1, 1, 2, 0)
	rBase := SimulateCoverage(pBase)
	rFail := SimulateCoverage(pFail)
	if rFail.Rules[0].ServicePct > rBase.Rules[0].ServicePct+1e-9 {
		return 0, fmt.Errorf("3. Plane outage increased service: %g > %g", rFail.Rules[0].ServicePct, rBase.Rules[0].ServicePct)
	}
	fmt.Printf("  [OK] 3. No-vis zero service & plane outage drop (%.2f%% -> %.2f%%)\n", rBase.Rules[0].ServicePct, rFail.Rules[0].ServicePct)

	// 4. Discrete reconciliation & Jain/Gini 5-site fixtures
	if rBase.Rules[0].ReconcileErr != 0 || rFail.Rules[2].ReconcileErr != 0 {
		return 0, fmt.Errorf("4. Discrete reconciliation error != 0")
	}
	unif := []float64{80, 80, 80, 80, 80}
	skew := []float64{100, 0, 0, 0, 0}
	ju, js := JainEquity(unif), JainEquity(skew)
	gu, gs := GiniCoeff(unif), GiniCoeff(skew)
	if math.Abs(ju-1.0) > 1e-12 || math.Abs(js-0.2) > 1e-12 || math.Abs(gu) > 1e-12 || math.Abs(gs-0.8) > 1e-12 {
		return 0, fmt.Errorf("4. Jain/Gini fixture mismatch")
	}
	fmt.Printf("  [OK] 4. Discrete reconciliation=0 & 5-site Jain/Gini ([%.2f,%.2f], [%.2f,%.2f])\n", js, ju, gu, gs)

	// 5. SplitMix64 deterministic seed derivation
	sCheck := DeriveSeed(51, 42)
	if DeriveSeed(51, 42) != sCheck {
		return 0, fmt.Errorf("5. Seed non-deterministic")
	}
	fmt.Printf("  [OK] 5. SplitMix64 deterministic seed verified (%016x)\n", sCheck)
	fmt.Println("[selftest] Finished with 0 failure(s).")
	return 5, nil
}
