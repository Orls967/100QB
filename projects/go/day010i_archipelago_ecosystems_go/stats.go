package main

import (
	"math/bits"
	"sort"
	"strconv"
)

const FpScale int64 = 10000

func Abs64(x int64) int64 {
	if x < 0 {
		return -x
	}
	return x
}

func Clamp64(x, lo, hi int64) int64 {
	if x < lo {
		return lo
	}
	if x > hi {
		return hi
	}
	return x
}

func Min64(a, b int64) int64 {
	if a < b {
		return a
	}
	return b
}

func Max64(a, b int64) int64 {
	if a > b {
		return a
	}
	return b
}

func FpMulDiv(a, b, denom int64) int64 {
	if denom == 0 || a == 0 || b == 0 {
		return 0
	}
	if a > -1000000000 && a < 1000000000 && b > -1000000000 && b < 1000000000 {
		return (a * b) / denom
	}
	neg := (a < 0) != (b < 0) != (denom < 0)
	ua := uint64(Abs64(a))
	ub := uint64(Abs64(b))
	ud := uint64(Abs64(denom))
	hi, lo := bits.Mul64(ua, ub)
	if hi >= ud {
		// Fallback via scaled shift to avoid Div64 panic on extreme values.
		q := (ua / ud) * ub
		if neg {
			return -int64(q)
		}
		return int64(q)
	}
	q, _ := bits.Div64(hi, lo, ud)
	if neg {
		return -int64(q)
	}
	return int64(q)
}

func FpMul(a, b int64) int64 {
	return FpMulDiv(a, b, FpScale)
}

func FpDiv(a, b int64) int64 {
	if b == 0 {
		return 0
	}
	return FpMulDiv(a, FpScale, b)
}

func IsqrtU64(n uint64) uint64 {
	if n == 0 {
		return 0
	}
	x := uint64(1) << ((bits.Len64(n) + 1) / 2)
	for {
		y := (x + n/x) >> 1
		if y >= x {
			return x
		}
		x = y
	}
}

func FmtFp4(v int64) string {
	neg := v < 0
	uv := uint64(Abs64(v))
	whole := uv / uint64(FpScale)
	frac := uv % uint64(FpScale)
	var buf [32]byte
	pos := len(buf)
	for i := 0; i < 4; i++ {
		pos--
		buf[pos] = byte('0' + (frac % 10))
		frac /= 10
	}
	pos--
	buf[pos] = '.'
	if whole == 0 {
		pos--
		buf[pos] = '0'
	} else {
		for whole > 0 {
			pos--
			buf[pos] = byte('0' + (whole % 10))
			whole /= 10
		}
	}
	if neg {
		pos--
		buf[pos] = '-'
	}
	return string(buf[pos:])
}

func FmtFp2(v int64) string {
	rounded := (Abs64(v) + 50) / 100
	whole := rounded / 100
	frac := rounded % 100
	s := strconv.FormatInt(whole, 10) + "." + string([]byte{byte('0' + frac/10), byte('0' + frac%10)})
	if v < 0 && rounded > 0 {
		return "-" + s
	}
	return s
}

func MeanFp(xs []int64) int64 {
	if len(xs) == 0 {
		return 0
	}
	var sum int64
	for _, x := range xs {
		sum += x
	}
	return sum / int64(len(xs))
}

func CI95Fp(xs []int64) (int64, int64, int64) {
	n := len(xs)
	if n == 0 {
		return 0, 0, 0
	}
	mu := MeanFp(xs)
	if n == 1 {
		return mu, mu, mu
	}
	var varSum uint64
	for _, x := range xs {
		d := uint64(Abs64(x - mu))
		varSum += d * d
	}
	s2 := varSum / uint64(n-1)
	se := int64(IsqrtU64(s2 / uint64(n)))
	half := FpMul(19600, se)
	return mu, mu - half, mu + half
}

func MedianIQRFp(xs []int64) (int64, int64) {
	if len(xs) == 0 {
		return 0, 0
	}
	cp := make([]int64, len(xs))
	copy(cp, xs)
	sort.Slice(cp, func(i, j int) bool { return cp[i] < cp[j] })
	n := len(cp)
	var med int64
	if n%2 == 1 {
		med = cp[n/2]
	} else {
		med = (cp[n/2-1] + cp[n/2]) / 2
	}
	q1 := cp[n/4]
	q3 := cp[(3*n)/4]
	return med, q3 - q1
}

func JainEquityFp(xs []int64) int64 {
	n := len(xs)
	if n == 0 {
		return FpScale
	}
	var sum int64
	var sumSq uint64
	for _, x := range xs {
		sum += x
		ux := uint64(Abs64(x))
		sumSq += ux * ux
	}
	if sumSq == 0 {
		return FpScale
	}
	us := uint64(Abs64(sum))
	hi, lo := bits.Mul64(us, us)
	numHi, numLo := bits.Mul64(lo, uint64(FpScale))
	numHi += hi * uint64(FpScale)
	den := uint64(n) * sumSq
	if numHi >= den {
		return FpScale
	}
	q, _ := bits.Div64(numHi, numLo, den)
	return int64(q)
}

func GiniCoeffFp(xs []int64) int64 {
	n := len(xs)
	if n == 0 {
		return 0
	}
	var sum int64
	for _, x := range xs {
		sum += x
	}
	if sum <= 0 {
		return 0
	}
	var diffSum int64
	for i := 0; i < n; i++ {
		for j := 0; j < n; j++ {
			diffSum += Abs64(xs[i] - xs[j])
		}
	}
	return FpMulDiv(diffSum, FpScale, 2*int64(n)*sum)
}
