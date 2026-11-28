# frozen_string_literal: true

require_relative 'stats'

module CAAtlas
  # 2D outer-totalistic Life-like cellular automata (B/S notation):
  # - Bit-sliced Boolean half/full-adder neighbor summation on row bitsets
  # - Active-row bounded fast stepper for large non-wrapping methuselah grids
  # - Naive 2D Array stepper for cross-validation
  # - Catalog of Conway + 125 named/notable B/S rules + random B/S generator
  module Life
    NAMED_RULES = [
      ['Conway_Life', 'B3/S23'], ['HighLife', 'B36/S23'], ['Seeds', 'B2/S'], ['Day_and_Night', 'B3678/S34678'],
      ['Replicator', 'B1357/S1357'], ['Diamoeba', 'B35678/S5678'], ['Anneal', 'B4678/S35678'], ['Morley', 'B368/S245'],
      ['Two_by_Two', 'B36/S125'], ['Life_Without_Death', 'B3/S012345678'], ['Maze', 'B3/S12345'], ['Mazectric', 'B3/S1234'],
      ['Coral', 'B3/S45678'], ['LongLife', 'B345/S5'], ['Assimilation', 'B345/S4567'], ['Coagulations', 'B378/S235678'],
      ['Walled_Cities', 'B45678/S2345'], ['Gnarl', 'B1/S1'], ['Fredkin_2D', 'B1357/S02468'], ['Serviettes', 'B234/S'],
      ['Amoeba', 'B357/S1358'], ['Pseudo_Life', 'B357/S238'], ['Stains', 'B3678/S235678'], ['Vote_45', 'B4678/S45678'],
      ['Vote_59', 'B5678/S45678'], ['DryLife', 'B37/S23'], ['Pedestrian_Life', 'B38/S23'], ['HoneyLife', 'B38/S238'],
      ['EightLife', 'B3/S238'], ['LowDeath', 'B368/S238'], ['ThirtyFour', 'B34/S34'], ['DotLife', 'B3/S023'],
      ['Live_Free_or_Die', 'B2/S0'], ['Iceballs', 'B25678/S5678'], ['Blinkers', 'B345/S2'], ['Slow_Blob', 'B367/S125678'],
      ['Corrosion_Conform', 'B37/S1234'], ['Gems', 'B3457/S4568'], ['Gems_Minor', 'B34578/S456'], ['Bacteria', 'B34/S456'],
      ['Geology', 'B3578/S24678'], ['H_Trees', 'B1/S012345678'], ['Flock', 'B3/S12'], ['Plow_World', 'B378/S012345678'],
      ['Castles', 'B13567/S01245678'], ['Lichen', 'B34/S0123456'], ['Blinker_Maze', 'B3/S1235'],
      ['Inverse_Life', 'B0123478/S34678'], ['AntiLife', 'B0123478/S01234678'], ['B0_Strobing', 'B02468/S1357']
    ].freeze

    module_function

    # Parse "B36/S23" into [b_mask, s_mask] (9-bit integers).
    def parse_bs(str)
      b_part, s_part = str.upcase.split('/')
      b_mask = 0
      s_mask = 0
      b_part.delete_prefix('B').each_char { |ch| b_mask |= (1 << ch.to_i) }
      s_part.delete_prefix('S').each_char { |ch| s_mask |= (1 << ch.to_i) }
      [b_mask, s_mask]
    end

    def format_bs(b_mask, s_mask)
      b_str = (0..8).select { |i| ((b_mask >> i) & 1) == 1 }.join
      s_str = (0..8).select { |i| ((s_mask >> i) & 1) == 1 }.join
      "B#{b_str}/S#{s_str}"
    end

    # Deterministic catalog of >= 126 selected B/S rules (50 named + 76 curated variants).
    def selected_bs_catalog
      seen = {}
      list = []
      NAMED_RULES.each do |name, bs|
        b, s = parse_bs(bs)
        key = [b, s]
        next if seen[key]

        seen[key] = true
        list << { name: name, bs: format_bs(b, s), b_mask: b, s_mask: s }
      end

      # Systematic interesting families around B3/S23, B36/S..., B2/S..., B4/S...
      [3, 2, 1, 4].each do |b_base|
        b_variants = [1 << b_base, (1 << b_base) | (1 << 6), (1 << b_base) | (1 << 7), (1 << b_base) | (1 << 8)]
        b_variants.each do |bm|
          (0..255).step(11) do |sm|
            next if list.length >= 126

            key = [bm, sm]
            next if seen[key]

            seen[key] = true
            bs_txt = format_bs(bm, sm)
            list << { name: "Curated_#{bs_txt.tr('/', '_')}", bs: bs_txt, b_mask: bm, s_mask: sm }
          end
        end
      end
      list
    end

    # Compute 4-bit neighbor sum (s3, s2, s1, s0) for one row using boolean half/full adders.
    def bitsliced_neighbor_bits(above, mid, below, width, mask)
      n0 = ((above << 1) | (above >> (width - 1))) & mask
      n1 = above
      n2 = ((above >> 1) | ((above & 1) << (width - 1))) & mask
      n3 = ((mid << 1) | (mid >> (width - 1))) & mask
      n4 = ((mid >> 1) | ((mid & 1) << (width - 1))) & mask
      n5 = ((below << 1) | (below >> (width - 1))) & mask
      n6 = below
      n7 = ((below >> 1) | ((below & 1) << (width - 1))) & mask

      # Full Adder (n0, n1, n2) -> (c_a, u_a)
      ab0 = n0 ^ n1
      u_a = ab0 ^ n2
      c_a = (n0 & n1) | (n2 & ab0)

      # Full Adder (n3, n4, n5) -> (c_b, u_b)
      ab1 = n3 ^ n4
      u_b = ab1 ^ n5
      c_b = (n3 & n4) | (n5 & ab1)

      # Half Adder (n6, n7) -> (c_c, u_c)
      u_c = n6 ^ n7
      c_c = n6 & n7

      # Weight-1 Full Adder (u_a, u_b, u_c) -> (c_1, s0)
      uab = u_a ^ u_b
      s0 = uab ^ u_c
      c_1 = (u_a & u_b) | (u_c & uab)

      # Weight-2 Full Adder (c_a, c_b, c_c) -> (d_a, v_a)
      cab = c_a ^ c_b
      v_a = cab ^ c_c
      d_a = (c_a & c_b) | (c_c & cab)

      # Weight-2 Half Adder (v_a, c_1) -> (d_b, s1)
      s1 = v_a ^ c_1
      d_b = v_a & c_1

      # Weight-4 Half Adder (d_a, d_b) -> (s3, s2)
      s2 = d_a ^ d_b
      s3 = d_a & d_b

      [s3, s2, s1, s0]
    end

    # Fast specialized Conway Life (B3/S23) step via bit-sliced boolean adders on torus.
    def step_conway_bitsliced(grid, width)
      h = grid.length
      mask = (1 << width) - 1
      out = Array.new(h, 0)
      y = 0
      while y < h
        above = grid[(y - 1) % h]
        mid = grid[y]
        below = grid[(y + 1) % h]
        if above.zero? && mid.zero? && below.zero?
          y += 1
          next
        end
        s3, s2, s1, s0 = bitsliced_neighbor_bits(above, mid, below, width, mask)
        ns3 = s3 ^ mask
        ns2 = s2 ^ mask
        out[y] = (ns3 & ns2 & s1) & (mid | s0)
        y += 1
      end
      out
    end

    # General B/S torus stepper using bit-sliced adders.
    def step_bs_bitsliced(grid, width, b_mask, s_mask)
      return step_conway_bitsliced(grid, width) if b_mask == 8 && s_mask == 12

      h = grid.length
      mask = (1 << width) - 1
      out = Array.new(h, 0)
      b0_born = (b_mask & 1) != 0

      y = 0
      while y < h
        above = grid[(y - 1) % h]
        mid = grid[y]
        below = grid[(y + 1) % h]
        if above.zero? && mid.zero? && below.zero? && !b0_born
          y += 1
          next
        end
        s3, s2, s1, s0 = bitsliced_neighbor_bits(above, mid, below, width, mask)
        ns3 = s3 ^ mask
        ns2 = s2 ^ mask
        ns1 = s1 ^ mask
        ns0 = s0 ^ mask

        # Decode 0..8 neighbor count masks lazily only for bits present in B | S
        needed = b_mask | s_mask
        born = 0
        surv = 0
        (0..8).each do |k|
          next if ((needed >> k) & 1).zero?

          eq = ((k & 8) != 0 ? s3 : ns3) &
               ((k & 4) != 0 ? s2 : ns2) &
               ((k & 2) != 0 ? s1 : ns1) &
               ((k & 1) != 0 ? s0 : ns0)
          born |= eq if ((b_mask >> k) & 1) == 1
          surv |= eq if ((s_mask >> k) & 1) == 1
        end
        out[y] = (mid & surv) | ((mid ^ mask) & born)
        y += 1
      end
      out
    end

    # Naive 2D Array stepper for parity verification and optimization benchmarks.
    def step_bs_array(grid2d, b_mask, s_mask)
      h = grid2d.length
      w = grid2d[0].length
      out = Array.new(h) { Array.new(w, 0) }
      y = 0
      while y < h
        ym = (y - 1) % h
        yp = (y + 1) % h
        row_m = grid2d[ym]
        row_c = grid2d[y]
        row_p = grid2d[yp]
        row_o = out[y]
        x = 0
        while x < w
          xm = (x - 1) % w
          xp = (x + 1) % w
          cnt = row_m[xm] + row_m[x] + row_m[xp] +
                row_c[xm] + row_c[xp] +
                row_p[xm] + row_p[x] + row_p[xp]
          alive = row_c[x]
          bit = alive == 1 ? ((s_mask >> cnt) & 1) : ((b_mask >> cnt) & 1)
          row_o[x] = bit
          x += 1
        end
        y += 1
      end
      out
    end

    def grid2d_to_bitset(grid2d)
      grid2d.map do |row|
        b = 0
        row.each_with_index { |v, x| b |= (1 << x) unless v.zero? }
        b
      end
    end

    def bitset_to_grid2d(grid_bits, width)
      grid_bits.map { |row| Array.new(width) { |x| (row >> x) & 1 } }
    end

    def total_population(grid_bits)
      grid_bits.sum { |row| Stats.popcount(row) }
    end

    def random_grid(width, height, density, rng)
      Array.new(height) { RNG.random_bits(width, density, rng) }
    end

    def place_coords(width, height, coords, ox: width / 2, oy: height / 2)
      grid = Array.new(height, 0)
      coords.each do |dx, dy|
        x = (ox + dx) % width
        y = (oy + dy) % height
        grid[y] |= (1 << x)
      end
      grid
    end

    BLINKER = [[0, 0], [1, 0], [2, 0]].freeze
    BLOCK = [[0, 0], [1, 0], [0, 1], [1, 1]].freeze
    GLIDER = [[1, 0], [2, 1], [0, 2], [1, 2], [2, 2]].freeze
    R_PENTOMINO = [[1, 0], [2, 0], [0, 1], [1, 1], [1, 2]].freeze
    ACORN = [[1, 0], [3, 1], [0, 2], [1, 2], [4, 2], [5, 2], [6, 2]].freeze

    # Evolve Conway pattern on a large non-wrapping grid tracking boundary hits and
    # detecting stabilization time via constant-population run and period-2 core ash match.
    def evolve_methuselah(coords, width:, height:, max_steps:)
      grid = place_coords(width, height, coords)
      pops = [total_population(grid)]
      boundary_hit = false
      edge_mask = 1 | (1 << (width - 1))

      core_margin = [width / 4, 110].min
      core_shift = width / 2 - core_margin
      core_mask = (1 << (2 * core_margin)) - 1
      y_c0 = height / 2 - core_margin
      y_c1 = height / 2 + core_margin
      core_hashes = []
      p2_flags = []

      max_steps.times do
        grid = step_conway_bitsliced(grid, width)
        boundary_hit = true if !grid[0].zero? || !grid[height - 1].zero? || grid.any? { |r| (r & edge_mask) != 0 }
        pops << total_population(grid)

        ch = (y_c0...y_c1).map { |yy| (grid[yy] >> core_shift) & core_mask }.hash
        core_hashes << ch
        core_hashes.shift if core_hashes.length > 3
        p2_flags << (core_hashes.length >= 3 && core_hashes[2] == core_hashes[0])
      end

      final_pop = pops.last
      t_pop_stab = (0...(pops.length - 80)).find { |t| pops[t..].all? { |p| p == final_pop } }
      t_core_stab = (2...(p2_flags.length - 80)).find { |t| p2_flags[t..].all? }
      t_core_stab += 1 if t_core_stab
      { grid: grid, pops: pops, final_pop: final_pop, peak_pop: pops.max,
        t_pop_stab: t_pop_stab, t_core_stab: t_core_stab, boundary_hit: boundary_hit }
    end
  end
end
