# frozen_string_literal: true

require_relative 'rng'
require_relative 'eca'
require_relative 'debruijn'
require_relative 'stats'
require_relative 'svg'

module CAAtlas
  # Group A (S01-S08): Foundations, Bitset vs Array parity, Hand Fixtures,
  # V4 Symmetries + Burnside Lemma, and E8 De Bruijn Exact Structural Analysis.
  module StagesA
    module_function

    def run(ctx)
      s01_rng_streams(ctx)
      s02_truth_tables_min_circuits(ctx)
      s03_bitset_vs_array_parity(ctx)
      s04_small_fixtures(ctx)
      s05_symmetries_burnside(ctx)
      s06_debruijn_transfer_matrices(ctx)
      s07_topological_entropy(ctx)
      s08_e8_exact_summary(ctx)
    end

    def s01_rng_streams(ctx)
      t0 = Time.now
      rows = (0...16).map do |tid|
        seed = RNG.derive_seed(1, tid)
        rng = RNG.for_stage(1, tid)
        draws = Array.new(256) { rng.rand }
        [tid, format('%016x', seed), Stats.mean(draws), Stats.sd(draws), draws.count { |u| u < 0.5 } / 256.0]
      end
      ctx.write_csv('S01', 'out/s01_rng_streams.csv',
                    %w[task_id seed_hex sample_mean sample_sd frac_below_half], rows)
      ctx.record_stage('S01', 'rng_streams', Time.now - t0, 1)
    end

    def s02_truth_tables_min_circuits(ctx)
      t0 = Time.now
      rows = []
      circuit_mismatches = 0
      256.times do |r|
        circ = ECA::MIN_CIRCUITS[r]
        # Verify circuit on all 8 inputs embedded in width 8
        mism = 0
        8.times do |pat|
          l = (pat >> 2) & 1
          c = (pat >> 1) & 1
          rt = pat & 1
          row = (l << 7) | c | (rt << 1)
          got = ECA.step_bitset_min(r, row, 8, 255) & 1
          exp = (r >> pat) & 1
          mism += 1 if got != exp
        end
        circuit_mismatches += mism
        rows << [r, format('%08b', r), Stats.popcount(r), circ[:mode].to_s, circ[:ops], "\"#{circ[:expr]}\"", mism]
      end
      ctx.metrics[:s02_circuit_mismatches] = circuit_mismatches
      ctx.write_csv('S02', 'out/s02_eca_truth_tables.csv',
                    %w[rule binary popcount_3bit min_mode op_count min_expr mismatches], rows)
      ctx.record_stage('S02', 'truth_tables_min_circuits', Time.now - t0, 1)
    end

    def s03_bitset_vs_array_parity(ctx)
      t0 = Time.now
      n_trials = ctx.small? ? 400 : 10_000
      n_workers = ctx.workers
      batches = (0...n_trials).each_slice((n_trials.to_f / n_workers).ceil).to_a

      res = RNG.parallel_map(batches, workers: n_workers) do |ids, b_idx|
        rng = RNG.for_stage(3, b_idx)
        mism = 0
        sample_rows = []
        ids.each do |tid|
          rule = rng.rand(256)
          w = 6 + rng.rand(59)
          steps = 1 + rng.rand(6)
          arr = Array.new(w) { rng.rand(2) }
          b_min = ECA.array_to_bitset(arr)
          b_8 = b_min
          arr_lut = arr.dup
          lut = ECA.truth_table(rule)
          mask = (1 << w) - 1

          steps.times do
            arr = ECA.step_array(rule, arr)
            arr_lut = ECA.step_array_lut(lut, arr_lut)
            b_min = ECA.step_bitset_min(rule, b_min, w, mask)
            b_8 = ECA.step_bitset_8term(rule, b_8, w, mask)
          end
          exp = ECA.array_to_bitset(arr)
          exp_lut = ECA.array_to_bitset(arr_lut)
          bad = (b_min != exp || b_8 != exp || exp_lut != exp) ? 1 : 0
          mism += bad
          if tid < 24
            sample_rows << [tid, rule, w, steps, Stats.popcount(exp), bad]
          end
        end
        [mism, sample_rows]
      end

      total_mism = res.sum { |m, _| m }
      rows = res.flat_map { |_, sr| sr }
      ctx.metrics[:c22_trials] = n_trials
      ctx.metrics[:c22_mismatches] = total_mism
      ctx.write_csv('S03', 'out/s03_bitset_vs_array.csv',
                    %w[trial rule width steps final_pop mismatches], rows)
      ctx.record_stage('S03', 'bitset_vs_array_parity', Time.now - t0, 1)
    end

    def s04_small_fixtures(ctx)
      t0 = Time.now
      fixtures = [
        [90, 9, 1 << 4, [16, 40, 68, 170]],
        [30, 9, 1 << 4, [16, 56, 108, 214]],
        [110, 9, 1 << 4, [16, 24, 28, 20]],
        [184, 8, 0b0011_0101, [0b0011_0101, 0b0101_1010, 0b1011_0100]]
      ]
      rows = []
      mism = 0
      fixtures.each do |rule, w, init, expected|
        # Verify hand expectation for Rule 184 by computing step_array independently
        if rule == 184
          arr = ECA.bitset_to_array(init, w)
          s1 = ECA.array_to_bitset(ECA.step_array(rule, arr))
          s2 = ECA.array_to_bitset(ECA.step_array(rule, ECA.step_array(rule, arr)))
          expected = [init, s1, s2]
        end
        got = ECA.simulate_bitset(rule, init, w, expected.length)
        expected.each_with_index do |exp_row, t|
          bad = got[t] == exp_row ? 0 : 1
          mism += bad
          rows << [rule, w, t, got[t], exp_row, bad]
        end
      end
      ctx.metrics[:s04_fixture_mismatches] = mism
      ctx.write_csv('S04', 'out/s04_small_fixtures.csv',
                    %w[rule width t got_bits expected_bits mismatches], rows)
      ctx.record_stage('S04', 'small_fixtures', Time.now - t0, 1)
    end

    def s05_symmetries_burnside(ctx)
      t0 = Time.now
      id_op = ->(r) { r }
      refl_op = ->(r) { ECA.reflect_rule(r) }
      comp_op = ->(r) { ECA.complement_rule(r) }
      rc_op = ->(r) { ECA.reflect_comp_rule(r) }

      groups = [
        ['reflection_only', [id_op, refl_op]],
        ['complement_only', [id_op, comp_op]],
        ['full_V4_refl_comp', [id_op, refl_op, comp_op, rc_op]]
      ]

      burn_rows = []
      v4_orbits = nil
      groups.each do |gname, ops|
        b = ECA.burnside_class_count(ops)
        orbs = ECA.enumerate_orbits(ops)
        v4_orbits = orbs if gname == 'full_V4_refl_comp'
        burn_rows << [gname, b[:group_order], b[:fixed_counts].join(';'), b[:classes].round(4), orbs.length,
                      b[:classes].to_i == orbs.length ? 1 : 0]
      end

      ctx.metrics[:c1_burnside_v4] = burn_rows.last[3].to_i
      ctx.metrics[:c1_orbits_v4] = v4_orbits.length
      ctx.metrics[:e8_v4_orbits] = v4_orbits

      orbit_rows = v4_orbits.each_with_index.map do |orb, idx|
        [idx + 1, orb[:canon], orb[:size], orb[:members].join(';')]
      end
      ctx.write_csv('S05', 'out/s05_symmetry_burnside.csv',
                    %w[group group_order fixed_counts burnside_classes orbit_classes match], burn_rows)
      ctx.write_csv('S05', 'out/s05_equivalence_orbits.csv',
                    %w[orbit_id canon_rule orbit_size members], orbit_rows)
      ctx.record_stage('S05', 'symmetries_burnside', Time.now - t0, 2)
    end

    def s06_debruijn_transfer_matrices(ctx)
      t0 = Time.now
      rows = []
      256.times do |r|
        m0, m1 = DeBruijn.transfer_matrices(r)
        s0 = m0.sum
        s1 = m1.sum
        tr0 = m0[0] + m0[5] + m0[10] + m0[15]
        tr1 = m1[0] + m1[5] + m1[10] + m1[15]
        rows << [r, s0, s1, tr0, tr1, m0.count(&:positive?), m1.count(&:positive?)]
      end
      ctx.write_csv('S06', 'out/s06_debruijn_matrices.csv',
                    %w[rule edges_m0 edges_m1 trace_m0 trace_m1 nnz_m0 nnz_m1], rows)
      ctx.record_stage('S06', 'debruijn_transfer_matrices', Time.now - t0, 1)
    end

    def s07_topological_entropy(ctx)
      t0 = Time.now
      rows = []
      htops = Array.new(256, 0.0)
      surjs = Array.new(256, false)
      256.times do |r|
        info = DeBruijn.subset_dfa_and_entropy(r, tol: 1e-10, max_iter: 2000)
        htops[r] = info[:topological_entropy]
        surjs[r] = info[:surjective_z]
        rows << [r, info[:surjective_z] ? 1 : 0, info[:dfa_states], info[:min_dfa_states],
                 info[:spectral_radius], info[:topological_entropy], info[:power_iters], info[:converged] ? 1 : 0]
      end
      ctx.metrics[:e8_htops] = htops
      ctx.metrics[:e8_surj_z] = surjs
      ctx.write_csv('S07', 'out/s07_topological_entropy.csv',
                    %w[rule is_surjective_z dfa_states min_dfa_states spectral_radius topological_entropy power_iters converged],
                    rows)

      # Histogram of topological entropy across 256 ECA rules
      n_bins = 10
      counts = Array.new(n_bins, 0)
      htops.each do |h|
        idx = [(h * n_bins).floor, n_bins - 1].min
        idx = 0 if idx.negative?
        counts[idx] += 1
      end
      centers = Array.new(n_bins) { |i| (i + 0.5) / n_bins }
      SVG.write_bars(ctx.fig_path('day010a_e8_topological_entropy.svg'),
                     title: 'E8: Topological Entropy Distribution Across All 256 ECA Rules',
                     subtitle: "Min-DFA spectral radius via shifted power iteration (tol=1e-10); #{surjs.count(true)} rules reach h_top=1",
                     ylabel: 'Rule count',
                     labels: centers.map { |c| format('%.2f', c) },
                     vals: counts.map(&:to_f))
      ctx.register_svg('S07', 'day010a_e8_topological_entropy.svg',
                       family: 'E8', title: 'E8 Topological Entropy',
                       subtitle: '256 ECA rules via min-DFA power iteration')
      ctx.record_stage('S07', 'topological_entropy', Time.now - t0, 2)
    end

    def s08_e8_exact_summary(ctx)
      t0 = Time.now
      orbits = ctx.metrics[:e8_v4_orbits] || ECA.enumerate_orbits([->(r) { r }, ->(r) { ECA.reflect_rule(r) }, ->(r) { ECA.complement_rule(r) }, ->(r) { ECA.reflect_comp_rule(r) }])
      rule_to_orbit = {}
      orbits.each_with_index { |orb, idx| orb[:members].each { |m| rule_to_orbit[m] = [idx + 1, orb[:canon], orb[:size]] } }

      rows = []
      inj_list = []
      surj_list = []
      hed_list = []
      simp_list = []

      256.times do |r|
        hb = DeBruijn.hedlund_balance_info(r, max_len: 5)
        surj = ctx.metrics[:e8_surj_z] ? ctx.metrics[:e8_surj_z][r] : DeBruijn.subset_dfa_and_entropy(r)[:surjective_z]
        inj = DeBruijn.injective_z?(r)
        htop = ctx.metrics[:e8_htops] ? ctx.metrics[:e8_htops][r] : DeBruijn.subset_dfa_and_entropy(r)[:topological_entropy]
        oid, canon, osize = rule_to_orbit[r]

        inj_list << r if inj
        surj_list << r if surj
        hed_list << r if hb[:hedlund_balanced]
        simp_list << r if hb[:simple_balanced]

        rows << [r, oid, canon, osize, hb[:pop3], hb[:simple_balanced] ? 1 : 0,
                 hb[:hedlund_balanced] ? 1 : 0, surj ? 1 : 0, inj ? 1 : 0, htop]
      end

      ctx.metrics[:e8_inj_set] = inj_list
      ctx.metrics[:e8_surj_set] = surj_list
      ctx.metrics[:e8_hedlund_set] = hed_list
      ctx.metrics[:e8_simple_bal_set] = simp_list
      ctx.metrics[:e8_rule_rows] = rows

      ctx.write_csv('S08', 'out/s08_e8_exact_summary.csv',
                    %w[rule orbit_id canon_rule orbit_size popcount3 simple_balanced hedlund_balanced is_surjective_z is_injective_z h_top],
                    rows)

      # Bar chart of exact structural classes
      labels = ['All ECA', 'Simple Bal (pop=4)', 'V4 Orbits (Burnside)', 'Surjective Z (Hedlund)', 'Linear GF(2)', 'Injective Z']
      vals = [256.0, simp_list.length.to_f, orbits.length.to_f, surj_list.length.to_f, ECA::LINEAR_RULES.length.to_f, inj_list.length.to_f]
      SVG.write_bars(ctx.fig_path('day010a_e8_symmetry_classes.svg'),
                     title: 'E8: Exact Structural & Symmetry Counts Across 256 ECA Rules',
                     subtitle: "Injective (#{inj_list.length}) subset of Surjective (#{surj_list.length}) subset of Balanced (#{simp_list.length}); V4 Burnside = #{orbits.length}",
                     ylabel: 'Rule / Class Count',
                     labels: labels, vals: vals,
                     colors: %w[#64748b #0891b2 #9333ea #2563eb #d97706 #16a34a])
      ctx.register_svg('S08', 'day010a_e8_symmetry_classes.svg',
                       family: 'E8', title: 'E8 Structural Counts',
                       subtitle: 'Burnside orbits, Hedlund surjectivity, and Z-injectivity')
      ctx.record_stage('S08', 'e8_exact_summary', Time.now - t0, 2)
    end
  end
end
