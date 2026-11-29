package main

import (
	"math"
	"testing"
)

func TestSelftest(t *testing.T) {
	if _, err := RunSelftest(); err != nil {
		t.Fatalf("selftest failed: %v", err)
	}
}

func TestWorkerParitySmall(t *testing.T) {
	h1 := hashWorkerRun(1, true)
	h2 := hashWorkerRun(2, true)
	h4 := hashWorkerRun(4, true)
	if h1 != h2 || h1 != h4 {
		t.Fatalf("worker parity mismatch: w1=%016x w2=%016x w4=%016x", h1, h2, h4)
	}
}

func TestAcousticsAndAttribution(t *testing.T) {
	city := BuildKotaSenandika()

	// Distance & point-to-segment fixture
	d, _, _ := PointToSegmentDist(100, 100, 0, 0, 200, 0)
	if math.Abs(d-100.0) > 1e-9 {
		t.Fatalf("PointToSegmentDist got %f want 100", d)
	}
	if !SegmentsIntersect(0, 0, 10, 10, 0, 10, 10, 0) {
		t.Fatalf("SegmentsIntersect expected true for crossing segments")
	}
	if SegmentsIntersect(0, 0, 10, 0, 0, 5, 10, 5) {
		t.Fatalf("SegmentsIntersect expected false for parallel segments")
	}

	// Zero-source simulation must equal noise floor
	pZero := DefaultSimParams(0, 0, 0, 0, 0, 0)
	pZero.TrafficMult = 0.0
	rZero := RunSimulation(&city, pZero)
	if math.Abs(rZero.LDayEqDB-NoiseFloorDB) > 1e-9 || math.Abs(rZero.LNightDB-NoiseFloorDB) > 1e-9 {
		t.Fatalf("zero source LDayEq=%f LNight=%f want %f", rZero.LDayEqDB, rZero.LNightDB, NoiseFloorDB)
	}

	// Source attribution shares must sum to 100%
	attr0 := ComputeSourceAttribution(&city, DefaultSimParams(3, 2, 0, 0, 1, 1))
	attr4 := ComputeSourceAttribution(&city, DefaultSimParams(3, 2, 4, 0, 1, 1))
	sum0 := attr0.RoadSharePct + attr0.FixedSharePct + attr0.FloorSharePct
	if math.Abs(sum0-100.0) > 1e-6 {
		t.Fatalf("attribution shares sum=%f want 100", sum0)
	}
	if attr4.TotalLinearE >= attr0.TotalLinearE {
		t.Fatalf("M4 did not reduce linear energy: M0=%e M4=%e", attr0.TotalLinearE, attr4.TotalLinearE)
	}

	// Band histogram total == NReceivers
	rRef := RunSimulation(&city, DefaultSimParams(1, 0, 0, 0, 0, 0))
	b0, b1, b2, b3, b4 := ComputeCityBandSummary(&rRef)
	if b0+b1+b2+b3+b4 != NReceivers {
		t.Fatalf("band summary sum=%d want %d", b0+b1+b2+b3+b4, NReceivers)
	}
	if rRef.DistrictDisparity < 0 || rRef.JainDistrict <= 0 || rRef.JainDistrict > 1.0+1e-9 {
		t.Fatalf("invalid district equity metrics: disp=%f jain=%f", rRef.DistrictDisparity, rRef.JainDistrict)
	}
}

func TestCRNPairedConsistency(t *testing.T) {
	city := BuildKotaSenandika()
	shA := SampleCRNShock(0, 7)
	shB := SampleCRNShock(0, 7)
	if shA != shB {
		t.Fatalf("CRN shock not deterministic: %+v vs %+v", shA, shB)
	}
	p0 := DefaultSimParams(3, 2, 0, 0, 1, 1)
	p0.TrafficMult = shA.TrafficMult
	p0.SourceJitter = shA.SourceJitter
	p0.WindShiftDB = shA.WindShiftDB
	p0.OccJitter = shA.OccJitter
	p4 := p0
	p4.MitigIdx = 4
	r0 := RunSimulation(&city, p0)
	r4 := RunSimulation(&city, p4)
	if r4.LDayEqDB >= r0.LDayEqDB {
		t.Fatalf("CRN paired M4 did not reduce LDayEq: M0=%f M4=%f", r0.LDayEqDB, r4.LDayEqDB)
	}
}
