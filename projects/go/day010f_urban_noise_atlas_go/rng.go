package main

import (
	"math"
	"sync"
)

const (
	FNVOffset uint64 = 14695981039346656037
	FNVPrime  uint64 = 1099511628211
)

func FNV1aBytes(b []byte, h uint64) uint64 {
	for _, c := range b {
		h ^= uint64(c)
		h *= FNVPrime
	}
	return h
}

func SplitMix64(x uint64) uint64 {
	z := x + 0x9e3779b97f4a7c15
	z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9
	z = (z ^ (z >> 27)) * 0x94d049bb133111eb
	return z ^ (z >> 31)
}

func DeriveSeed(stageID, itemID uint64) uint64 {
	return SplitMix64(0x5E4A9D1C3B7F2081 ^ (stageID * 0x9e3779b97f4a7c15) ^ itemID)
}

func Uniform01(seed uint64) float64 {
	return float64(SplitMix64(seed)>>11) / float64(uint64(1)<<53)
}

func Normal01(seed uint64) float64 {
	u1 := Uniform01(seed)
	if u1 < 1e-12 {
		u1 = 1e-12
	}
	u2 := Uniform01(seed ^ 0x517cc1b727220a95)
	return math.Sqrt(-2.0*math.Log(u1)) * math.Cos(2.0*math.Pi*u2)
}

type CRNShock struct {
	TrafficMult  float64
	SourceJitter float64
	WindShiftDB  float64
	OccJitter    float64
}

// SampleCRNShock generates identical shocks across mitigation packages for paired comparison.
func SampleCRNShock(sentinelIdx, rep int) CRNShock {
	base := DeriveSeed(51, uint64(sentinelIdx)*10000+uint64(rep))
	tMult := 1.0 + 0.14*Normal01(base+1)
	if tMult < 0.55 {
		tMult = 0.55
	}
	if tMult > 1.65 {
		tMult = 1.65
	}
	sJit := 1.5 * Normal01(base+2)
	wShift := 0.8 * Normal01(base+3)
	oJit := 1.0 + 0.10*Normal01(base+4)
	if oJit < 0.70 {
		oJit = 0.70
	}
	return CRNShock{
		TrafficMult:  tMult,
		SourceJitter: sJit,
		WindShiftDB:  wShift,
		OccJitter:    oJit,
	}
}

func ParallelMap[T any, R any](items []T, workers int, fn func(T) R) []R {
	n := len(items)
	res := make([]R, n)
	if n == 0 {
		return res
	}
	if workers <= 1 || n == 1 {
		for i := 0; i < n; i++ {
			res[i] = fn(items[i])
		}
		return res
	}
	if workers > n {
		workers = n
	}
	var wg sync.WaitGroup
	wg.Add(workers)
	for w := 0; w < workers; w++ {
		start := w * n / workers
		end := (w + 1) * n / workers
		go func(s, e int) {
			defer wg.Done()
			for i := s; i < e; i++ {
				res[i] = fn(items[i])
			}
		}(start, end)
	}
	wg.Wait()
	return res
}
