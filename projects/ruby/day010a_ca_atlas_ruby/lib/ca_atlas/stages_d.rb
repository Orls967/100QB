# frozen_string_literal: true

require_relative 'rng'
require_relative 'eca'
require_relative 'stats'
require_relative 'svg'

module CAAtlas
  # Group D (S41-S52): Damage Spreading (Derrida), Lattice Lyapunov Fronts,
  # Block Entropy Decay, Compression vs Time, Ring Scaling, and Indicator Correlations.
  module StagesD
    COLORS = %w[#dc2626 #ea580c #d97706 #2563eb #16a34a #9333ea #0891b2 #64748b].freeze

    module_function

    def run(ctx)
      s41_derrida_256(ctx)
      s42_damage_controls(ctx)
      s43_lyapunov_fronts(ctx)
      s44_derrida_plot(ctx)
      s45_block_entropy_decay(ctx)
      s46_zlib_vs_time(ctx)
      s47_transient_scaling(ctx)
      s48_spatial_corr(ctx)
      s49_cycle_histograms(ctx)
      s50_indicator_corr(ctx)
      s51_rho0_sensitivity(ctx)
      s52_complexity_summary(ctx)
    end

    def s41_derrida_256(ctx)
      t0 = Time.now
      w = ctx.small? ? 128 : 256; steps = ctx.small? ? 32 : 64; n_rep = ctx.small? ? 6 : 16
      res = RNG.parallel_map((0..255).to_a, workers: ctx.workers) do |r, _|
        d = ECA.measure_damage_spreading(r, width: w, steps: steps, n_rep: n_rep, rng: RNG.for_stage(41, r))
        [r, d[:spread_speed_mean], d[:spread_speed_se], d[:excess_damage_mean], d[:excess_damage_se], d[:damage_frac_mean], d[:damage_frac_se]]
      end
      ctx.metrics[:s41_derrida_rows] = res
      ctx.write_csv('S41', 'out/s41_derrida_256.csv',
                    %w[rule spread_speed_mean spread_speed_se excess_damage_mean excess_damage_se damage_frac_mean damage_frac_se], res)
      ctx.record_stage('S41', 'derrida_256', Time.now - t0, 1)
    end

    def s42_damage_controls(ctx)
      t0 = Time.now
      d_rows = ctx.metrics[:s41_derrida_rows]
      pos_rules = [30, 45, 90, 150]; neg_rules = [0, 8, 204, 255]
      pos_s = []; neg_s = []; pos_e = []; neg_e = []
      rows = (pos_rules + neg_rules).map do |r|
        rec = d_rows[r]
        is_pos = pos_rules.include?(r)
        is_pos ? (pos_s << rec[1]; pos_e << rec[3]) : (neg_s << rec[1]; neg_e << rec[3])
        [r, is_pos ? 'spreading' : 'negative_control', rec[1], rec[2], rec[3], rec[4], rec[5]]
      end
      ctx.metrics[:c9_min_pos_speed] = pos_s.min; ctx.metrics[:c9_max_neg_speed] = neg_s.max
      ctx.metrics[:c9_min_pos_excess] = pos_e.min; ctx.metrics[:c9_max_neg_excess] = neg_e.max
      ctx.metrics[:c9_gap] = pos_s.min - neg_s.max
      ctx.write_csv('S42', 'out/s42_damage_controls.csv',
                    %w[rule group spread_speed_mean spread_speed_se excess_damage_mean excess_damage_se damage_frac_mean], rows)
      SVG.write_bars(ctx.fig_path('day010a_s42_damage_controls.svg'),
                     title: 'S42: Derrida Damage Spread Speed — Spreading Rules vs Negative Controls',
                     subtitle: format('Positive min=%.3f vs Control max=%.3f', pos_s.min, neg_s.max),
                     ylabel: 'Damage front speed (cells/step)', labels: rows.map { |r| "R#{r[0]}" },
                     vals: rows.map { |r| r[2] }, errs: rows.map { |r| r[3] },
                     colors: rows.map { |r| r[1] == 'spreading' ? '#dc2626' : '#64748b' })
      ctx.register_svg('S42', 'day010a_s42_damage_controls.svg', family: 'Analysis', title: 'S42 Damage Spread Controls', subtitle: format('Gap=%.3f', ctx.metrics[:c9_gap]))
      ctx.record_stage('S42', 'damage_controls', Time.now - t0, 2)
    end

    def s43_lyapunov_fronts(ctx)
      t0 = Time.now
      rules = [30, 45, 54, 90, 110, 150, 184, 204]
      w = 256; mask = (1 << w) - 1; center = 128; times = [8, 16, 24, 32, 48, 64]; n_rep = ctx.small? ? 6 : 16
      rows = []
      series = rules.each_with_index.map do |r, ri|
        lb = Hash.new { |h, k| h[k] = [] }; rb = Hash.new { |h, k| h[k] = [] }
        n_rep.times do |rep|
          x = RNG.random_bits(w, 0.5, RNG.for_stage(43, r * 30 + rep)); xp = x ^ (1 << center)
          (1..64).each do |t|
            x = ECA.step_bitset_min(r, x, w, mask); xp = ECA.step_bitset_min(r, xp, w, mask)
            next unless times.include?(t)

            delta = x ^ xp
            if delta.zero?
              lb[t] << 0.0; rb[t] << 0.0
            else
              min_dx = w; max_dx = -w; v = delta; idx = 0
              while v.positive?
                if (v & 1) == 1
                  dx = ((idx - center + 128) % w) - 128
                  min_dx = dx if dx < min_dx; max_dx = dx if dx > max_dx
                end
                v >>= 1; idx += 1
              end
              lb[t] << (-min_dx.to_f / t); rb[t] << (max_dx.to_f / t)
            end
          end
        end
        ys = times.map { |t| ml = Stats.mean(lb[t]); mr = Stats.mean(rb[t]); rows << [r, t, ml, mr, 0.5 * (ml + mr)]; 0.5 * (ml + mr) }
        { label: "Rule #{r}", color: COLORS[ri], x: times, y: ys }
      end
      ctx.write_csv('S43', 'out/s43_lyapunov_fronts.csv', %w[rule t lambda_left lambda_right lambda_mean], rows)
      SVG.write_xy(ctx.fig_path('day010a_s43_lyapunov_fronts.svg'),
                   title: 'S43: Rough Lattice Lyapunov Front Speeds vs Time t', subtitle: 'Left/right cone velocity across 8 rules',
                   xlabel: 'Steps t', ylabel: 'Front speed lambda', series: series)
      ctx.register_svg('S43', 'day010a_s43_lyapunov_fronts.svg', family: 'Analysis', title: 'S43 Lattice Lyapunov Fronts', subtitle: '8 rules cone velocity')
      ctx.record_stage('S43', 'lyapunov_fronts', Time.now - t0, 2)
    end

    def s44_derrida_plot(ctx)
      t0 = Time.now
      rules = [0, 4, 30, 90, 108, 110, 184]; rhos_d = [0.02, 0.05, 0.10, 0.20, 0.30, 0.40, 0.50]
      w = 256; mask = (1 << w) - 1; n_rep = ctx.small? ? 10 : 30; rows = []
      series = rules.each_with_index.map do |r, ri|
        ys = []; yerrs = []
        rhos_d.each_with_index do |rd, di|
          rng = RNG.for_stage(44, r * 20 + di); kf = [1, (rd * w).round].max
          vals = Array.new(n_rep) do
            x = RNG.random_bits(w, 0.5, rng); xp = x ^ RNG.random_fixed_weight_bits(w, kf, rng)
            Stats.popcount(ECA.step_bitset_min(r, x, w, mask) ^ ECA.step_bitset_min(r, xp, w, mask)).to_f / w
          end
          m = Stats.mean(vals); se = Stats.se_iid(vals)
          ys << m; yerrs << se; rows << [r, kf.to_f / w, m, se]
        end
        { label: "Rule #{r}", color: COLORS[ri], x: rhos_d, y: ys, yerr: yerrs }
      end
      ctx.write_csv('S44', 'out/s44_derrida_plot.csv', %w[rule h_init h_next_mean h_next_se], rows)
      SVG.write_xy(ctx.fig_path('day010a_s44_derrida_plot.svg'),
                   title: 'S44: Derrida Plot (1-Step Hamming Amplification)', subtitle: 'H(1) vs H(0) on W=256',
                   xlabel: 'Initial H(0)', ylabel: '1-step H(1)', series: series)
      ctx.register_svg('S44', 'day010a_s44_derrida_plot.svg', family: 'Analysis', title: 'S44 Derrida Plot', subtitle: '1-step Hamming amplification')
      ctx.record_stage('S44', 'derrida_plot', Time.now - t0, 2)
    end

    def s45_block_entropy_decay(ctx)
      t0 = Time.now
      recs = ctx.metrics[:e1_records]; rules = [4, 30, 54, 90, 108, 110, 150, 184]; ks = (1..8).to_a; rows = []
      series = rules.each_with_index.map do |r, ri|
        rec = recs[r]
        ks.each { |k| rows << [r, k, rec[:hk_bits][k - 1], rec[:hk_norms][k - 1]] }
        { label: "Rule #{r}", color: COLORS[ri], x: ks, y: rec[:hk_norms] }
      end
      ctx.write_csv('S45', 'out/s45_block_entropy_decay.csv', %w[rule k h_k_bits h_k_per_cell], rows)
      SVG.write_xy(ctx.fig_path('day010a_s45_block_entropy.svg'),
                   title: 'S45: Normalized Block Entropy H_k / k vs k=1..8', subtitle: 'Chaotic vs periodic block entropy decay',
                   xlabel: 'Block length k', ylabel: 'H_k / k (bits/cell)', series: series)
      ctx.register_svg('S45', 'day010a_s45_block_entropy.svg', family: 'Analysis', title: 'S45 Block Entropy Decay', subtitle: 'H_k/k across k=1..8')
      ctx.record_stage('S45', 'block_entropy_decay', Time.now - t0, 2)
    end

    def s46_zlib_vs_time(ctx)
      t0 = Time.now
      rules = [4, 30, 54, 90, 108, 110, 184]; ts = [16, 32, 64, 128, 256]; w = 128; rows = []
      series = rules.each_with_index.map do |r, ri|
        sp = ECA.simulate_bitset(r, RNG.random_bits(w, 0.5, RNG.for_stage(46, r)), w, 256)
        ys = ts.map do |tl|
          rep = Stats.compress_spacetime_zlib(sp[0...tl], w)
          rows << [r, tl, rep[:raw_bytes], rep[:comp_bytes], rep[:ratio], rep[:exact_roundtrip] ? 1 : 0]
          rep[:ratio]
        end
        { label: "Rule #{r}", color: COLORS[ri], x: ts, y: ys }
      end
      ctx.write_csv('S46', 'out/s46_zlib_vs_time.csv', %w[rule t_horizon raw_bytes comp_bytes zlib_ratio exact_roundtrip], rows)
      SVG.write_xy(ctx.fig_path('day010a_s46_zlib_vs_time.svg'),
                   title: 'S46: Spacetime Zlib Compression Ratio vs Time Horizon T', subtitle: 'W=128, T=16..256 across 7 rules',
                   xlabel: 'Time steps T', ylabel: 'Zlib ratio (comp / raw)', series: series)
      ctx.register_svg('S46', 'day010a_s46_zlib_vs_time.svg', family: 'Analysis', title: 'S46 Zlib Ratio vs Time', subtitle: 'T=16..256')
      ctx.record_stage('S46', 'zlib_vs_time', Time.now - t0, 2)
    end

    def s47_transient_scaling(ctx)
      t0 = Time.now
      cs = ctx.metrics[:cycle_structs]; rules = [4, 30, 54, 90, 108, 110, 150, 184]; ns = cs[0].keys.sort; rows = []
      series = rules.each_with_index.map do |r, ri|
        ys = ns.map do |n|
          st = cs[r][n]
          rows << [r, n, st[:max_cycle], st[:max_transient], st[:mean_transient], st[:n_components]]
          st[:max_cycle].to_f
        end
        { label: "Rule #{r}", color: COLORS[ri], x: ns, y: ys }
      end
      ctx.write_csv('S47', 'out/s47_transient_scaling.csv', %w[rule n max_cycle max_transient mean_transient n_components], rows)
      SVG.write_xy(ctx.fig_path('day010a_s47_transient_scaling.svg'),
                   title: "S47: Maximum Ring Cycle Length vs Width N=4..#{ns.max}", subtitle: 'Exact functional-graph cycle length',
                   xlabel: 'Ring width N', ylabel: 'Max cycle length', series: series, log_y: true)
      ctx.register_svg('S47', 'day010a_s47_transient_scaling.svg', family: 'Analysis', title: 'S47 Ring Cycle Scaling', subtitle: "N=4..#{ns.max}")
      ctx.record_stage('S47', 'transient_scaling', Time.now - t0, 2)
    end

    def s48_spatial_corr(ctx)
      t0 = Time.now; w = 256; rows = []
      [4, 30, 54, 90, 108, 110, 184].each do |r|
        bits = ECA.bitset_to_array(ECA.simulate_bitset(r, RNG.random_bits(w, 0.5, RNG.for_stage(48, r)), w, 128).last, w)
        m = Stats.mean(bits); v = bits.sum(0.0) { |b| (b - m) * (b - m) } / w
        (1..8).each do |lag|
          cov = (0...w).sum(0.0) { |i| (bits[i] - m) * (bits[(i + lag) % w] - m) }
          rows << [r, lag, m, v > 1e-12 ? (cov / (w * v)) : 0.0]
        end
      end
      ctx.write_csv('S48', 'out/s48_spatial_corr.csv', %w[rule lag final_density spatial_corr], rows)
      ctx.record_stage('S48', 'spatial_corr', Time.now - t0, 1)
    end

    def s49_cycle_histograms(ctx)
      t0 = Time.now; cs = ctx.metrics[:cycle_structs]; n_ref = cs[0].key?(12) ? 12 : cs[0].keys.max
      rows = (0..255).map { |r| st = cs[r][n_ref]; [r, n_ref, st[:n_components], st[:n_fixed], st[:max_cycle], st[:max_transient], st[:n_goe].to_f / st[:n_states]] }
      ctx.write_csv('S49', 'out/s49_cycle_histograms.csv', %w[rule n_ref n_components n_fixed max_cycle max_transient goe_frac], rows)
      ctx.record_stage('S49', 'cycle_histograms', Time.now - t0, 1)
    end

    def s50_indicator_corr(ctx)
      t0 = Time.now; recs = ctx.metrics[:e1_records]
      h4s = recs.map { |r| r[:h4_norm] }; zlbs = recs.map { |r| r[:zlib_ratio] }
      spds = recs.map { |r| r[:derrida_speed] }; acts = recs.map { |r| r[:activity] }; htops = recs.map { |r| r[:h_top] }
      pairs = [['h4_norm', 'zlib_ratio', h4s, zlbs], ['h4_norm', 'derrida_speed', h4s, spds],
               ['zlib_ratio', 'derrida_speed', zlbs, spds], ['zlib_ratio', 'activity', zlbs, acts], ['h4_norm', 'h_top', h4s, htops]]
      rows = pairs.map { |a, b, xs, ys| [a, b, Stats.pearson_corr(xs, ys), Stats.spearman_corr(xs, ys)] }
      ctx.write_csv('S50', 'out/s50_indicator_corr.csv', %w[metric_x metric_y pearson_r spearman_rho], rows)
      SVG.write_xy(ctx.fig_path('day010a_s50_complexity_scatter.svg'),
                   title: 'S50: Zlib Ratio vs Derrida Spread Speed (256 ECA Rules)',
                   subtitle: format('Spearman rho=%.3f, Pearson r=%.3f', rows[2][3], rows[2][2]),
                   xlabel: 'Derrida spread speed', ylabel: 'Zlib spacetime ratio',
                   series: [{ label: '256 ECA rules', color: '#2563eb', x: spds, y: zlbs, line: false }])
      ctx.register_svg('S50', 'day010a_s50_complexity_scatter.svg', family: 'Analysis', title: 'S50 Complexity Scatter', subtitle: 'Zlib vs Derrida across 256 rules')
      ctx.record_stage('S50', 'indicator_corr', Time.now - t0, 2)
    end

    def s51_rho0_sensitivity(ctx)
      t0 = Time.now; w = 128; rows = []
      [30, 54, 108, 110, 184, 232].each do |r|
        [0.2, 0.5, 0.8].each_with_index do |rho, ri|
          rng = RNG.for_stage(51, r * 10 + ri)
          finals = Array.new(8) { Stats.popcount(ECA.simulate_bitset(r, RNG.random_bits(w, rho, rng), w, 80).last).to_f / w }
          rows << [r, rho, Stats.mean(finals), Stats.se_iid(finals)]
        end
      end
      ctx.write_csv('S51', 'out/s51_rho0_sensitivity.csv', %w[rule rho_init rho_final_mean rho_final_se], rows)
      ctx.record_stage('S51', 'rho0_sensitivity', Time.now - t0, 1)
    end

    def s52_complexity_summary(ctx)
      t0 = Time.now; d_rows = ctx.metrics[:s41_derrida_rows]
      rows = [
        ['mean_derrida_speed_256', Stats.mean(d_rows.map { |r| r[1] })],
        ['max_derrida_speed_256', d_rows.map { |r| r[1] }.max],
        ['c9_min_pos_speed', ctx.metrics[:c9_min_pos_speed]],
        ['c9_max_neg_speed', ctx.metrics[:c9_max_neg_speed]],
        ['c9_spread_gap', ctx.metrics[:c9_gap]]
      ]
      ctx.write_csv('S52', 'out/s52_complexity_summary.csv', %w[metric value], rows)
      ctx.record_stage('S52', 'complexity_summary', Time.now - t0, 1)
    end
  end
end
