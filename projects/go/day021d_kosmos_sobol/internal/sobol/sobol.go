package sobol

import (
	"math/bits"

	"github.com/Orls967/100QB/go/day021d_kosmos_sobol/internal/rng"
)

const MaxBits = 32

// Poly represents a primitive polynomial over GF(2) of degree Deg.
// Coeffs bit i (0 <= i <= Deg) is the coefficient of x^i.
type Poly struct {
	Deg    int
	Coeffs uint32
}

// gf2MulMod multiplies polynomials a and b modulo mod (of degree deg) over GF(2).
func gf2MulMod(a, b, mod uint32, deg int) uint32 {
	var res uint32
	hiBit := uint32(1) << deg
	for b != 0 {
		if b&1 != 0 {
			res ^= a
		}
		b >>= 1
		a <<= 1
		if a&hiBit != 0 {
			a ^= mod
		}
	}
	return res
}

// gf2PowMod computes x^exp mod mod over GF(2).
func gf2PowMod(exp uint32, mod uint32, deg int) uint32 {
	res := uint32(1)
	base := uint32(2) // x
	if deg == 1 {
		base %= mod
	}
	for exp > 0 {
		if exp&1 != 0 {
			res = gf2MulMod(res, base, mod, deg)
		}
		base = gf2MulMod(base, base, mod, deg)
		exp >>= 1
	}
	return res
}

func primeFactors(n uint32) []uint32 {
	var factors []uint32
	for d := uint32(2); d*d <= n; d++ {
		if n%d == 0 {
			factors = append(factors, d)
			for n%d == 0 {
				n /= d
			}
		}
	}
	if n > 1 {
		factors = append(factors, n)
	}
	return factors
}

// IsPrimitiveGF2 returns true if mod = x^deg + ... + 1 is a primitive polynomial over GF(2).
func IsPrimitiveGF2(mod uint32, deg int) bool {
	if deg < 1 || deg > 30 {
		return false
	}
	if (mod & 1) == 0 {
		return false
	}
	order := (uint32(1) << deg) - 1
	if deg == 1 {
		return mod == 3 // x + 1
	}
	if gf2PowMod(order, mod, deg) != 1 {
		return false
	}
	for _, q := range primeFactors(order) {
		if gf2PowMod(order/q, mod, deg) == 1 {
			return false
		}
	}
	return true
}

// GeneratePrimitivePolys generates the first count primitive polynomials over GF(2)
// in increasing degree order (starting from degree 1).
func GeneratePrimitivePolys(count int) []Poly {
	polys := make([]Poly, 0, count)
	for deg := 1; len(polys) < count; deg++ {
		hi := uint32(1) << deg
		for inner := uint32(0); inner < (uint32(1) << (deg - 1)); inner++ {
			cand := hi | (inner << 1) | 1
			if IsPrimitiveGF2(cand, deg) {
				polys = append(polys, Poly{Deg: deg, Coeffs: cand})
				if len(polys) == count {
					break
				}
			}
		}
	}
	return polys
}

// Table holds precomputed 32-bit direction numbers for up to Dim Sobol dimensions.
// Note: Initial odd direction numbers m_i < 2^i are generated deterministically from a seeded SplitMix64
// (valid Sobol-type sequence, not Joe-Kuo optimized direction numbers).
type Table struct {
	Dim   int
	Polys []Poly
	Dir   [][MaxBits]uint32
}

// NewTable builds a Sobol direction-number table for dim dimensions using dirSeed.
func NewTable(dim int, dirSeed uint64) *Table {
	polys := GeneratePrimitivePolys(dim)
	dir := make([][MaxBits]uint32, dim)
	sm := rng.NewSplitMix64(dirSeed)

	for j := 0; j < dim; j++ {
		if j == 0 {
			for k := 0; k < MaxBits; k++ {
				dir[0][k] = uint32(1) << (MaxBits - 1 - k)
			}
			continue
		}
		p := polys[j]
		s := p.Deg
		for k := 0; k < s; k++ {
			limit := uint64(1) << (k + 1) // 2^(k+1), 1-indexed i=k+1
			var m uint32
			if j == 1 && k == 1 {
				// Ensure 2D (dim 1, 2) equidistribution on all dyadic grids by choosing m_2 = 3 for x^2+x+1.
				m = 3
			} else {
				r := sm.Next() % (limit / 2)
				m = uint32(2*r + 1) // odd, 1 <= m < 2^(k+1)
			}
			dir[j][k] = m << (MaxBits - 1 - k)
		}
		for k := s; k < MaxBits; k++ {
			v := dir[j][k-s] ^ (dir[j][k-s] >> s)
			for i := 1; i < s; i++ {
				// Coefficient of x^(s-i) in P(x)
				if (p.Coeffs>>uint(s-i))&1 != 0 {
					v ^= dir[j][k-i]
				}
			}
			dir[j][k] = v
		}
	}

	return &Table{
		Dim:   dim,
		Polys: polys,
		Dir:   dir,
	}
}

// PointRaw computes the raw 32-bit Sobol point at index idx in Gray-code order for dim dimensions,
// applying the optional digital shift (if non-nil) via XOR.
func (t *Table) PointRaw(idx uint64, shift []uint32, out []uint32) {
	gray := idx ^ (idx >> 1)
	for j := 0; j < len(out); j++ {
		var x uint32
		g := gray
		for g != 0 {
			bit := bits.TrailingZeros64(g)
			if bit < MaxBits {
				x ^= t.Dir[j][bit]
			}
			g &= g - 1
		}
		if shift != nil {
			x ^= shift[j]
		}
		out[j] = x
	}
}

// Stream provides sequential O(dim) per-point Gray-code Sobol generation with digital shift.
type Stream struct {
	table *Table
	dim   int
	idx   uint64
	state []uint32
	shift []uint32
}

// NewStream initializes a Sobol stream starting at index 0 with an independent digital shift.
func NewStream(table *Table, dim int, shift []uint32) *Stream {
	state := make([]uint32, dim)
	if shift != nil {
		copy(state, shift)
	}
	return &Stream{
		table: table,
		dim:   dim,
		idx:   0,
		state: state,
		shift: shift,
	}
}

// Next writes the next d-dimensional Sobol point in (0, 1)^d into out.
func (s *Stream) Next(out []float64) {
	if s.idx > 0 {
		c := bits.TrailingZeros64(s.idx)
		if c < MaxBits {
			for j := 0; j < s.dim; j++ {
				s.state[j] ^= s.table.Dir[j][c]
			}
		}
	}
	for j := 0; j < s.dim; j++ {
		out[j] = (float64(s.state[j]) + 0.5) * 0x1p-32
	}
	s.idx++
}
