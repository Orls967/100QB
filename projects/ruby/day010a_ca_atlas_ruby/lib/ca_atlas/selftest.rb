# frozen_string_literal: true

require_relative 'rng'
require_relative 'eca'
require_relative 'debruijn'
require_relative 'families'
require_relative 'life'
require_relative 'langton'

module CAAtlas
  # Single built-in self-test suite (rake selftest).
  module SelfTest
    module_function

    def run
      failures = 0
      puts '[selftest] Starting ca_atlas Ruby self-test suite...'

      # 1. Rule 90 three steps from single seed computed by hand (width=9, center=4)
      # t=0: 000010000 (1<<4 = 16)
      # t=1: 000101000 (bits 3,5 = 40)
      # t=2: 001000100 (bits 2,6 = 68)
      # t=3: 010101010 (bits 1,3,5,7 = 170)
      r90 = ECA.simulate_bitset(90, 1 << 4, 9, 4)
      hand90 = [16, 40, 68, 170]
      if r90 == hand90
        puts '  [OK] 1. Rule 90 3 steps from single seed matches hand calc [16, 40, 68, 170]'
      else
        puts "  [FAIL] 1. Rule 90 mismatch: got=#{r90} expected=#{hand90}"
        failures += 1
      end

      # 2. ECA symmetry equivalence classes = 88 via Burnside AND orbit enumeration
      v4_ops = [
        ->(r) { r },
        ->(r) { ECA.reflect_rule(r) },
        ->(r) { ECA.complement_rule(r) },
        ->(r) { ECA.reflect_comp_rule(r) }
      ]
      burn = ECA.burnside_class_count(v4_ops)
      orbits = ECA.enumerate_orbits(v4_ops)
      if burn[:classes] == 88.0 && orbits.length == 88 && burn[:fixed_counts] == [256, 64, 16, 16]
        puts "  [OK] 2. Symmetry classes: Burnside=#{burn[:classes].to_i} (fixed=#{burn[:fixed_counts]}), orbits=#{orbits.length}"
      else
        puts "  [FAIL] 2. Symmetry classes mismatch: burn=#{burn} orbits=#{orbits.length}"
        failures += 1
      end

      # 3. Conway's Game of Life glider after 4 generations moves (+1, +1)
      g0 = Life.place_coords(16, 16, Life::GLIDER, ox: 4, oy: 4)
      g4 = g0
      4.times { g4 = Life.step_conway_bitsliced(g4, 16) }
      expected_g4 = Life.place_coords(16, 16, Life::GLIDER, ox: 5, oy: 5)
      if g4 == expected_g4
        puts '  [OK] 3. Conway Life glider after 4 generations translates exactly by (+1, +1)'
      else
        puts '  [FAIL] 3. Conway Life glider mismatch after 4 steps'
        failures += 1
      end

      # 4. Ring cycle structure N=4 Rule 204 (Identity): 16 fixed points, 0 transients, 0 GoE
      cyc204 = ECA.ring_cycle_structure(204, 4)
      if cyc204[:total_covered] == 16 && cyc204[:n_components] == 16 &&
         cyc204[:n_fixed] == 16 && cyc204[:n_goe].zero? && cyc204[:max_transient].zero?
        puts '  [OK] 4. N=4 Rule 204 cycle structure: 16 fixed points, 0 GoE, 16/16 states covered'
      else
        puts "  [FAIL] 4. N=4 Rule 204 mismatch: #{cyc204}"
        failures += 1
      end

      # 5. Bitset vs Array exact parity across 100 random (rule, width, steps) cases
      rng = RNG.for_stage(0, 5)
      mismatches_1d = 0
      100.times do
        rule = rng.rand(256)
        w = 8 + rng.rand(49)
        t_steps = 1 + rng.rand(8)
        init_arr = Array.new(w) { rng.rand(2) }
        init_bits = ECA.array_to_bitset(init_arr)

        arr_state = init_arr
        bit_state_min = init_bits
        bit_state_8 = init_bits
        mask = (1 << w) - 1
        t_steps.times do
          arr_state = ECA.step_array(rule, arr_state)
          bit_state_min = ECA.step_bitset_min(rule, bit_state_min, w, mask)
          bit_state_8 = ECA.step_bitset_8term(rule, bit_state_8, w, mask)
        end
        expected = ECA.array_to_bitset(arr_state)
        mismatches_1d += 1 if bit_state_min != expected || bit_state_8 != expected
      end
      if mismatches_1d.zero?
        puts '  [OK] 5. Bitset (8-term & minimized) == Array across 100 random (rule, W, T) cases'
      else
        puts "  [FAIL] 5. Bitset vs Array mismatches=#{mismatches_1d}"
        failures += 1
      end

      # 6. Extra fast sanity: de Bruijn preimage N=4 match, Life bit-sliced vs Array, Fredkin & Langton rev
      db_errs = [0, 30, 90, 110, 184, 204].sum { |r| DeBruijn.compare_preimages_exhaustive(r, 4)[:mismatches] }
      life_arr = Array.new(12) { Array.new(12) { rng.rand(2) } }
      life_bits = Life.grid2d_to_bitset(life_arr)
      b_m, s_m = Life.parse_bs('B36/S23')
      life_ok = (Life.grid2d_to_bitset(Life.step_bs_array(life_arr, b_m, s_m)) == Life.step_bs_bitsliced(life_bits, 12, b_m, s_m))
      fred_ok = Families.verify_fredkin_roundtrip(110, rng.rand(1 << 16), rng.rand(1 << 16), 16, 25)[:exact]
      ant_ok = Langton.verify_reversible('RLR', steps: 200)[:exact_reverted]
      if db_errs.zero? && life_ok && fred_ok && ant_ok
        puts '  [OK] 6. Sanity: de Bruijn N=4, Life HighLife bit-sliced vs Array, Fredkin & Langton reversible'
      else
        puts "  [FAIL] 6. Sanity db=#{db_errs} life=#{life_ok} fred=#{fred_ok} ant=#{ant_ok}"
        failures += 1
      end

      puts "[selftest] Finished with #{failures} failure(s)."
      failures.zero?
    end
  end
end
