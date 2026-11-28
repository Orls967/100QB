# frozen_string_literal: true

require_relative 'rng'
require_relative 'eca'
require_relative 'debruijn'
require_relative 'stats'
require_relative 'svg'

module CAAtlas
  # Group B (S09-S28): E1 Elementary Cellular Automata Atlas (256 rules x 2 SVGs + 256 CSVs,
  # a priori Wolfram classification, canonical check, and density phase map).
  module StagesB
    APRIORI_THRESHOLDS = {
      c1_max_h4_norm: 0.08, c1_max_activity: 0.01,
      c3_min_h4_norm: 0.70, c3_min_spread: 0.30, c3_min_zlib: 0.30,
      c4_min_spread: 0.05, c4_max_spread: 0.70, c4_min_h4_norm: 0.35,
      c4_min_zlib: 0.12, c4_max_zlib: 0.55, c4_min_activity: 0.02
    }.freeze

    module_function

    def run(ctx)
      ctx.metrics[:e1_records] ||= Array.new(256)
      16.times { |blk| run_e1_batch(ctx, format('S%02d', 9 + blk), blk * 16, blk * 16 + 15) }
      s25_e1_family_summary(ctx)
      s26_wolfram_classification(ctx)
      s27_canonical_check(ctx)
      s28_density_phase_map(ctx)
    end

    def classify_rule_apriori(rec)
      t = APRIORI_THRESHOLDS
      h4 = rec[:h4_norm]; act = rec[:activity]; spd = rec[:derrida_speed]; zlb = rec[:zlib_ratio]
      if h4 < t[:c1_max_h4_norm] && act < t[:c1_max_activity]
        'Class 1'
      elsif rec[:is_linear_f2] && spd > 0.1
        'Class 3L'
      elsif h4 >= t[:c3_min_h4_norm] && spd >= t[:c3_min_spread] && zlb >= t[:c3_min_zlib]
        'Class 3'
      elsif spd >= t[:c4_min_spread] && spd < t[:c4_max_spread] &&
            h4 >= t[:c4_min_h4_norm] && zlb >= t[:c4_min_zlib] && zlb < t[:c4_max_zlib] &&
            act >= t[:c4_min_activity]
        'Class 4'
      else
        'Class 2'
      end
    end

    def compute_rule_metrics(rule, small: false)
      w_m = small ? 64 : 128; t_m = small ? 64 : 128; n_rep = small ? 3 : 8
      dens_sum = 0.0; act_sum = 0.0; zlib_sum = 0.0; hk_sums = Array.new(8, 0.0)

      n_rep.times do |rep|
        init = RNG.random_bits(w_m, 0.5, RNG.for_stage(1000 + rule, rep))
        rows = ECA.simulate_bitset(rule, init, w_m, t_m)
        final_row = rows.last
        dens_sum += Stats.popcount(final_row).to_f / w_m
        act_sum += ((t_m - 32)...t_m).sum { |tt| Stats.popcount(rows[tt] ^ rows[tt - 1]).to_f / w_m } / 32.0
        zlib_sum += Stats.compress_spacetime_zlib(rows, w_m)[:ratio]
        (1..8).each { |k| hk_sums[k - 1] += Stats.block_entropy_bits(final_row, w_m, k) }
      end

      derr = ECA.measure_damage_spreading(rule, width: small ? 128 : 192, steps: small ? 32 : 48,
                                                n_rep: small ? 6 : 12, rng: RNG.for_stage(2000 + rule, 0))
      cyc8 = ECA.ring_cycle_structure(rule, 8)
      db_info = DeBruijn.subset_dfa_and_entropy(rule, tol: 1e-10, max_iter: 1000)
      rows_seed = ECA.simulate_bitset(rule, 1 << 32, 65, 64)
      rows_rand = ECA.simulate_bitset(rule, RNG.random_bits(64, 0.5, RNG.for_stage(3000 + rule, 0)), 64, 64)
      hk_bits = hk_sums.map { |s| s / n_rep }
      hk_norms = hk_bits.each_with_index.map { |hb, i| hb / (i + 1) }

      {
        rule: rule, density_final: dens_sum / n_rep, activity: act_sum / n_rep,
        hk_bits: hk_bits, hk_norms: hk_norms, h4_norm: hk_norms[3], zlib_ratio: zlib_sum / n_rep,
        derrida_speed: derr[:spread_speed_mean], derrida_frac: derr[:damage_frac_mean], derrida_excess: derr[:excess_damage_mean],
        n8_mean_trans: cyc8[:mean_transient], n8_max_cycle: cyc8[:max_cycle], n8_goe: cyc8[:n_goe],
        surjective_z: db_info[:surjective_z], injective_z: DeBruijn.injective_z?(rule),
        h_top: db_info[:topological_entropy], is_linear_f2: ECA::LINEAR_RULES.include?(rule),
        rows_seed: rows_seed, rows_rand: rows_rand
      }
    end

    def run_e1_batch(ctx, stage_id, r_start, r_end)
      t0 = Time.now
      records = RNG.parallel_map((r_start..r_end).to_a, workers: ctx.workers) { |r, _| compute_rule_metrics(r, small: ctx.small?) }
      files_written = 0
      records.each do |rec|
        r = rec[:rule]; ctx.metrics[:e1_records][r] = rec; rstr = format('%03d', r)
        seed_svg = "day010a_e1_rule#{rstr}_seed.svg"
        SVG.write_spacetime_1bit(ctx.fig_path(seed_svg), rec[:rows_seed], 65,
                                 title: "ECA Rule #{r} — Single Seed (W=65, T=64)",
                                 subtitle: format('h_top=%.3f | Zlib=%.3f | H4/4=%.3f', rec[:h_top], rec[:zlib_ratio], rec[:h4_norm]),
                                 fg: '#0f172a', cell_px: 3)
        ctx.register_svg(stage_id, seed_svg, family: 'E1_seed', title: "ECA Rule #{r} (Seed)",
                                             subtitle: "surj=#{rec[:surjective_z]} inj=#{rec[:injective_z]}")

        rand_svg = "day010a_e1_rule#{rstr}_rand.svg"
        SVG.write_spacetime_1bit(ctx.fig_path(rand_svg), rec[:rows_rand], 64,
                                 title: "ECA Rule #{r} — Random Init (W=64, T=64)",
                                 subtitle: format('rho_fin=%.3f | act=%.3f | Derrida=%.3f', rec[:density_final], rec[:activity], rec[:derrida_speed]),
                                 fg: '#1e3a8a', cell_px: 3)
        ctx.register_svg(stage_id, rand_svg, family: 'E1_rand', title: "ECA Rule #{r} (Random)",
                                             subtitle: format('H4/4=%.3f Zlib=%.3f', rec[:h4_norm], rec[:zlib_ratio]))

        csv_rows = (1..8).map do |k|
          [r, k, rec[:hk_bits][k - 1], rec[:hk_norms][k - 1], rec[:density_final], rec[:activity],
           rec[:zlib_ratio], rec[:derrida_speed], rec[:derrida_frac], rec[:n8_mean_trans],
           rec[:n8_max_cycle], rec[:n8_goe], rec[:surjective_z] ? 1 : 0, rec[:injective_z] ? 1 : 0]
        end
        ctx.write_csv(stage_id, "out/e1_rules/e1_rule#{rstr}.csv",
                      %w[rule k h_k_bits h_k_norm density_final activity zlib_ratio derrida_speed derrida_frac n8_mean_trans n8_max_cycle n8_goe is_surjective_z is_injective_z],
                      csv_rows, skip_vacuous: true)
        files_written += 3
      end
      ctx.record_stage(stage_id, "e1_rules_#{format('%03d_%03d', r_start, r_end)}", Time.now - t0, files_written)
    end

    def s25_e1_family_summary(ctx)
      t0 = Time.now
      rows = ctx.metrics[:e1_records].map do |rec|
        [rec[:rule], rec[:density_final], rec[:activity], rec[:hk_norms][0], rec[:h4_norm], rec[:hk_norms][7],
         rec[:zlib_ratio], rec[:derrida_speed], rec[:derrida_frac], rec[:n8_mean_trans], rec[:n8_max_cycle],
         rec[:n8_goe], rec[:surjective_z] ? 1 : 0, rec[:injective_z] ? 1 : 0, rec[:h_top]]
      end
      ctx.write_csv('S25', 'out/s25_e1_family_summary.csv',
                    %w[rule density_final activity h1_norm h4_norm h8_norm zlib_ratio derrida_speed derrida_frac n8_mean_trans n8_max_cycle n8_goe is_surjective_z is_injective_z h_top],
                    rows)
      ctx.record_stage('S25', 'e1_family_summary', Time.now - t0, 1)
    end

    def s26_wolfram_classification(ctx)
      t0 = Time.now
      ctx.write_csv('S26', 'out/s26_wolfram_thresholds.csv', %w[parameter threshold],
                    APRIORI_THRESHOLDS.map { |k, v| [k.to_s, v] }, skip_vacuous: true)
      class_map = {}
      cand_rows = ctx.metrics[:e1_records].map do |rec|
        cls = classify_rule_apriori(rec)
        class_map[rec[:rule]] = cls
        [rec[:rule], cls, rec[:h4_norm], rec[:activity], rec[:derrida_speed], rec[:zlib_ratio], rec[:is_linear_f2] ? 1 : 0]
      end
      ctx.metrics[:e1_class_map] = class_map
      ctx.write_csv('S26', 'out/s26_wolfram_candidates.csv',
                    %w[rule predicted_class h4_norm activity derrida_speed zlib_ratio is_linear_f2], cand_rows)
      ctx.record_stage('S26', 'wolfram_classification', Time.now - t0, 2)
    end

    def s27_canonical_check(ctx)
      t0 = Time.now
      class_map = ctx.metrics[:e1_class_map]; recs = ctx.metrics[:e1_records]
      matches = 0
      canon_rows = ECA::CANONICAL_CLASSES.map do |rule, expected|
        got = class_map[rule]
        ok = (got == expected) || (expected == 'Class 3L' && got == 'Class 3')
        matches += 1 if ok
        r = recs[rule]
        [rule, expected, got, ok ? 1 : 0, r[:h4_norm], r[:activity], r[:derrida_speed], r[:zlib_ratio], 'criterion_literature_memory']
      end
      r110 = recs[110]; got110 = class_map[110]
      canon_rows << [110, 'Class 4', got110, got110 == 'Class 4' ? 1 : 0, r110[:h4_norm], r110[:activity], r110[:derrida_speed], r110[:zlib_ratio], 'HIPOTESIS_not_criterion']

      acc = matches.to_f / ECA::CANONICAL_CLASSES.length
      ctx.metrics[:c10_matches] = matches; ctx.metrics[:c10_total] = ECA::CANONICAL_CLASSES.length
      ctx.metrics[:c10_accuracy] = acc; ctx.metrics[:c10_rule110_class] = got110
      ctx.write_csv('S27', 'out/s27_canonical_check.csv',
                    %w[rule expected_class actual_class match h4_norm activity derrida_speed zlib_ratio role], canon_rows)

      class_names = ['Class 1', 'Class 2', 'Class 3', 'Class 3L', 'Class 4']
      SVG.write_bars(ctx.fig_path('day010a_e1_class_distribution.svg'),
                     title: 'S27: A Priori Wolfram Class Distribution Across 256 ECA Rules',
                     subtitle: format('Canonical match=%d/%d (%.1f%%); Rule 110=%s [HIPOTESIS]', matches, ECA::CANONICAL_CLASSES.length, 100 * acc, got110),
                     ylabel: 'Rule count', labels: class_names,
                     vals: class_names.map { |cn| class_map.values.count(cn).to_f },
                     colors: %w[#64748b #2563eb #dc2626 #d97706 #16a34a])
      ctx.register_svg('S27', 'day010a_e1_class_distribution.svg', family: 'Analysis',
                                                                   title: 'S27 Wolfram Class Distribution', subtitle: "Canonical #{matches}/#{ECA::CANONICAL_CLASSES.length} | R110=#{got110}")
      ctx.record_stage('S27', 'canonical_check', Time.now - t0, 2)
    end

    def s28_density_phase_map(ctx)
      t0 = Time.now
      probe_rules = [0, 4, 30, 54, 90, 108, 110, 150, 184, 232]
      rhos = [0.1, 0.2, 0.3, 0.4, 0.5, 0.6, 0.7, 0.8, 0.9]
      w = 128; steps = 80; n_rep = ctx.small? ? 4 : 10
      rows = []
      matrix = probe_rules.map do |r|
        rhos.each_with_index.map do |rho, ri|
          rng = RNG.for_stage(28, r * 20 + ri)
          finals = Array.new(n_rep) { Stats.popcount(ECA.simulate_bitset(r, RNG.random_bits(w, rho, rng), w, steps).last).to_f / w }
          m_fin = Stats.mean(finals)
          rows << [r, rho, m_fin, Stats.se_iid(finals)]
          m_fin
        end
      end
      ctx.write_csv('S28', 'out/s28_density_phase_map.csv', %w[rule rho_init rho_final_mean rho_final_se], rows)
      SVG.write_heatmap(ctx.fig_path('day010a_e1_density_phase.svg'), matrix,
                        row_labels: probe_rules.map { |r| "R#{r}" }, col_labels: rhos.map { |x| format('%.1f', x) },
                        title: 'S28: E1 Final Density Phase Map Across Initial Densities rho_0',
                        subtitle: '10 canonical ECA rules x 9 initial densities (W=128, T=80)',
                        xlabel: 'Initial density rho_0', ylabel: 'ECA Rule')
      ctx.register_svg('S28', 'day010a_e1_density_phase.svg', family: 'Analysis',
                                                               title: 'S28 E1 Density Phase Map', subtitle: 'Final vs initial density for 10 canonical rules')
      ctx.record_stage('S28', 'density_phase_map', Time.now - t0, 2)
    end
  end
end
