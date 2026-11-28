# frozen_string_literal: true

require_relative 'rng'
require_relative 'families'
require_relative 'life'
require_relative 'stats'
require_relative 'svg'

module CAAtlas
  # Group E (S53-S68): E2 (64 rules), E3 (2187 rules + 400 SVGs), E4 (3300 lambda rules),
  # and E5 (Conway patterns/Methuselahs + 126 selected + 85 random B/S + phase map).
  module StagesE
    E3_HIST_MIN_BINS = 5
    E3_HIST_MIN_ENTROPY = 1.50

    module_function

    def run(ctx)
      s53_e2_metrics(ctx); s54_e2_svgs(ctx)
      s55_e3_all_2187(ctx); s56_e3_histogram(ctx); s57_to_s60_e3_svgs(ctx)
      s61_e4_lambda_3300(ctx); s62_e4_lambda_curve(ctx)
      s63_life_exact_patterns(ctx); s64_life_methuselahs(ctx)
      s65_e5_selected_bs(ctx); s66_e5_random_bs(ctx); s67_e5_phase_map(ctx); s68_families_summary(ctx)
    end

    def s53_e2_metrics(ctx)
      t0 = Time.now; w = 64; steps = 64; n_rep = ctx.small? ? 2 : 6
      recs = RNG.parallel_map((0..63).to_a, workers: ctx.workers) do |code, _|
        d_s = 0.0; a_s = 0.0; h_s = 0.0; z_s = 0.0
        n_rep.times do |rep|
          rows = Families.simulate_e2(code, RNG.random_bits(w, 0.5, RNG.for_stage(53, code * 10 + rep)), w, steps)
          d_s += Stats.popcount(rows.last).to_f / w
          a_s += (32...steps).sum { |t| Stats.popcount(rows[t] ^ rows[t - 1]).to_f / w } / 32.0
          h_s += Stats.block_entropy_bits(rows.last, w, 4) / 4.0
          z_s += Stats.compress_spacetime_zlib(rows, w)[:ratio]
        end
        svg_rows = Families.simulate_e2(code, RNG.random_bits(w, 0.5, RNG.for_stage(530, code)), w, steps)
        { code: code, bits: format('%06b', code), density: d_s / n_rep, activity: a_s / n_rep,
          h4_norm: h_s / n_rep, zlib_ratio: z_s / n_rep, svg_rows: svg_rows }
      end
      ctx.metrics[:e2_records] = recs
      ctx.write_csv('S53', 'out/s53_e2_summary.csv', %w[code rule_bits density_final activity h4_norm zlib_ratio],
                    recs.map { |r| [r[:code], r[:bits], r[:density], r[:activity], r[:h4_norm], r[:zlib_ratio]] })
      ctx.record_stage('S53', 'e2_metrics_64', Time.now - t0, 1)
    end

    def s54_e2_svgs(ctx)
      t0 = Time.now; recs = ctx.metrics[:e2_records]; class_rows = []
      recs.each do |rec|
        c = rec[:code]; fname = format('day010a_e2_code%02d.svg', c)
        SVG.write_spacetime_1bit(ctx.fig_path(fname), rec[:svg_rows], 64,
                                 title: "E2 Range-2 Totalistic Code #{c} (#{rec[:bits]})",
                                 subtitle: format('rho=%.3f | H4/4=%.3f | Zlib=%.3f', rec[:density], rec[:h4_norm], rec[:zlib_ratio]),
                                 fg: '#0f766e', cell_px: 3)
        ctx.register_svg('S54', fname, family: 'E2', title: "E2 Code #{c}", subtitle: format('bits=%s Zlib=%.3f', rec[:bits], rec[:zlib_ratio]))
        cls = if rec[:h4_norm] < 0.08 && rec[:activity] < 0.01 then 'uniform'
              elsif rec[:zlib_ratio] >= 0.35 && rec[:h4_norm] >= 0.70 then 'chaotic'
              else 'periodic_or_complex'
              end
        class_rows << [c, rec[:bits], cls, rec[:h4_norm], rec[:zlib_ratio]]
      end
      ctx.write_csv('S54', 'out/s54_e2_classes.csv', %w[code rule_bits e2_class h4_norm zlib_ratio], class_rows)
      ctx.record_stage('S54', 'e2_svgs_64', Time.now - t0, recs.length + 1)
    end

    def s55_e3_all_2187(ctx)
      t0 = Time.now; w = ctx.small? ? 32 : 48; steps = ctx.small? ? 32 : 48
      recs = RNG.parallel_map((0..2186).to_a, workers: ctx.workers) do |code, _|
        rng = RNG.for_stage(55, code)
        rows = Families.simulate_e3(code, Array.new(w) { rng.rand(3) }, steps)
        last_row = rows.last; half_t = steps / 2
        act = (half_t...steps).sum do |t|
          ra = rows[t]; rb = rows[t - 1]
          (0...w).count { |i| ra[i] != rb[i] }.to_f / w
        end / (steps - half_t)
        h2_norm = Stats.array_block_entropy(last_row, 2, alphabet_size: 3) / (2.0 * Math.log2(3.0))
        zlb = Stats.compress_bytes_zlib(rows.map { |r| r.pack('C*') }.join)[:ratio]
        { code: code, p0: last_row.count(0).to_f / w, p1: last_row.count(1).to_f / w, p2: last_row.count(2).to_f / w,
          activity: act, h2_norm: h2_norm, zlib_ratio: zlb, comp_score: 0.5 * h2_norm + 0.5 * zlb }
      end
      ctx.metrics[:e3_records] = recs; ctx.metrics[:e3_w] = w; ctx.metrics[:e3_steps] = steps
      ctx.metrics[:e3_total_rules] = recs.length
      ctx.write_csv('S55', 'out/large_s55_e3_all2187.csv', %w[code p0 p1 p2 activity h2_norm zlib_ratio comp_score],
                    recs.map { |r| [r[:code], r[:p0], r[:p1], r[:p2], r[:activity], r[:h2_norm], r[:zlib_ratio], r[:comp_score]] },
                    deterministic: true, skip_vacuous: true)
      ctx.write_csv('S55', 'out/s55_e3_summary_stats.csv', %w[metric value], [
        ['total_rules', 2187.0], ['mean_h2_norm', Stats.mean(recs.map { |r| r[:h2_norm] })],
        ['mean_zlib_ratio', Stats.mean(recs.map { |r| r[:zlib_ratio] })],
        ['mean_comp_score', Stats.mean(recs.map { |r| r[:comp_score] })],
        ['mean_activity', Stats.mean(recs.map { |r| r[:activity] })]
      ])
      ctx.record_stage('S55', 'e3_all_2187', Time.now - t0, 2)
    end

    def s56_e3_histogram(ctx)
      t0 = Time.now; recs = ctx.metrics[:e3_records]; n_bins = 16; counts = Array.new(n_bins, 0)
      recs.each { |r| b = [[(r[:comp_score] * n_bins).floor, 0].max, n_bins - 1].min; counts[b] += 1 }
      non_empty = counts.count(&:positive?); h_hist = Stats.shannon_entropy(counts)
      ctx.metrics[:c15_total_rules] = recs.length; ctx.metrics[:c15_non_empty_bins] = non_empty; ctx.metrics[:c15_hist_entropy] = h_hist
      ctx.write_csv('S56', 'out/s56_e3_histogram.csv', %w[bin lo hi count frac],
                    counts.each_with_index.map { |cnt, i| [i, i.to_f / n_bins, (i + 1).to_f / n_bins, cnt, cnt.to_f / recs.length] })
      SVG.write_bars(ctx.fig_path('day010a_e3_histogram.svg'),
                     title: 'E3: Complexity Score Histogram Across All 2,187 3-Color Rules',
                     subtitle: format('Bins=%d/16 (min=%d), H_hist=%.3f bits (min=%.2f)', non_empty, E3_HIST_MIN_BINS, h_hist, E3_HIST_MIN_ENTROPY),
                     ylabel: 'Rule count', labels: (0...n_bins).map { |i| format('%.2f', (i + 0.5) / n_bins) },
                     vals: counts.map(&:to_f), colors: Array.new(n_bins, '#2563eb'))
      ctx.register_svg('S56', 'day010a_e3_histogram.svg', family: 'Analysis', title: 'E3 Complexity Histogram',
                                                           subtitle: "2187 rules | bins=#{non_empty}, H=#{format('%.2f', h_hist)}")
      ctx.record_stage('S56', 'e3_histogram', Time.now - t0, 2)
    end

    def s57_to_s60_e3_svgs(ctx)
      recs = ctx.metrics[:e3_records]; w = ctx.metrics[:e3_w]; steps = ctx.metrics[:e3_steps]
      sorted = recs.sort_by { |r| [-r[:comp_score], r[:code]] }
      top100 = sorted.first(100); rem = sorted[100..].reverse
      strata = Array.new(10) { [] }
      rem.each_with_index { |r, idx| strata[(idx * 10) / rem.length] << r }
      rng_s = RNG.for_stage(57, 0); strat_300 = []
      strata.each do |st|
        pool = st.dup
        30.times do |i|
          break if i >= pool.length

          j = i + rng_s.rand(pool.length - i); pool[i], pool[j] = pool[j], pool[i]
          strat_300 << pool[i]
        end
      end

      batches = [['S57', 'e3_top100', 'out/s57_e3_top100.csv', top100, 'top'],
                 ['S58', 'e3_strat1', 'out/s58_e3_strat1.csv', strat_300[0...100], 'strat1'],
                 ['S59', 'e3_strat2', 'out/s59_e3_strat2.csv', strat_300[100...200], 'strat2'],
                 ['S60', 'e3_strat3', 'out/s60_e3_strat3.csv', strat_300[200...300], 'strat3']]
      total_svgs = 0
      batches.each do |sid, sname, csv_rel, list, tag|
        t0 = Time.now
        csv_rows = list.map do |r|
          code = r[:code]; rng = RNG.for_stage(55, code)
          grid = Families.simulate_e3(code, Array.new(w) { rng.rand(3) }, steps)
          fname = format('day010a_e3_%s_%04d.svg', tag, code)
          SVG.write_grid_multicolor(ctx.fig_path(fname), grid, w, steps,
                                    title: "E3 3-Color Code #{code} (#{tag})",
                                    subtitle: format('H2=%.3f | Zlib=%.3f | act=%.3f', r[:h2_norm], r[:zlib_ratio], r[:activity]),
                                    palette: SVG::PALETTE_3, cell_px: 4)
          ctx.register_svg(sid, fname, family: 'E3', title: "E3 Code #{code}", subtitle: format('%s | score=%.3f', tag, r[:comp_score]))
          total_svgs += 1
          [code, tag, r[:h2_norm], r[:zlib_ratio], r[:comp_score], r[:activity]]
        end
        ctx.write_csv(sid, csv_rel, %w[code subset h2_norm zlib_ratio comp_score activity], csv_rows)
        ctx.record_stage(sid, sname, Time.now - t0, list.length + 1)
      end
      ctx.metrics[:e3_svg_count] = total_svgs
    end

    def s61_e4_lambda_3300(ctx)
      t0 = Time.now; per_k = ctx.small? ? 20 : 100; ks = (0..32).to_a; w = 64; steps = 64
      res = RNG.parallel_map(ks, workers: ctx.workers) do |k_ones, _|
        lam = k_ones / 32.0
        Array.new(per_k) do |rep|
          rng = RNG.for_stage(61, k_ones * 200 + rep)
          table = Families.sample_range2_rule_for_k(k_ones, rng)
          rows = Families.simulate_e4(table, RNG.random_bits(w, 0.5, rng), w, steps)
          act = (32...steps).sum { |t| Stats.popcount(rows[t] ^ rows[t - 1]).to_f / w } / 32.0
          [k_ones, lam, format('%08x', table), Stats.popcount(rows.last).to_f / w, act,
           Stats.block_entropy_bits(rows.last, w, 4) / 4.0, Stats.compress_spacetime_zlib(rows, w)[:ratio]]
        end
      end
      all_rows = res.flatten(1)
      ctx.metrics[:e4_all_rows] = all_rows; ctx.metrics[:e4_total_rules] = all_rows.length
      ctx.write_csv('S61', 'out/large_s61_e4_3300.csv', %w[k_ones lambda table_hex density activity h4_norm zlib_ratio],
                    all_rows, deterministic: true, skip_vacuous: true)
      bin_rows = ks.map do |k|
        sub = res[k]; zlbs = sub.map { |r| r[6] }; h4s = sub.map { |r| r[5] }
        [k, k / 32.0, sub.length, Stats.mean(zlbs), Stats.se_iid(zlbs), Stats.mean(h4s), Stats.se_iid(h4s),
         Stats.mean(sub.map { |r| r[4] }), Stats.mean(sub.map { |r| r[3] })]
      end
      ctx.metrics[:e4_bin_rows] = bin_rows
      ctx.write_csv('S61', 'out/s61_e4_lambda_bins.csv',
                    %w[k_ones lambda n_rules zlib_mean zlib_se h4_mean h4_se activity_mean density_mean], bin_rows)
      ctx.record_stage('S61', 'e4_lambda_3300', Time.now - t0, 2)
    end

    def s62_e4_lambda_curve(ctx)
      t0 = Time.now; all_rows = ctx.metrics[:e4_all_rows]; bin_rows = ctx.metrics[:e4_bin_rows]
      half = all_rows.select { |r| r[1] <= 0.5 + 1e-12 }
      spearman = Stats.spearman_corr(half.map { |r| r[1] }, half.map { |r| r[6] })
      low_z = all_rows.select { |r| r[0].between?(1, 4) }.map { |r| r[6] }
      mid_z = all_rows.select { |r| r[0].between?(10, 16) }.map { |r| r[6] }
      z_diff = (Stats.mean(mid_z) - Stats.mean(low_z)) / Math.sqrt(Stats.se_iid(mid_z)**2 + Stats.se_iid(low_z)**2)
      lam0 = all_rows.select { |r| r[0].zero? }
      lam0_dens = Stats.mean(lam0.map { |r| r[3] }); lam0_act = Stats.mean(lam0.map { |r| r[4] })
      ctx.metrics[:c11_spearman] = spearman; ctx.metrics[:c11_diff_z] = z_diff
      ctx.metrics[:c11_lam0_dens] = lam0_dens; ctx.metrics[:c11_lam0_act] = lam0_act

      ctx.write_csv('S62', 'out/s62_e4_lambda_test.csv', %w[test_name measured threshold pass], [
        ['spearman_lambda_0_05_vs_zlib', spearman, 0.30, spearman >= 0.30 ? 1 : 0],
        ['mid_minus_low_lambda_z', z_diff, 3.0, z_diff >= 3.0 ? 1 : 0],
        ['ctrl_lambda0_final_density', lam0_dens, 0.0, lam0_dens <= 1e-12 ? 1 : 0],
        ['ctrl_lambda0_activity', lam0_act, 0.0, lam0_act <= 1e-12 ? 1 : 0]
      ])
      SVG.write_xy(ctx.fig_path('day010a_e4_lambda_curve.svg'),
                   title: "E4: Complexity Curve vs Langton lambda (#{all_rows.length} Range-2 Rules)",
                   subtitle: format('Spearman(0..0.5)=%.3f, mid-low=%.1f SE, lambda=0 uniform', spearman, z_diff),
                   xlabel: 'Langton lambda = k / 32', ylabel: 'Metric value',
                   series: [
                     { label: 'Zlib ratio (+-SE)', color: '#dc2626', x: bin_rows.map { |r| r[1] }, y: bin_rows.map { |r| r[3] }, yerr: bin_rows.map { |r| r[4] } },
                     { label: 'Entropy H4/4 (+-SE)', color: '#2563eb', x: bin_rows.map { |r| r[1] }, y: bin_rows.map { |r| r[5] }, yerr: bin_rows.map { |r| r[6] } }
                   ])
      ctx.register_svg('S62', 'day010a_e4_lambda_curve.svg', family: 'E4', title: 'E4 Langton Lambda Curve',
                                                             subtitle: format('%d rules | Spearman=%.3f', all_rows.length, spearman))
      ctx.record_stage('S62', 'e4_lambda_curve', Time.now - t0, 2)
    end

    def s63_life_exact_patterns(ctx)
      t0 = Time.now; rng = RNG.for_stage(63, 0); b_l, s_l = Life.parse_bs('B3/S23')
      mism = (0...40).count do
        ga = Array.new(16) { Array.new(16) { rng.rand(2) } }
        Life.grid2d_to_bitset(Life.step_bs_array(ga, b_l, s_l)) != Life.step_conway_bitsliced(Life.grid2d_to_bitset(ga), 16)
      end
      bl0 = Life.place_coords(16, 16, Life::BLINKER, ox: 6, oy: 7); bl1 = Life.step_conway_bitsliced(bl0, 16)
      blinker_ok = (bl1 != bl0) && (Life.step_conway_bitsliced(bl1, 16) == bl0)
      bk0 = Life.place_coords(16, 16, Life::BLOCK, ox: 7, oy: 7)
      block_ok = (Life.step_conway_bitsliced(bk0, 16) == bk0)
      gl = Life.place_coords(24, 24, Life::GLIDER, ox: 4, oy: 4); 4.times { gl = Life.step_conway_bitsliced(gl, 24) }
      glider_ok = (gl == Life.place_coords(24, 24, Life::GLIDER, ox: 5, oy: 5))

      ctx.metrics[:c12_parity_mism] = mism; ctx.metrics[:c12_blinker_ok] = blinker_ok
      ctx.metrics[:c12_block_ok] = block_ok; ctx.metrics[:c12_glider_ok] = glider_ok
      ctx.write_csv('S63', 'out/s63_life_patterns.csv', %w[pattern exact_ok period], [
        ['bitsliced_vs_array_40', mism.zero? ? 1 : 0, mism], ['blinker_period_2', blinker_ok ? 1 : 0, 2],
        ['block_still_life', block_ok ? 1 : 0, 1], ['glider_shift_1_1_per4', glider_ok ? 1 : 0, 4]
      ])

      mat = Array.new(24) { Array.new(24, 0) }
      cur = Life.place_coords(24, 24, Life::GLIDER, ox: 2, oy: 2)
      5.times do |pi|
        Life.bitset_to_grid2d(cur, 24).each_with_index { |row, y| row.each_with_index { |v, x| mat[y][x] = pi + 1 if v == 1 } }
        4.times { cur = Life.step_conway_bitsliced(cur, 24) } if pi < 4
      end
      SVG.write_grid_multicolor(ctx.fig_path('day010a_e5_life_glider.svg'), mat, 24, 24,
                                title: 'S63: Conway Life Glider Trajectory (t=0,4,8,12,16)',
                                subtitle: 'Exact translation (+1, +1) per 4 generations', palette: SVG::PALETTE_ANTS, cell_px: 10)
      ctx.register_svg('S63', 'day010a_e5_life_glider.svg', family: 'E5', title: 'S63 Life Glider Trail', subtitle: '(+1,+1) per 4 gens')
      ctx.record_stage('S63', 'life_exact_patterns', Time.now - t0, 2)
    end

    def s64_life_methuselahs(ctx)
      t0 = Time.now
      rp_w = ctx.small? ? 768 : 1024; rp_steps = ctx.small? ? 1250 : 1300
      rp = Life.evolve_methuselah(Life::R_PENTOMINO, width: rp_w, height: rp_w, max_steps: rp_steps)
      ac_w = ctx.small? ? 768 : 2816; ac_steps = ctx.small? ? 600 : 5400
      ac = Life.evolve_methuselah(Life::ACORN, width: ac_w, height: ac_w, max_steps: ac_steps)

      ctx.metrics[:c12_rp_t_core] = rp[:t_core_stab] || -1; ctx.metrics[:c12_rp_t_pop] = rp[:t_pop_stab] || -1
      ctx.metrics[:c12_rp_t_stab] = rp[:t_pop_stab] || rp[:t_core_stab] || -1
      ctx.metrics[:c12_rp_pop] = rp[:final_pop]; ctx.metrics[:c12_rp_boundary_hit] = rp[:boundary_hit]
      ctx.metrics[:c12_ac_t_stab] = ac[:t_pop_stab] || ac[:t_core_stab] || -1; ctx.metrics[:c12_ac_pop] = ac[:final_pop]

      ctx.write_csv('S64', 'out/s64_life_methuselahs.csv', %w[pattern grid_size max_steps t_pop_stab t_core_stab final_pop peak_pop boundary_hit], [
        ['R_pentomino', rp_w, rp_steps, rp[:t_pop_stab] || -1, rp[:t_core_stab] || -1, rp[:final_pop], rp[:peak_pop], rp[:boundary_hit] ? 1 : 0],
        ['Acorn', ac_w, ac_steps, ac[:t_pop_stab] || -1, ac[:t_core_stab] || -1, ac[:final_pop], ac[:peak_pop], ac[:boundary_hit] ? 1 : 0]
      ])
      [['R-pentomino', rp, rp_w, 'day010a_e5_rpentomino.svg'], ['Acorn', ac, ac_w, 'day010a_e5_acorn.svg']].each do |pn, res, gw, fn|
        off = (gw - 160) / 2; mask_c = (1 << 160) - 1
        sub = (0...160).map { |dy| (res[:grid][off + dy] >> off) & mask_c }
        SVG.write_spacetime_1bit(ctx.fig_path(fn), sub, 160, title: "S64: Conway #{pn} Central Ash (t=#{res[:pops].length - 1})",
                                 subtitle: "pop=#{res[:final_pop]} | t_pop=#{res[:t_pop_stab] || 'NA'} | t_core=#{res[:t_core_stab] || 'NA'} | wrap=#{res[:boundary_hit]}",
                                 fg: '#1e3a8a', cell_px: 2)
        ctx.register_svg('S64', fn, family: 'E5', title: "S64 Life #{pn}", subtitle: "pop=#{res[:final_pop]}, t_stab=#{res[:t_pop_stab] || res[:t_core_stab]}")
      end
      ctx.record_stage('S64', 'life_methuselahs', Time.now - t0, 3)
    end

    def run_bs_batch(ctx, stage_id, sname, rules_list, prefix, csv_rel, pop_rel)
      t0 = Time.now; w = 64; h = 64; steps = ctx.small? ? 40 : 100
      res = RNG.parallel_map(rules_list, workers: ctx.workers) do |rule, idx|
        grid = Life.random_grid(w, h, 0.35, RNG.for_stage(stage_id[1..].to_i * 100, idx))
        pops = [Life.total_population(grid)]
        steps.times { grid = Life.step_bs_bitsliced(grid, w, rule[:b_mask], rule[:s_mask]); pops << Life.total_population(grid) }
        { rule: rule, grid: grid, pops: pops, pop_final: pops.last }
      end
      sum_rows = []; pop_rows = []
      res.each_with_index do |rec, idx|
        rule = rec[:rule]; fname = format('day010a_e5_%s_%03d.svg', prefix, idx)
        SVG.write_spacetime_1bit(ctx.fig_path(fname), rec[:grid], w, title: "E5 #{rule[:name]} (#{rule[:bs]}) — T=#{steps}",
                                 subtitle: format('pop=%d->%d (%.1f%%)', rec[:pops].first, rec[:pop_final], 100.0 * rec[:pop_final] / 4096.0), fg: '#0f172a', cell_px: 3)
        bf = rec[:pop_final].zero? || rec[:pop_final] == 4096
        reason = if rec[:pop_final].zero? && (rule[:b_mask] & 1).zero? then "analytic_extinction_no_B0_#{rule[:bs]}"
                 elsif rec[:pop_final] == 4096 && (rule[:s_mask] & 256) != 0 then "analytic_saturation_S8_#{rule[:bs]}"
                 elsif bf then "analytic_attractor_extremum_#{rule[:bs]}"
                 end
        ctx.register_svg(stage_id, fname, family: 'E5', title: "E5 #{rule[:name]} (#{rule[:bs]})", subtitle: "pop=#{rec[:pop_final]}/4096", blank_or_full: bf, analytic_reason: reason)
        sum_rows << [idx, rule[:name], rule[:bs], rec[:pops].first, rec[:pop_final], rec[:pops].max, rec[:pop_final] / 4096.0]
        rec[:pops].each_with_index { |p, t| pop_rows << [idx, rule[:bs], t, p] if (t % 5).zero? || t == steps }
      end
      ctx.write_csv(stage_id, csv_rel, %w[idx name bs pop_init pop_final pop_peak density_final], sum_rows)
      ctx.write_csv(stage_id, pop_rel, %w[idx bs t pop], pop_rows, deterministic: true, skip_vacuous: true)
      ctx.record_stage(stage_id, sname, Time.now - t0, res.length + 2)
    end

    def s65_e5_selected_bs(ctx)
      sel = Life.selected_bs_catalog; ctx.metrics[:e5_selected_count] = sel.length
      run_bs_batch(ctx, 'S65', 'e5_selected_bs', sel, 'sel', 'out/s65_e5_selected_bs.csv', 'out/large_s65_e5_selected_pop.csv')
    end

    def s66_e5_random_bs(ctx)
      rng = RNG.for_stage(66, 0); seen = {}
      Life.selected_bs_catalog.each { |r| seen[[r[:b_mask], r[:s_mask]]] = true }
      rands = []
      while rands.length < 85
        b = rng.rand(512); s = rng.rand(512)
        next if seen[[b, s]]

        seen[[b, s]] = true
        rands << { name: format('Rand_%03d', rands.length), bs: Life.format_bs(b, s), b_mask: b, s_mask: s }
      end
      ctx.metrics[:e5_random_count] = rands.length
      run_bs_batch(ctx, 'S66', 'e5_random_bs', rands, 'rand', 'out/s66_e5_random_bs.csv', 'out/large_s66_e5_random_pop.csv')
    end

    def s67_e5_phase_map(ctx)
      t0 = Time.now; w = 48; rows = []; bs_rng = (1..6).to_a
      matrix = bs_rng.map do |bc|
        bs_rng.map do |sc|
          rng = RNG.for_stage(67, bc * 10 + sc)
          ds = Array.new(6) do
            bm = RNG.random_fixed_weight_bits(9, bc, rng); sm = RNG.random_fixed_weight_bits(9, sc, rng)
            g = Life.random_grid(w, w, 0.35, rng); 50.times { g = Life.step_bs_bitsliced(g, w, bm, sm) }
            Life.total_population(g).to_f / (w * w)
          end
          m_d = Stats.mean(ds); rows << [bc, sc, m_d, Stats.se_iid(ds)]; m_d
        end
      end
      ctx.write_csv('S67', 'out/s67_e5_phase_map.csv', %w[n_birth n_survive density_mean density_se], rows)
      SVG.write_heatmap(ctx.fig_path('day010a_e5_phase_map.svg'), matrix,
                        row_labels: bs_rng.map { |b| "|B|=#{b}" }, col_labels: bs_rng.map { |s| "|S|=#{s}" },
                        title: 'S67: Life-Like B/S Phase Map (|B| x |S|)', subtitle: 'Mean final density at T=50 on 48x48 torus',
                        xlabel: 'Survive count |S|', ylabel: 'Birth count |B|')
      ctx.register_svg('S67', 'day010a_e5_phase_map.svg', family: 'E5', title: 'S67 E5 Phase Map', subtitle: 'Final density across |B| x |S|')
      ctx.record_stage('S67', 'e5_phase_map', Time.now - t0, 2)
    end

    def s68_families_summary(ctx)
      t0 = Time.now
      ctx.write_csv('S68', 'out/s68_families_summary.csv', %w[family rules_evaluated svgs_generated], [
        ['E2_totalistic_2c_r2', 64, 64], ['E3_totalistic_3c_r1', ctx.metrics[:e3_total_rules] || 2187, ctx.metrics[:e3_svg_count] || 400],
        ['E4_lambda_range2', ctx.metrics[:e4_total_rules] || 3300, 1],
        ['E5_lifelike_bs', (ctx.metrics[:e5_selected_count] || 0) + (ctx.metrics[:e5_random_count] || 0), (ctx.metrics[:e5_selected_count] || 0) + (ctx.metrics[:e5_random_count] || 0) + 4]
      ])
      ctx.record_stage('S68', 'families_summary', Time.now - t0, 1)
    end
  end
end
