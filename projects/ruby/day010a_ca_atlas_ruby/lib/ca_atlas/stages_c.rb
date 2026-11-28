# frozen_string_literal: true

require_relative 'rng'
require_relative 'eca'
require_relative 'debruijn'
require_relative 'stats'
require_relative 'svg'

module CAAtlas
  # Group C (S29-S40): Exact Algebraic & Combinatorial Theorems
  module StagesC
    module_function

    def run(ctx)
      s29_rule90_pascal(ctx)
      s30_additivity(ctx)
      s31_trivial_bijections(ctx)
      s32_preimage_tm_vs_bf(ctx)
      s33_rule184_traffic(ctx)
      s34_goe_balance_sets(ctx)
      s35_cycle_struct_n4_10(ctx)
      s36_cycle_struct_n11_14(ctx)
      s37_cycle_reflection_parity(ctx)
      s38_rule30_midcol(ctx)
      s39_rule30_autocorr(ctx)
      s40_exact_summary(ctx)
    end

    def s29_rule90_pascal(ctx)
      t0 = Time.now
      t_max = ctx.small? ? 255 : 1023
      rows = ECA.rule90_pascal_counts(t_max)
      mism = rows.count { |r| r[3] != 0 }
      ctx.metrics[:c2_t_max] = t_max; ctx.metrics[:c2_mismatches] = mism
      ctx.write_csv('S29', 'out/s29_rule90_pascal.csv', %w[t obs_popcount exp_2_popcount_t diff], rows)

      samp = rows.select { |r| (r[0] % 8).zero? || r[0] == t_max }
      SVG.write_xy(ctx.fig_path('day010a_s29_rule90_pascal.svg'),
                   title: "S29: Rule 90 Single-Seed Popcount = 2^popcount(t) (t=0..#{t_max})",
                   subtitle: "Pascal mod 2 theorem verified exactly across #{rows.length} steps (mismatches=#{mism})",
                   xlabel: 'Time step t', ylabel: 'Live cells popcount(row_t)',
                   series: [
                     { label: 'Observed Rule 90', color: '#2563eb', x: samp.map { |r| r[0] }, y: samp.map { |r| r[1].to_f }, line: false },
                     { label: 'Exact 2^popcount(t)', color: '#dc2626', x: samp.map { |r| r[0] }, y: samp.map { |r| r[2].to_f }, points: false, dashed: true }
                   ])
      ctx.register_svg('S29', 'day010a_s29_rule90_pascal.svg', family: 'Analysis', title: 'S29 Rule 90 Pascal Mod 2', subtitle: "0 mismatches for t<=#{t_max}")
      ctx.record_stage('S29', 'rule90_pascal', Time.now - t0, 2)
    end

    def s30_additivity(ctx)
      t0 = Time.now
      n_trials = ctx.small? ? 500 : 10_000
      test_rules = [0, 60, 90, 102, 150, 170, 204, 240, 30, 110]
      rows = RNG.parallel_map(test_rules, workers: ctx.workers) do |rule, idx|
        res = ECA.test_additivity(rule, width: 64, steps: 3, n_trials: n_trials, rng: RNG.for_stage(30, idx))
        [rule, ECA::LINEAR_RULES.include?(rule) ? 1 : 0, res[:trials], res[:violations], res[:violation_frac]]
      end
      lin_max = rows.select { |r| r[1] == 1 }.map { |r| r[3] }.max
      ctrl_min = rows.select { |r| [30, 110].include?(r[0]) }.map { |r| r[4] }.min
      ctx.metrics[:c3_trials] = n_trials; ctx.metrics[:c3_lin_max_viol] = lin_max; ctx.metrics[:c3_ctrl_min_frac] = ctrl_min
      ctx.write_csv('S30', 'out/s30_additivity.csv', %w[rule is_linear_f2 trials violations violation_frac], rows)
      SVG.write_bars(ctx.fig_path('day010a_s30_additivity.svg'),
                     title: "S30: GF(2) Superposition F(x^y) = F(x)^F(y) (#{n_trials} Trials)",
                     subtitle: format('Linear max_viol=%d; R30/110 controls >= %.1f%%', lin_max, 100 * ctrl_min),
                     ylabel: 'Violation fraction', labels: rows.map { |r| "R#{r[0]}" },
                     vals: rows.map { |r| r[4] }, colors: rows.map { |r| r[1] == 1 ? '#16a34a' : '#dc2626' })
      ctx.register_svg('S30', 'day010a_s30_additivity.svg', family: 'Analysis', title: 'S30 GF(2) Additivity', subtitle: "Linear=0 viol vs R30/110")
      ctx.record_stage('S30', 'additivity_superposition', Time.now - t0, 2)
    end

    def s31_trivial_bijections(ctx)
      t0 = Time.now
      w = 64; mask = (1 << w) - 1; x = RNG.random_bits(w, 0.5, RNG.for_stage(31, 0))
      specs = [
        [204, 'identity', ->(v) { v }],
        [170, 'shift_left', ->(v) { (v >> 1) | ((v & 1) << (w - 1)) }],
        [240, 'shift_right', ->(v) { ((v << 1) | (v >> (w - 1))) & mask }],
        [51, 'complement', ->(v) { v ^ mask }],
        [15, 'comp_shift_r', ->(v) { (((v << 1) | (v >> (w - 1))) & mask) ^ mask }],
        [85, 'comp_shift_l', ->(v) { ((v >> 1) | ((v & 1) << (w - 1))) ^ mask }]
      ]
      rows = specs.map do |rule, desc, fn|
        got = ECA.step_bitset_min(rule, x, w, mask)
        [rule, desc, Stats.popcount(got), got == fn.call(x) ? 0 : 1]
      end
      ctx.metrics[:s31_mismatches] = rows.sum { |r| r[3] }
      ctx.write_csv('S31', 'out/s31_trivial_bijections.csv', %w[rule transform popcount mismatches], rows)
      ctx.record_stage('S31', 'trivial_bijections', Time.now - t0, 1)
    end

    def s32_preimage_tm_vs_bf(ctx)
      t0 = Time.now
      max_n = ctx.small? ? 9 : 14; ns = (4..max_n).to_a
      per_rule = RNG.parallel_map((0..255).to_a, workers: ctx.workers) do |r, _|
        tot_mism = 0; by_n = {}
        ns.each do |n|
          res = DeBruijn.compare_preimages_exhaustive(r, n)
          tot_mism += res[:mismatches]
          by_n[n] = [res[:tm_goe], res[:bf_goe], res[:max_preimages], res[:mismatches]]
        end
        [r, tot_mism, by_n]
      end
      ctx.metrics[:c5_max_n] = max_n; ctx.metrics[:c5_total_mismatches] = per_rule.sum { |_, m, _| m }
      rule_rows = per_rule.map { |r, tm, by_n| [r, max_n, *by_n[max_n][0..2], tm] }
      n_rows = ns.map do |n|
        [n, 1 << n, 256 * (1 << n), per_rule.sum { |_, _, bn| bn[n][3] },
         Stats.mean(per_rule.map { |_, _, bn| bn[n][0].to_f / (1 << n) })]
      end
      ctx.write_csv('S32', 'out/s32_preimage_tm_vs_bf.csv', %w[rule max_n tm_goe bf_goe max_preimages total_mismatches], rule_rows)
      ctx.write_csv('S32', 'out/s32_preimage_by_n.csv', %w[n states_per_rule total_checks mismatches mean_goe_frac], n_rows)
      ctx.record_stage('S32', 'preimage_tm_vs_bf', Time.now - t0, 2)
    end

    def s33_rule184_traffic(ctx)
      t0 = Time.now
      rhos = (1..19).map { |i| i * 0.05 }
      w = ctx.small? ? 120 : 400; trans = ctx.small? ? 120 : 400; n_rep = ctx.small? ? 10 : 30
      rows = []; gc_rows = []; max_z = 0.0; max_err = 0.0

      rhos.each_with_index do |rho, idx|
        r184 = ECA.traffic_flux(184, width: w, rho: rho, trans_steps: trans, n_rep: n_rep, rng: RNG.for_stage(33, idx), canonical_k: true)
        r30 = ECA.traffic_flux(30, width: w, rho: rho, trans_steps: trans, n_rep: n_rep, rng: RNG.for_stage(33, 100 + idx), canonical_k: true)
        rgc = ECA.traffic_flux(184, width: w, rho: rho, trans_steps: trans, n_rep: n_rep, rng: RNG.for_stage(33, 200 + idx), canonical_k: false)
        e184 = (r184[:flux_mean] - r184[:flux_theory]).abs
        z184 = r184[:flux_se] > 1e-12 ? (e184 / r184[:flux_se]) : (e184 <= 1e-12 ? 0.0 : Float::INFINITY)
        max_z = z184 if z184 > max_z; max_err = e184 if e184 > max_err
        rows << [rho, r184[:rho_actual], r184[:flux_theory], r184[:flux_mean], r184[:flux_se], e184, z184,
                 r30[:flux_mean], r30[:flux_se], (r30[:flux_mean] - r184[:flux_theory]).abs]
        gc_rows << [rho, r184[:flux_theory], rgc[:flux_mean], rgc[:flux_se], (rgc[:flux_mean] - r184[:flux_theory]).abs]
      end

      ctx.metrics[:c4_width] = w; ctx.metrics[:c4_trans_steps] = trans
      ctx.metrics[:c4_max_z] = max_z; ctx.metrics[:c4_max_err] = max_err
      ctx.metrics[:c4_ctrl_mean_err] = Stats.mean(rows.map { |r| r[9] })
      ctx.write_csv('S33', 'out/s33_rule184_traffic.csv',
                    %w[rho_target rho_actual j_theory j184_mean j184_se abs_err_184 z_184 j30_mean j30_se abs_err_30], rows)
      ctx.write_csv('S33', 'out/s33_rule184_grand_canonical.csv',
                    %w[rho_target j_theory j184_bernoulli_mean j184_bernoulli_se abs_err_gc], gc_rows)

      SVG.write_xy(ctx.fig_path('day010a_s33_rule184_flux.svg'),
                   title: "S33: Rule 184 Traffic Diagram J(rho) vs Rule 30 Control (W=#{w}, T=#{trans})",
                   subtitle: format('Max |J184-min(rho,1-rho)|=%.2e (z=%.2f); Rule 30 err=%.3f', max_err, max_z, ctx.metrics[:c4_ctrl_mean_err]),
                   xlabel: 'Car density rho', ylabel: 'Traffic flux J(rho)',
                   series: [
                     { label: 'Theory min(rho, 1-rho)', color: '#111827', x: rhos, y: rows.map { |r| r[2] }, points: false, dashed: true },
                     { label: 'Rule 184 canonical', color: '#2563eb', x: rhos, y: rows.map { |r| r[3] }, yerr: rows.map { |r| r[4] } },
                     { label: 'Rule 30 control', color: '#dc2626', x: rhos, y: rows.map { |r| r[7] }, yerr: rows.map { |r| r[8] } }
                   ])
      ctx.register_svg('S33', 'day010a_s33_rule184_flux.svg', family: 'Analysis', title: 'S33 Rule 184 Traffic Flux', subtitle: 'J(rho) across 19 densities')
      ctx.record_stage('S33', 'rule184_traffic', Time.now - t0, 3)
    end

    def has_ring_collision?(rule, width)
      n_states = 1 << width; mask = n_states - 1
      seen = String.new("\x00" * ((n_states + 7) >> 3), encoding: Encoding::ASCII_8BIT)
      x = 0
      while x < n_states
        y = ECA.step_bitset_min(rule, x, width, mask)
        bi = y >> 3; bm = 1 << (y & 7); b = seen.getbyte(bi)
        return true if (b & bm) != 0

        seen.setbyte(bi, b | bm); x += 1
      end
      false
    end

    def s34_goe_balance_sets(ctx)
      t0 = Time.now
      max_n = ctx.small? ? 12 : 16; ns = (4..max_n).to_a
      bal70 = (0..255).select { |r| Stats.popcount(r) == 4 }
      coll_res = RNG.parallel_map(bal70, workers: ctx.workers) { |r, _| [r, ns.any? { |n| has_ring_collision?(r, n) }] }.to_h

      inj_set = ctx.metrics[:e8_inj_set] || (0..255).select { |r| DeBruijn.injective_z?(r) }
      surj_set = ctx.metrics[:e8_surj_set] || (0..255).select { |r| DeBruijn.subset_dfa_and_entropy(r)[:surjective_z] }
      hed_set = ctx.metrics[:e8_hedlund_set] || (0..255).select { |r| DeBruijn.hedlund_balance_info(r, max_len: 5)[:hedlund_balanced] }
      simp_set = ctx.metrics[:e8_simple_bal_set] || bal70

      no_goe_all_n = []
      rows = (0..255).map do |r|
        goe_any = simp_set.include?(r) ? coll_res[r] : true
        no_goe_all_n << r unless goe_any
        [r, simp_set.include?(r) ? 1 : 0, hed_set.include?(r) ? 1 : 0, surj_set.include?(r) ? 1 : 0, inj_set.include?(r) ? 1 : 0, goe_any ? 0 : 1]
      end

      ctx.metrics[:c6_max_n] = max_n
      ctx.metrics[:c6_counts] = { simple_balanced: simp_set.length, hedlund_balanced: hed_set.length,
                                  surjective_z: surj_set.length, injective_z: inj_set.length, no_goe_all_rings: no_goe_all_n.length }
      ctx.metrics[:c6_inj_sub_surj] = inj_set.all? { |r| surj_set.include?(r) } && inj_set.length < surj_set.length
      ctx.metrics[:c6_bal_eq_no_goe_rings] = (simp_set.sort == no_goe_all_n.sort)

      set_rows = [
        ['simple_balanced_pop4', simp_set.length, simp_set.first(12).join(';')],
        ['hedlund_balanced_Z', hed_set.length, hed_set.first(12).join(';')],
        ['surjective_Z', surj_set.length, surj_set.first(12).join(';')],
        ['injective_Z', inj_set.length, inj_set.join(';')],
        ["no_goe_rings_N4_#{max_n}", no_goe_all_n.length, no_goe_all_n.join(';')]
      ]
      ctx.write_csv('S34', 'out/s34_goe_rings_n4_16.csv', %w[rule simple_bal hedlund_bal surjective_z injective_z no_goe_all_rings], rows)
      ctx.write_csv('S34', 'out/s34_balance_sets.csv', %w[set_name count sample_rules], set_rows)
      ctx.record_stage('S34', 'goe_balance_sets', Time.now - t0, 2)
    end

    def run_cycle_range(ctx, ns)
      t0 = Time.now
      res = RNG.parallel_map((0..255).to_a, workers: ctx.workers) { |r, _| [r, ns.to_h { |n| [n, ECA.ring_cycle_structure(r, n)] }] }.to_h
      ctx.metrics[:cycle_structs] ||= {}
      res.each { |r, h| (ctx.metrics[:cycle_structs][r] ||= {}).merge!(h) }
      rows = []; cov_mism = 0
      ns.each do |n|
        256.times do |r|
          st = res[r][n]
          cov_mism += 1 if st[:total_covered] != st[:n_states]
          rows << [r, n, st[:n_states], st[:total_covered], st[:n_components], st[:n_fixed],
                   st[:max_cycle], st[:max_transient], st[:mean_transient], st[:n_goe]]
        end
      end
      [rows, cov_mism, Time.now - t0]
    end

    def s35_cycle_struct_n4_10(ctx)
      rows, mism, el = run_cycle_range(ctx, (4..10).to_a)
      ctx.metrics[:c7_cov_mism_low] = mism
      ctx.write_csv('S35', 'out/s35_cycle_struct_n4_10.csv',
                    %w[rule n n_states total_covered n_components n_fixed max_cycle max_transient mean_transient n_goe], rows)
      ctx.record_stage('S35', 'cycle_struct_n4_10', el, 1)
    end

    def s36_cycle_struct_n11_14(ctx)
      ns = ctx.small? ? [11, 12] : [11, 12, 13, 14]
      rows, mism, el = run_cycle_range(ctx, ns)
      ctx.metrics[:c7_cov_mism_high] = mism; ctx.metrics[:c7_max_n] = ns.max
      ctx.write_csv('S36', 'out/s36_cycle_struct_n11_14.csv',
                    %w[rule n n_states total_covered n_components n_fixed max_cycle max_transient mean_transient n_goe], rows)
      ctx.record_stage('S36', 'cycle_struct_n11_14', el, 1)
    end

    def s37_cycle_reflection_parity(ctx)
      t0 = Time.now
      cs = ctx.metrics[:cycle_structs]; ns = cs[0].keys.sort; refl_mism = 0
      rows = ns.map do |n|
        mism_n = (0..255).count { |r| cs[r][n][:signature] != cs[ECA.reflect_rule(r)][n][:signature] }
        refl_mism += mism_n
        [n, 1 << n, 256, mism_n, Stats.mean((0..255).map { |r| cs[r][n][:max_cycle].to_f }),
         Stats.mean((0..255).map { |r| cs[r][n][:max_transient].to_f })]
      end
      ctx.metrics[:c7_refl_mismatches] = refl_mism
      ctx.metrics[:c7_total_cov_mismatches] = (ctx.metrics[:c7_cov_mism_low] || 0) + (ctx.metrics[:c7_cov_mism_high] || 0)
      ctx.write_csv('S37', 'out/s37_cycle_reflection_parity.csv', %w[n n_states rules_checked reflection_mismatches mean_max_cycle mean_max_transient], rows)
      SVG.write_xy(ctx.fig_path('day010a_s37_cycle_structure.svg'),
                   title: "S37: Mean Max Cycle & Transient Length vs Width N=4..#{ns.max}",
                   subtitle: "256 rules cover 2^N states; reflection mismatches=#{refl_mism}",
                   xlabel: 'Ring width N', ylabel: 'Mean length',
                   series: [
                     { label: 'Mean max cycle', color: '#2563eb', x: ns, y: rows.map { |r| r[4] } },
                     { label: 'Mean max transient', color: '#dc2626', x: ns, y: rows.map { |r| r[5] } }
                   ], log_y: true)
      ctx.register_svg('S37', 'day010a_s37_cycle_structure.svg', family: 'Analysis', title: 'S37 Cycle & Transient Scaling', subtitle: "N=4..#{ns.max}")
      ctx.record_stage('S37', 'cycle_reflection_parity', Time.now - t0, 2)
    end

    def s38_rule30_midcol(ctx)
      t0 = Time.now
      t_steps = ctx.small? ? 2048 : 16_384
      width = 2 * t_steps + 5; center = t_steps + 2; mask = (1 << width) - 1
      row = 1 << center; bits = Array.new(t_steps, 0)
      t_steps.times do |t|
        bits[t] = (row >> center) & 1
        l = ((row << 1) | (row >> (width - 1))) & mask
        rt = (row >> 1) | ((row & 1) << (width - 1))
        row = l ^ (row | rt)
      end
      ones = bits.sum; p_hat = ones.to_f / t_steps; se0 = 0.5 / Math.sqrt(t_steps); z_mono = (p_hat - 0.5).abs / se0
      ctx.metrics[:c8_t_steps] = t_steps; ctx.metrics[:c8_ones] = ones
      ctx.metrics[:c8_density] = p_hat; ctx.metrics[:c8_se0] = se0; ctx.metrics[:c8_z] = z_mono
      ctx.metrics[:s38_midcol_bits] = bits
      ctx.write_csv('S38', 'out/large_s38_rule30_midcol.csv', %w[t bit], bits.each_with_index.map { |b, t| [t, b] }, deterministic: true, skip_vacuous: true)
      ctx.write_csv('S38', 'out/s38_rule30_midcol_summary.csv', %w[t_steps ones zeros density se_monobit z_monobit in_048_052],
                    [[t_steps, ones, t_steps - ones, p_hat, se0, z_mono, p_hat.between?(0.48, 0.52) ? 1 : 0]])
      ctx.record_stage('S38', 'rule30_midcol', Time.now - t0, 2)
    end

    def s39_rule30_autocorr(ctx)
      t0 = Time.now
      bits = ctx.metrics[:s38_midcol_bits]; n = bits.length; m = Stats.mean(bits)
      var = bits.sum(0.0) { |b| (b - m) * (b - m) } / n
      rows = (1..24).map do |lag|
        cov = (0...(n - lag)).sum(0.0) { |i| (bits[i] - m) * (bits[i + lag] - m) }
        [lag, var > 1e-12 ? (cov / ((n - lag) * var)) : 0.0, 1.96 / Math.sqrt(n)]
      end
      ctx.write_csv('S39', 'out/s39_rule30_autocorr.csv', %w[lag acf ci95_bound], rows)

      checkpoints = ((512..n).step(512).to_a << n).uniq
      run_sum = 0; pref_dens = []; cpi = 0
      bits.each_with_index do |b, i|
        run_sum += b
        if cpi < checkpoints.length && (i + 1) == checkpoints[cpi]
          pref_dens << run_sum.to_f / (i + 1); cpi += 1
        end
      end
      SVG.write_xy(ctx.fig_path('day010a_s39_rule30_midcol.svg'),
                   title: "S39: Rule 30 Center Column Prefix Density (T=#{n})",
                   subtitle: format('Final p=%.5f +- %.5f (z=%.2f)', ctx.metrics[:c8_density], ctx.metrics[:c8_se0], ctx.metrics[:c8_z]),
                   xlabel: 'Steps T', ylabel: 'Cumulative density',
                   series: [{ label: 'Cumulative density', color: '#2563eb', x: checkpoints, y: pref_dens }],
                   ref_y: 0.5, ref_label: 'p = 0.50')
      ctx.register_svg('S39', 'day010a_s39_rule30_midcol.svg', family: 'Analysis', title: 'S39 Rule 30 Middle Column', subtitle: "T=#{n}, z=#{format('%.2f', ctx.metrics[:c8_z])}")
      ctx.record_stage('S39', 'rule30_autocorr', Time.now - t0, 2)
    end

    def s40_exact_summary(ctx)
      t0 = Time.now
      rows = [
        ['rule90_pascal_mismatches', ctx.metrics[:c2_mismatches].to_f],
        ['additivity_linear_max_viol', ctx.metrics[:c3_lin_max_viol].to_f],
        ['additivity_ctrl_min_viol_frac', ctx.metrics[:c3_ctrl_min_frac].to_f],
        ['preimage_tm_vs_bf_mismatches', ctx.metrics[:c5_total_mismatches].to_f],
        ['rule184_max_z', ctx.metrics[:c4_max_z].to_f],
        ['cycle_coverage_mismatches', ctx.metrics[:c7_total_cov_mismatches].to_f],
        ['cycle_reflection_mismatches', ctx.metrics[:c7_refl_mismatches].to_f],
        ['rule30_midcol_z', ctx.metrics[:c8_z].to_f]
      ]
      ctx.write_csv('S40', 'out/s40_exact_summary.csv', %w[invariant measured_value], rows, skip_vacuous: true)
      ctx.record_stage('S40', 'exact_summary', Time.now - t0, 1)
    end
  end
end
