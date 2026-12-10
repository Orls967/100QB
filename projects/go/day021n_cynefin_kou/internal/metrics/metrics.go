package metrics

import "math"

type StatTest struct {
	MeanDiff float64
	SE       float64
	TStat    float64
	CohenD   float64
}

func Mean(v []float64) float64 {
	if len(v) == 0 {
		return 0.0
	}
	s := 0.0
	for _, x := range v {
		s += x
	}
	return s / float64(len(v))
}

func StdDev(v []float64) float64 {
	if len(v) < 2 {
		return 0.0
	}
	mu := Mean(v)
	sq := 0.0
	for _, x := range v {
		d := x - mu
		sq += d * d
	}
	return math.Sqrt(sq / float64(len(v)-1))
}

func SE(v []float64) float64 {
	if len(v) == 0 {
		return 0.0
	}
	return StdDev(v) / math.Sqrt(float64(len(v)))
}

func OneSampleTTest(v []float64, mu0 float64) StatTest {
	n := len(v)
	if n < 2 {
		return StatTest{}
	}
	diff := make([]float64, n)
	for i := 0; i < n; i++ {
		diff[i] = v[i] - mu0
	}
	mu := Mean(diff)
	sd := StdDev(diff)
	seVal := sd / math.Sqrt(float64(n))
	var t, d float64
	if seVal > 0 {
		t = mu / seVal
	}
	if sd > 0 {
		d = mu / sd
	}
	return StatTest{MeanDiff: mu, SE: seVal, TStat: t, CohenD: d}
}

func PairedTTest(a, b []float64) StatTest {
	n := len(a)
	if len(b) < n {
		n = len(b)
	}
	diff := make([]float64, n)
	for i := 0; i < n; i++ {
		diff[i] = a[i] - b[i]
	}
	return OneSampleTTest(diff, 0.0)
}

func TwoSampleTTest(a, b []float64) StatTest {
	if len(a) < 2 || len(b) < 2 {
		return StatTest{}
	}
	m1, m2 := Mean(a), Mean(b)
	s1, s2 := StdDev(a), StdDev(b)
	seVal := math.Sqrt((s1*s1)/float64(len(a)) + (s2*s2)/float64(len(b)))
	pooled := math.Sqrt(0.5 * (s1*s1 + s2*s2))
	diff := m1 - m2
	var t, d float64
	if seVal > 0 {
		t = diff / seVal
	}
	if pooled > 0 {
		d = diff / pooled
	}
	return StatTest{MeanDiff: diff, SE: seVal, TStat: t, CohenD: d}
}

func OLSSlopeLogLog(xs, ys []float64) float64 {
	n := len(xs)
	if n < 2 || n != len(ys) {
		return 0.0
	}
	var sx, sy float64
	for i := 0; i < n; i++ {
		sx += math.Log(xs[i])
		sy += math.Log(ys[i])
	}
	mx := sx / float64(n)
	my := sy / float64(n)
	var num, den float64
	for i := 0; i < n; i++ {
		dx := math.Log(xs[i]) - mx
		dy := math.Log(ys[i]) - my
		num += dx * dy
		den += dx * dx
	}
	if den == 0 {
		return 0.0
	}
	return num / den
}
