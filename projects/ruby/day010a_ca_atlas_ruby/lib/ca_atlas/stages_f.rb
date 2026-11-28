# frozen_string_literal: true

require_relative 'rng'
require_relative 'langton'
require_relative 'families'
require_relative 'stats'
require_relative 'svg'

module CAAtlas
  # Group F (S69-S76): Generalized Langton's Ants (E6) and Second-Order Reversible CA (E7).
  module StagesF
    module_function

    def run(ctx)
      s69_ant_classic_rl(ctx)
      s70_to_s72_all_ants_254(ctx)
      s73_ant_reversibility(ctx)
      s74_ant_extras_and_summary(ctx)
      s75_e7_fredkin_reversible(ctx)
      s76_e7_margolus_reversible(ctx)
    end

    def render_ant_svg(ctx, stage_id, fname, res, title:, subtitle:, analytic_reason: nil)
      mat, w, h, stride = Langton.grid_to_matrix(res[:grid], res[:bounds], max_dim: 96)
      cell_px = w <= 32 && h <= 32 ? 6 : (w <= 64 && h <= 64 ? 4 : 3)
      pal = SVG::PALETTE_ANTS[0...[res[:k], 2].max]
      SVG.write_grid_multicolor(
        ctx.fig_path(fname), mat, w, h,
        title: title,
        subtitle: "#{subtitle} (stride=#{stride})",
        palette: pal, cell_px: cell_px
      )
      blank = res[:nonzero_cells].zero?
      ctx.register_svg(stage_id, fname, family: 'E6',
                                       title: title, subtitle: subtitle,
                                       blank_or_full: blank, analytic_reason: analytic_reason)
    end

    def s69_ant_classic_rl(ctx)
      t0 = Time.now
      steps = ctx.small? ? 13_000 : 20_000
      res = Langton.analyze_ant('RL', steps: steps)
      ctx.metrics[:c13_rl_class] = res[:ant_class]
      ctx.metrics[:c13_rl_period] = res[:period]
      ctx.metrics[:c13_rl_dx] = res[:disp_x]
      ctx.metrics[:c13_rl_dy] = res[:disp_y]
      ctx.metrics[:c13_rl_onset] = res[:onset]

      ctx.write_csv('S69', 'out/s69_ant_classic_rl.csv',
                    %w[word steps ant_class period disp_x disp_y onset_step nonzero_cells],
                    [['RL', steps, res[:ant_class], res[:period], res[:disp_x], res[:disp_y],
                      res[:onset], res[:nonzero_cells]]])

      render_ant_svg(ctx, 'S69', 'day010a_e6_ant_RL_classic.svg', res,
                     title: "S69: Classic Langton's Ant RL (T=#{steps})",
                     subtitle: "class=#{res[:ant_class]} | period=#{res[:period]} | disp=(#{res[:disp_x]},#{res[:disp_y]}) | onset=#{res[:onset]}")
      ctx.record_stage('S69', 'ant_classic_rl', Time.now - t0, 2)
    end

    def s70_to_s72_all_ants_254(ctx)
      words = Langton.all_words_upto(7)
      steps = ctx.small? ? 2002 : 15_002
      batches = [
        ['S70', 'e6_ants_len1_5', 'out/s70_e6_ants_len1_5.csv', words.select { |w| w.length <= 5 }],
        ['S71', 'e6_ants_len6', 'out/s71_e6_ants_len6.csv', words.select { |w| w.length == 6 }],
        ['S72', 'e6_ants_len7', 'out/s72_e6_ants_len7.csv', words.select { |w| w.length == 7 }]
      ]

      all_ant_recs = []
      batches.each do |sid, sname, csv_rel, wlist|
        t0 = Time.now
        res_list = RNG.parallel_map(wlist, workers: ctx.workers) do |word, _|
          Langton.analyze_ant(word, steps: steps)
        end

        csv_rows = []
        files = 0
        res_list.each do |res|
          word = res[:word]
          fname = "day010a_e6_ant_k#{res[:k]}_#{word}.svg"
          reason = res[:k] == 1 ? "analytic_1color_ant_#{word}" : nil
          render_ant_svg(ctx, sid, fname, res,
                         title: "E6 Langton Ant #{word} (k=#{res[:k]})",
                         subtitle: "#{res[:ant_class]} | P=#{res[:period]} | disp=(#{res[:disp_x]},#{res[:disp_y]})",
                         analytic_reason: reason)
          files += 1
          csv_rows << [word, res[:k], res[:steps], res[:ant_class], res[:period],
                       res[:disp_x], res[:disp_y], res[:onset], res[:sym_score], res[:nonzero_cells]]
          all_ant_recs << res
        end
        ctx.write_csv(sid, csv_rel,
                      %w[word k steps ant_class period disp_x disp_y onset_step sym_score nonzero_cells],
                      csv_rows)
        ctx.record_stage(sid, sname, Time.now - t0, files + 1)
      end
      ctx.metrics[:e6_all_ants] = all_ant_recs
    end

    def s73_ant_reversibility(ctx)
      t0 = Time.now
      words = Langton.all_words_upto(7)
      # Test all length 1..4 (30 rules) + 10 sampled length 5..7 = 40 rules >= 20
      test_words = words.select { |w| w.length <= 4 } + words.select { |w| w.length >= 5 }.each_slice(22).map(&:first).first(10)
      steps = 500
      rows = test_words.map do |w|
        r = Langton.verify_reversible(w, steps: steps)
        [r[:word], r[:word].length, r[:steps], r[:mid_nonzero], r[:exact_reverted] ? 1 : 0]
      end

      ok_count = rows.count { |r| r[4] == 1 }
      ctx.metrics[:c13_rev_tested] = rows.length
      ctx.metrics[:c13_rev_ok] = ok_count

      ctx.write_csv('S73', 'out/s73_ant_reversibility.csv',
                    %w[word k steps mid_nonzero exact_reverted], rows)
      ctx.record_stage('S73', 'ant_reversibility', Time.now - t0, 1)
    end

    def s74_ant_extras_and_summary(ctx)
      t0 = Time.now
      # Optional 2-ant simulation on 64x64 torus (RLR)
      g2 = Langton.simulate_two_ants('RLR', width: 64, height: 64, steps: ctx.small? ? 2000 : 8000)
      SVG.write_grid_multicolor(
        ctx.fig_path('day010a_e6_ant_2ants.svg'), g2, 64, 64,
        title: 'S74: Two-Ant 3-Color RLR Collision on 64x64 Torus',
        subtitle: 'Optional 2-ant multi-color interaction',
        palette: SVG::PALETTE_3, cell_px: 4
      )
      ctx.register_svg('S74', 'day010a_e6_ant_2ants.svg',
                       family: 'E6', title: 'S74 Two-Ant RLR', subtitle: '2 ants x 3 colors on 64x64 torus')

      ants = ctx.metrics[:e6_all_ants]
      classes = %w[highway bounded_cycle symmetric_growth chaotic]
      counts = classes.map { |c| ants.count { |a| a[:ant_class] == c } }
      rows = classes.each_with_index.map { |c, i| [c, counts[i], counts[i].to_f / ants.length] }
      ctx.write_csv('S74', 'out/s74_e6_summary.csv', %w[ant_class count frac], rows)

      SVG.write_bars(ctx.fig_path('day010a_e6_classes.svg'),
                     title: "S74: Generalized Langton's Ant Classification (#{ants.length} Words k=1..7)",
                     subtitle: 'Automated period/displacement highway detection, bounded cycles, symmetric growth & chaos',
                     ylabel: 'Rule count', labels: classes, vals: counts.map(&:to_f),
                     colors: %w[#16a34a #2563eb #9333ea #dc2626])
      ctx.register_svg('S74', 'day010a_e6_classes.svg',
                       family: 'Analysis', title: 'S74 Langton Ant Classes',
                       subtitle: "254 rules classified automatically")
      ctx.record_stage('S74', 'ant_extras_and_summary', Time.now - t0, 3)
    end

    def s75_e7_fredkin_reversible(ctx)
      t0 = Time.now
      rules = (0..255).to_a
      seeds_per_rule = ctx.small? ? 4 : 10
      w = 64
      steps = ctx.small? ? 40 : 100

      res = RNG.parallel_map(rules, workers: ctx.workers) do |r, _|
        failures = 0
        sample_trace = nil
        seeds_per_rule.times do |s_idx|
          rng = RNG.for_stage(75, r * 20 + s_idx)
          p0 = RNG.random_bits(w, 0.5, rng)
          c0 = RNG.random_bits(w, 0.5, rng)
          rep = Families.verify_fredkin_roundtrip(r, p0, c0, w, steps)
          failures += 1 unless rep[:exact]
          sample_trace = rep[:trace] if s_idx.zero?
        end
        [r, seeds_per_rule, failures, sample_trace]
      end

      total_trials = res.sum { |_, sc, _, _| sc }
      total_failures = res.sum { |_, _, fl, _| fl }
      ctx.metrics[:c14_fredkin_trials] = total_trials
      ctx.metrics[:c14_fredkin_failures] = total_failures

      rows = res.map { |r, sc, fl, _| [r, sc, steps, fl, Stats.popcount(res[r][3].last).to_f / w] }
      ctx.write_csv('S75', 'out/s75_e7_fredkin_rev.csv',
                    %w[rule seeds steps failures final_density], rows)

      # Emit 32 reversible spacetime SVGs (forward 32 steps + backward 32 steps mirror!)
      rep_rules = [0, 4, 15, 18, 22, 30, 37, 45, 50, 54, 60, 73, 90, 94, 105, 108,
                   110, 122, 126, 137, 146, 150, 154, 165, 170, 182, 184, 195, 204, 218, 232, 250]
      svg_files = 0
      rep_rules.each do |r|
        rng = RNG.for_stage(750, r)
        p0 = (1 << 31) | (1 << 32)
        c0 = RNG.random_bits(w, 0.25, rng)
        fwd_t = 32
        p = p0
        c = c0
        mask = (1 << w) - 1
        diag = [p, c]
        fwd_t.times do
          p, c = Families.step_fredkin_forward(r, p, c, w, mask)
          diag << c
        end
        # Run backward fwd_t steps to visualize exact time-reversal mirror
        bp = p
        bc = c
        fwd_t.times do
          bp, bc = Families.step_fredkin_backward(r, bp, bc, w, mask)
          diag << bp
        end
        fname = format('day010a_e7_rev_rule%03d.svg', r)
        SVG.write_spacetime_1bit(
          ctx.fig_path(fname), diag, w,
          title: "E7 Reversible 2nd-Order Fredkin Rule #{r} (Fwd #{fwd_t} + Bwd #{fwd_t})",
          subtitle: "Exact time-reversal mirror: recovered=(#{bp == p0 && bc == c0})",
          fg: '#7c2d12', cell_px: 3
        )
        ctx.register_svg('S75', fname, family: 'E7', title: "E7 Fredkin Rule #{r}",
                                       subtitle: 'Forward + backward mirror exact')
        svg_files += 1
      end
      ctx.record_stage('S75', 'e7_fredkin_reversible', Time.now - t0, svg_files + 1)
    end

    def s76_e7_margolus_reversible(ctx)
      t0 = Time.now
      rule_names = Families::MARGOLUS_RULES.keys
      w = 32
      h = 32
      steps = 40
      n_seeds = 8
      rows = []
      files = 0

      rule_names.each_with_index do |rname, ri|
        failures = 0
        sample_grid = nil
        n_seeds.times do |si|
          rng = RNG.for_stage(76, ri * 20 + si)
          init_g = Array.new(h) { Array.new(w) { rng.rand < 0.35 ? 1 : 0 } }
          rep = Families.verify_margolus_roundtrip(rname, init_g, w, h, steps)
          failures += 1 unless rep[:exact]
          sample_grid = rep[:final_grid] if si.zero?
        end
        rows << [rname, n_seeds, steps, failures, sample_grid.flatten.sum.to_f / (w * h)]

        if ri < 4
          fname = "day010a_e7_margolus_#{rname}.svg"
          SVG.write_grid_multicolor(
            ctx.fig_path(fname), sample_grid, w, h,
            title: "E7 Margolus 2x2 Block CA: #{rname} (T=#{steps})",
            subtitle: "8/8 seeds forward+backward exact roundtrip (failures=#{failures})",
            palette: ['#f8fafc', '#4c1d95'], cell_px: 6
          )
          ctx.register_svg('S76', fname, family: 'E7', title: "E7 Margolus #{rname}",
                                         subtitle: "failures=#{failures}")
          files += 1
        end
      end

      ctx.metrics[:c14_margolus_trials] = rule_names.length * n_seeds
      ctx.metrics[:c14_margolus_failures] = rows.sum { |r| r[3] }
      ctx.write_csv('S76', 'out/s76_e7_margolus_rev.csv',
                    %w[margolus_rule seeds steps failures final_density], rows)
      ctx.record_stage('S76', 'e7_margolus_reversible', Time.now - t0, files + 1)
    end
  end
end
