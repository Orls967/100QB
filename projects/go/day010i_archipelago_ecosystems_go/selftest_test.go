package main

import "testing"

func TestSelftest(t *testing.T) {
	out, err := RunSelftest()
	if err != nil || !out.AllOK {
		t.Fatalf("selftest failed: %v", err)
	}
}

func TestWorkerParitySmall(t *testing.T) {
	jobs := BuildFactorialJobs(true)
	hashFor := func(w int) uint64 {
		recs := RunFactorial(jobs, w)
		h := FnvOffset
		for _, r := range recs {
			line := FmtFp4(r.TotalBioFp) + ":" + FmtFp4(r.MangroveRecruit) + ":" + FmtFp4(r.CoralCover)
			h = Fnv1aBytes([]byte(line), h)
		}
		return h
	}
	h1 := hashFor(1)
	h2 := hashFor(2)
	h4 := hashFor(4)
	if h1 != h2 || h2 != h4 {
		t.Fatalf("worker parity mismatch: h1=%x h2=%x h4=%x", h1, h2, h4)
	}
}

func TestCRNSharedShock(t *testing.T) {
	s1 := SampleCRNShock(5, 17)
	s2 := SampleCRNShock(5, 17)
	if s1 != s2 {
		t.Fatalf("CRN shock not deterministic")
	}
}
