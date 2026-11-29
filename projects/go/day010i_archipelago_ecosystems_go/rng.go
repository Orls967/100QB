package main

import (
	"math/bits"
	"sync"
)

const (
	MasterSeed uint64 = 20261129
	FnvOffset  uint64 = 14695981039346656037
	FnvPrime   uint64 = 1099511628211
)

func SplitMix64(z uint64) uint64 {
	z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9
	z = (z ^ (z >> 27)) * 0x94D049BB133111EB
	return z ^ (z >> 31)
}

type Xoshiro256pp struct {
	s [4]uint64
}

func NewXoshiro256pp(seed uint64) Xoshiro256pp {
	var rng Xoshiro256pp
	st := seed
	for i := 0; i < 4; i++ {
		st += 0x9E3779B97F4A7C15
		rng.s[i] = SplitMix64(st)
	}
	return rng
}

func (x *Xoshiro256pp) NextU64() uint64 {
	res := bits.RotateLeft64(x.s[0]+x.s[3], 23) + x.s[0]
	t := x.s[1] << 17
	x.s[2] ^= x.s[0]
	x.s[3] ^= x.s[1]
	x.s[1] ^= x.s[2]
	x.s[0] ^= x.s[3]
	x.s[2] ^= t
	x.s[3] = bits.RotateLeft64(x.s[3], 45)
	return res
}

// NextBp returns a deterministic integer in [0, 10000).
func (x *Xoshiro256pp) NextBp() int64 {
	return int64((x.NextU64() >> 11) % 10000)
}

// NextRange returns a deterministic integer in [lo, hi] inclusive.
func (x *Xoshiro256pp) NextRange(lo, hi int64) int64 {
	if hi <= lo {
		return lo
	}
	span := uint64(hi - lo + 1)
	return lo + int64((x.NextU64()>>11)%span)
}

func Fnv1aBytes(data []byte, h uint64) uint64 {
	for _, b := range data {
		h ^= uint64(b)
		h *= FnvPrime
	}
	return h
}

func Fnv1aU32Pair(a, b uint32) uint64 {
	var buf [8]byte
	buf[0] = byte(a)
	buf[1] = byte(a >> 8)
	buf[2] = byte(a >> 16)
	buf[3] = byte(a >> 24)
	buf[4] = byte(b)
	buf[5] = byte(b >> 8)
	buf[6] = byte(b >> 16)
	buf[7] = byte(b >> 24)
	return Fnv1aBytes(buf[:], FnvOffset)
}

type CRNShock struct {
	DistMultFp   int64
	EnvShiftFp   int64
	InflowMultFp int64
	Seed         uint64
}

func SampleCRNShock(sentinelID, rep int) CRNShock {
	seed := SplitMix64(MasterSeed ^ Fnv1aU32Pair(uint32(sentinelID), uint32(rep)))
	rng := NewXoshiro256pp(seed)
	distMult := 8000 + rng.NextRange(0, 4000)
	envShift := -1500 + rng.NextRange(0, 3000)
	inflowMult := 8500 + rng.NextRange(0, 3000)
	return CRNShock{
		DistMultFp:   distMult,
		EnvShiftFp:   envShift,
		InflowMultFp: inflowMult,
		Seed:         seed,
	}
}

func ParallelMap[T any, R any](items []T, workers int, fn func(T) R) []R {
	n := len(items)
	out := make([]R, n)
	if n == 0 {
		return out
	}
	w := workers
	if w < 1 {
		w = 1
	}
	if w > n {
		w = n
	}
	if w == 1 {
		for i := 0; i < n; i++ {
			out[i] = fn(items[i])
		}
		return out
	}
	var wg sync.WaitGroup
	wg.Add(w)
	for tid := 0; tid < w; tid++ {
		start := tid * n / w
		end := (tid + 1) * n / w
		go func(s, e int) {
			defer wg.Done()
			for i := s; i < e; i++ {
				out[i] = fn(items[i])
			}
		}(start, end)
	}
	wg.Wait()
	return out
}
