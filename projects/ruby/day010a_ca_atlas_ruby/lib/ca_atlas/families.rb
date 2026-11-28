# frozen_string_literal: true

require_relative 'eca'
require_relative 'rng'
require_relative 'stats'

module CAAtlas
  # Additional CA families:
  # - E2: 2-color range-2 (5-neighbor) totalistic rules (codes 0..63)
  # - E3: 3-color radius-1 totalistic rules (codes 0..2186)
  # - E4: Random range-2 (5-neighbor, 32-entry table) stratified by Langton lambda
  # - E7: Second-order reversible Fredkin ECA (0..255) & 2D Margolus 2x2 block CA
  module Families
    module_function

    # --- E2: 2-color range-2 totalistic (5 neighbors, sums 0..5, 64 rules) ---
    # Bit s (0..5) of `code` gives next state when sum of 5 cells in window [-2..+2] equals s.
    def step_e2_bitset(code, row, width, mask = (1 << width) - 1)
      return 0 if code.zero?
      return mask if code == 63

      l2 = ((row << 2) | (row >> (width - 2))) & mask
      l1 = ((row << 1) | (row >> (width - 1))) & mask
      c = row
      r1 = ((row >> 1) | ((row & 1) << (width - 1))) & mask
      r2 = ((row >> 2) | ((row & 3) << (width - 2))) & mask

      # Bit-sliced sum of 5 inputs -> 3-bit binary (s2, s1, s0)
      ab = l2 ^ l1
      u1 = ab ^ c
      c1 = (l2 & l1) | (c & ab)

      de = r1 ^ r2
      u2 = de
      c2 = r1 & r2

      s0 = u1 ^ u2
      c3 = u1 & u2

      c12 = c1 ^ c2
      s1 = c12 ^ c3
      s2 = (c1 & c2) | (c3 & c12)

      ns0 = s0 ^ mask
      ns1 = s1 ^ mask
      ns2 = s2 ^ mask

      out = 0
      out |= (ns2 & ns1 & ns0) if (code & 1) != 0  # sum 0
      out |= (ns2 & ns1 & s0) if (code & 2) != 0   # sum 1
      out |= (ns2 & s1 & ns0) if (code & 4) != 0   # sum 2
      out |= (ns2 & s1 & s0) if (code & 8) != 0    # sum 3
      out |= (s2 & ns1 & ns0) if (code & 16) != 0  # sum 4
      out |= (s2 & ns1 & s0) if (code & 32) != 0   # sum 5
      out
    end

    def simulate_e2(code, init_row, width, steps)
      mask = (1 << width) - 1
      rows = Array.new(steps)
      cur = init_row & mask
      rows[0] = cur
      t = 1
      while t < steps
        cur = step_e2_bitset(code, cur, width, mask)
        rows[t] = cur
        t += 1
      end
      rows
    end

    # --- E3: 3-color radius-1 totalistic (sums 0..6, 3^7 = 2187 codes) ---
    # Ternary digit s (0..6) of `code` gives output color in {0, 1, 2} for sum s.
    def e3_lut(code)
      lut = Array.new(7, 0)
      v = code
      7.times do |s|
        lut[s] = v % 3
        v /= 3
      end
      lut
    end

    def simulate_e3(code, init_arr, steps)
      lut = e3_lut(code)
      w = init_arr.length
      rows = Array.new(steps)
      cur = init_arr.dup
      rows[0] = cur
      buf = Array.new(w + 2, 0)

      t = 1
      while t < steps
        i = 0
        while i < w
          buf[i + 1] = cur[i]
          i += 1
        end
        buf[0] = cur[w - 1]
        buf[w + 1] = cur[0]

        nxt = Array.new(w, 0)
        i = 0
        while i < w
          nxt[i] = lut[buf[i] + buf[i + 1] + buf[i + 2]]
          i += 1
        end
        rows[t] = nxt
        cur = nxt
        t += 1
      end
      rows
    end

    # --- E4: Random range-2 (5-neighbor, 32-entry table, Langton lambda) ---
    # Rule table is an Integer in 0..(2^32 - 1); bit idx corresponds to (l2,l1,c,r1,r2).
    # Quiescent convention: pattern 00000 -> 0 for k <= 31; k = 32 sets all 32 entries to 1.
    def sample_range2_rule_for_k(k_ones, rng)
      return 0 if k_ones <= 0
      return 0xFFFF_FFFF if k_ones >= 32

      indices = (1..31).to_a
      k_ones.times do |i|
        j = i + rng.rand(31 - i)
        indices[i], indices[j] = indices[j], indices[i]
      end
      table = 0
      k_ones.times { |i| table |= (1 << indices[i]) }
      table
    end

    def step_e4_bitset(table, row, width, mask = (1 << width) - 1)
      return 0 if table.zero?
      return mask if table == 0xFFFF_FFFF

      l2 = ((row << 2) | (row >> (width - 2))) & mask
      l1 = ((row << 1) | (row >> (width - 1))) & mask
      c = row
      r1 = ((row >> 1) | ((row & 1) << (width - 1))) & mask
      r2 = ((row >> 2) | ((row & 3) << (width - 2))) & mask

      nl2 = l2 ^ mask
      nl1 = l1 ^ mask
      nc = c ^ mask
      nr1 = r1 ^ mask
      nr2 = r2 ^ mask

      # Precompute 4-pair products for (l2, l1) and (r1, r2) to cut inner ops
      p_a = [nl2 & nl1, nl2 & l1, l2 & nl1, l2 & l1]
      p_b = [nr1 & nr2, nr1 & r2, r1 & nr2, r1 & r2]

      out = 0
      32.times do |idx|
        next if ((table >> idx) & 1).zero?

        a = (idx >> 3) & 3
        cm = ((idx >> 2) & 1).zero? ? nc : c
        b = idx & 3
        out |= (p_a[a] & cm & p_b[b])
      end
      out
    end

    def simulate_e4(table, init_row, width, steps)
      mask = (1 << width) - 1
      rows = Array.new(steps)
      cur = init_row & mask
      rows[0] = cur
      t = 1
      while t < steps
        cur = step_e4_bitset(table, cur, width, mask)
        rows[t] = cur
        t += 1
      end
      rows
    end

    # --- E7: Second-order Fredkin reversible CA (x_{t+1} = f_r(x_t) ^ x_{t-1}) ---
    def step_fredkin_forward(rule, prev_row, cur_row, width, mask = (1 << width) - 1)
      nxt = ECA.step_bitset_min(rule, cur_row, width, mask) ^ prev_row
      [cur_row, nxt]
    end

    def step_fredkin_backward(rule, cur_row, next_row, width, mask = (1 << width) - 1)
      prev = ECA.step_bitset_min(rule, cur_row, width, mask) ^ next_row
      [prev, cur_row]
    end

    # Run T steps forward then T steps backward, returning full forward trace and exactness check.
    def verify_fredkin_roundtrip(rule, init_prev, init_cur, width, steps)
      mask = (1 << width) - 1
      p0 = init_prev & mask
      c0 = init_cur & mask
      p = p0
      c = c0
      trace = [p, c]
      steps.times do
        p, c = step_fredkin_forward(rule, p, c, width, mask)
        trace << c
      end
      bp = p
      bc = c
      steps.times do
        bp, bc = step_fredkin_backward(rule, bp, bc, width, mask)
      end
      {
        exact: (bp == p0 && bc == c0),
        trace: trace,
        final_prev: p,
        final_cur: c
      }
    end

    # --- E7b: 2D Margolus 2x2 invertible block CA ---
    # Permutations of 4-bit block [nw, ne, sw, se] (bits 0..3 -> 0..15).
    MARGOLUS_RULES = {
      'critters' => ->(b) {
        pop = Stats.popcount(b)
        inv = b ^ 15
        case pop
        when 2 then b
        when 3 then (((inv & 1) << 3) | ((inv & 2) << 1) | ((inv & 4) >> 1) | ((inv & 8) >> 3))
        else inv
        end
      },
      'tron' => ->(b) { (b.zero? || b == 15) ? (b ^ 15) : b },
      'rot_cw' => ->(b) { ((b & 1) << 1) | ((b & 2) << 2) | ((b & 4) >> 2) | ((b & 8) >> 1) },
      'rot_ccw' => ->(b) { ((b & 1) << 2) | ((b & 2) >> 1) | ((b & 4) << 1) | ((b & 8) >> 2) },
      'billiard_spin' => ->(b) {
        case Stats.popcount(b)
        when 1 then ((b & 1) << 3) | ((b & 2) << 1) | ((b & 4) >> 1) | ((b & 8) >> 3)
        when 2 then (b == 6 || b == 9) ? (b ^ 15) : b
        else b
        end
      },
      'xor_rot' => ->(b) {
        r = ((b & 1) << 1) | ((b & 2) << 2) | ((b & 4) >> 2) | ((b & 8) >> 1)
        r ^ 0b1010
      }
    }.freeze

    def build_margolus_pair(name)
      fn = MARGOLUS_RULES.fetch(name)
      fwd = Array.new(16) { |b| fn.call(b) }
      inv = Array.new(16)
      fwd.each_with_index { |out, inp| inv[out] = inp }
      raise "Margolus rule #{name} is not bijective!" if inv.any?(&:nil?)

      [fwd, inv]
    end

    # Even step partitions (2y, 2x); odd step partitions (2y+1, 2x+1) on torus H x W (both even).
    def step_margolus(grid, width, height, lut, phase)
      nxt = Array.new(height) { Array.new(width, 0) }
      off = phase & 1
      y = 0
      while y < height
        y0 = (y + off) % height
        y1 = (y + off + 1) % height
        x = 0
        while x < width
          x0 = (x + off) % width
          x1 = (x + off + 1) % width
          blk = grid[y0][x0] | (grid[y0][x1] << 1) | (grid[y1][x0] << 2) | (grid[y1][x1] << 3)
          nb = lut[blk]
          nxt[y0][x0] = nb & 1
          nxt[y0][x1] = (nb >> 1) & 1
          nxt[y1][x0] = (nb >> 2) & 1
          nxt[y1][x1] = (nb >> 3) & 1
          x += 2
        end
        y += 2
      end
      nxt
    end

    def verify_margolus_roundtrip(name, init_grid, width, height, steps)
      fwd, inv = build_margolus_pair(name)
      g = init_grid.map(&:dup)
      steps.times { |t| g = step_margolus(g, width, height, fwd, t) }
      final_g = g.map(&:dup)
      (steps - 1).downto(0) { |t| g = step_margolus(g, width, height, inv, t) }
      { exact: (g == init_grid), final_grid: final_g }
    end
  end
end
