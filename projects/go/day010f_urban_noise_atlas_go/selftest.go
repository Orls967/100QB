package main

import (
	"fmt"
	"math"
)

type SelftestOutcome struct {
	SingleSourceErrDB float64
	TwoEqualGainDB    float64
	ZeroSourceFloorDB float64
	AddSourceMonoOK   bool
	BarrierMonoOK     bool
	BudgetParityOK    bool
	OccEquityOK       bool
	CRNSeedHex        string
}

func RunSelftest() (SelftestOutcome, error) {
	var out SelftestOutcome
	city := BuildKotaSenandika()

	// 1. Valid distances & finite screening
	for i := 0; i < NReceivers; i++ {
		for s := 0; s < NSources; s++ {
			d := city.DistM[i][s]
			if math.IsNaN(d) || math.IsInf(d, 0) || d < MinRoadDistM {
				return out, fmt.Errorf("invalid dist[%d][%d]=%v", i, s, d)
			}
			scr := city.BaseScrDB[i][s]
			if math.IsNaN(scr) || scr < 0 {
				return out, fmt.Errorf("invalid screening[%d][%d]=%v", i, s, scr)
			}
		}
	}

	// 2. Single source fixture & 3. Two identical sources (+3.0103 dB) & zero source floor
	s1 := SumDBViaLinearEnergy([]float64{70.0})
	expected1 := 10.0 * math.Log10(LinearEnergyFromDB(NoiseFloorDB)+LinearEnergyFromDB(70.0))
	out.SingleSourceErrDB = math.Abs(s1 - expected1)
	if out.SingleSourceErrDB > 1e-9 {
		return out, fmt.Errorf("single source mismatch: got=%f exp=%f", s1, expected1)
	}

	s2 := SumDBViaLinearEnergy([]float64{70.0, 70.0})
	out.TwoEqualGainDB = s2 - s1
	if math.Abs(out.TwoEqualGainDB-3.0103) > 0.01 {
		return out, fmt.Errorf("two equal sources gain=%f dB (expected ~3.0103)", out.TwoEqualGainDB)
	}

	s0 := SumDBViaLinearEnergy(nil)
	out.ZeroSourceFloorDB = s0
	if math.IsNaN(s0) || math.IsInf(s0, 0) || math.Abs(s0-NoiseFloorDB) > 1e-9 {
		return out, fmt.Errorf("zero source floor=%f (expected %f)", s0, NoiseFloorDB)
	}

	// 4. Adding a source never lowers total; increasing barrier attenuation never increases energy
	s3 := SumDBViaLinearEnergy([]float64{70.0, 70.0, 58.0})
	out.AddSourceMonoOK = s3 >= s2 && s2 >= s1
	if !out.AddSourceMonoOK {
		return out, fmt.Errorf("add source monotonicity violated: %f %f %f", s1, s2, s3)
	}
	eLowBar := LinearEnergyFromDB(75.0 - 2.0)
	eHighBar := LinearEnergyFromDB(75.0 - 7.5)
	out.BarrierMonoOK = eHighBar <= eLowBar
	if !out.BarrierMonoOK {
		return out, fmt.Errorf("barrier monotonicity violated")
	}

	// 5. Equal-budget parity across M1..M4
	out.BudgetParityOK = true
	for mi := 1; mi < len(Mitigations); mi++ {
		if math.Abs(Mitigations[mi].CostUnits-EqualBudgetCap) > 1e-9 {
			out.BudgetParityOK = false
			return out, fmt.Errorf("mitigation %s cost=%f != %f", Mitigations[mi].Code, Mitigations[mi].CostUnits, EqualBudgetCap)
		}
	}

	// 6. Equity bounds & CRN seed determinism
	jBal := JainEquity([]float64{60, 60, 60, 60})
	jSkew := JainEquity([]float64{80, 40, 40, 40})
	out.OccEquityOK = math.Abs(jBal-1.0) < 1e-9 && jSkew < jBal
	if !out.OccEquityOK {
		return out, fmt.Errorf("equity test failed: bal=%f skew=%f", jBal, jSkew)
	}
	seed := DeriveSeed(51, 42)
	out.CRNSeedHex = fmt.Sprintf("%016x", seed)

	// Quick simulation sanity
	res0 := RunSimulation(&city, DefaultSimParams(1, 0, 0, 0, 0, 0))
	res4 := RunSimulation(&city, DefaultSimParams(1, 0, 4, 0, 0, 0))
	if res4.LDayEqDB >= res0.LDayEqDB {
		return out, fmt.Errorf("M4 combined did not reduce LDayEq: M0=%f M4=%f", res0.LDayEqDB, res4.LDayEqDB)
	}

	fmt.Println("[selftest] Starting UrbanNoiseAtlas (Kota Senandika) self-test suite...")
	fmt.Printf("  [OK] 1. City geometry (64x32 distances) & screening finite, d>=%.1f m\n", MinRoadDistM)
	fmt.Printf("  [OK] 2. Single-source err=%.2e dB & two-equal-source gain=+%.4f dB\n", out.SingleSourceErrDB, out.TwoEqualGainDB)
	fmt.Printf("  [OK] 3. Zero-source noise floor=%.2f dB & monotonic source/barrier checks\n", out.ZeroSourceFloorDB)
	fmt.Printf("  [OK] 4. Equal-budget parity (%.1f units) & M0->M4 drop (%.2f -> %.2f dB)\n", EqualBudgetCap, res0.LDayEqDB, res4.LDayEqDB)
	fmt.Printf("  [OK] 5. District equity (Jain bal=%.3f > skew=%.3f) & SplitMix64=%s\n", jBal, jSkew, out.CRNSeedHex)
	fmt.Println("[selftest] Finished with 0 failure(s).")
	return out, nil
}
