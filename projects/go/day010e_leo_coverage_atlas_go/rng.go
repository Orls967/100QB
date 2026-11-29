package main

import (
	"math"
	"sync"
)

const MasterSeed uint64 = 2026112905

type SplitMix64 struct {
	state uint64
}

func NewSplitMix64(seed uint64) *SplitMix64 {
	return &SplitMix64{state: seed}
}

func (s *SplitMix64) NextU64() uint64 {
	s.state += 0x9e3779b97f4a7c15
	z := s.state
	z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9
	z = (z ^ (z >> 27)) * 0x94d049bb133111eb
	return z ^ (z >> 31)
}

func (s *SplitMix64) NextF64() float64 {
	v := s.NextU64() >> 11
	return float64(v) * (1.0 / float64(uint64(1)<<53))
}

func (s *SplitMix64) RandNormal() float64 {
	u1 := s.NextF64()
	if u1 < 1e-15 {
		u1 = 1e-15
	}
	u2 := s.NextF64()
	return math.Sqrt(-2.0*math.Log(u1)) * math.Cos(2.0*math.Pi*u2)
}

func Mix64(x uint64) uint64 {
	x ^= x >> 30
	x *= 0xbf58476d1ce4e5b9
	x ^= x >> 27
	x *= 0x94d049bb133111eb
	return x ^ (x >> 31)
}

func DeriveSeed(stageNum, taskID uint64) uint64 {
	return Mix64(MasterSeed ^ (stageNum * 0x9e3779b97f4a7c15) ^ (taskID * 0xbf58476d1ce4e5b9))
}

func ParallelMap[T any, R any](items []T, workers int, fn func(T) R) []R {
	n := len(items)
	if n == 0 {
		return nil
	}
	out := make([]R, n)
	if workers <= 1 || n == 1 {
		for i := 0; i < n; i++ {
			out[i] = fn(items[i])
		}
		return out
	}
	if workers > 16 {
		workers = 16
	}
	if workers > n {
		workers = n
	}

	chunk := (n + workers - 1) / workers
	var wg sync.WaitGroup
	for w := 0; w < workers; w++ {
		lo := w * chunk
		if lo >= n {
			break
		}
		hi := lo + chunk
		if hi > n {
			hi = n
		}
		wg.Add(1)
		go func(start, end int) {
			defer wg.Done()
			for i := start; i < end; i++ {
				out[i] = fn(items[i])
			}
		}(lo, hi)
	}
	wg.Wait()
	return out
}
