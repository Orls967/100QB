# frozen_string_literal: true

require_relative 'rng'
require_relative 'eca'
require_relative 'life'
require_relative 'families'
require_relative 'langton'
require_relative 'stats'
require_relative 'svg'

module CAAtlas
  # Group G (S77-S81): Optimization Ladder (V0..V4), 2D Life Bit-Sliced Speedup,
  # Zlib Roundtrip Verification, Fork Determinism Benchmark, and Stage Timings.
  module StagesG
    module_function

    def run(ctx)
      s77_optimization_ladder(ctx)
      s78_life_speedup(ctx)
      s79_zlib_roundtrip(ctx)
      s80_fork_determinism(ctx)
      s81_group_timings(ctx)
    end

    def s77_optimization_ladder(ctx)
      t0 = Time.now
      n_rep = ctx.small? ? 5 : 7
      rule = 110
      lut = ECA.truth_table(rule)

      # Array versions run W=1024, T=120, 2 seeds (245,760 cells)
      # Bitset & Fork versions run W=4096, T=300, 8 seeds (9,830,400 cells) so fork overhead is non-dominant
      w_arr = ctx.small? ? 512 : 1024
      t_arr = ctx.small? ? 60 : 120
      s_arr = 2

      w_bit = ctx.small? ? 4096 : 8192
      t_bit = ctx.small? ? 400 : 800
      s_bit = ctx.small? ? 8 : 16
      mask_bit = (1 << w_bit) - 1

      versions = %w[V0_array_naive V1_array_lut V2_bitset_8term V3_bitset_min V4_fork_2p V4_fork_4p]
      colors = %w[#dc2626 #ea580c #d97706 #0891b2 #2563eb #16a34a]

      rep_rows = []
      sum_rows = []
      thr_meds = []
      thr_mads = []

      versions.each_with_index do |vname, vi|
        thrs = []
        times_ms = []
        work_cells = vname.start_with?('V0', 'V1') ? (s_arr * w_arr * t_arr) : (s_bit * w_bit * t_bit)

        n_rep.times do |rep|
          rng = RNG.for_stage(77, vi * 20 + rep)
          if vname.start_with?('V0', 'V1')
            seeds_arr = Array.new(s_arr) { Array.new(w_arr) { rng.rand(2) } }
            ts = Process.clock_gettime(Process::CLOCK_MONOTONIC)
            seeds_arr.each do |init|
              cur = init
              if vname == 'V0_array_naive'
                t_arr.times { cur = ECA.step_array(rule, cur) }
              else
                t_arr.times { cur = ECA.step_array_lut(lut, cur) }
              end
            end
            el_s = Process.clock_gettime(Process::CLOCK_MONOTONIC) - ts
          else
            seeds_b = Array.new(s_bit) { RNG.random_bits(w_bit, 0.5, rng) }
            ts = Process.clock_gettime(Process::CLOCK_MONOTONIC)
            case vname
            when 'V2_bitset_8term'
              seeds_b.each do |init|
                cur = init
                t_bit.times { cur = ECA.step_bitset_8term(rule, cur, w_bit, mask_bit) }
              end
            when 'V3_bitset_min'
              seeds_b.each do |init|
                cur = init
                t_bit.times { cur = ECA.step_bitset_min(rule, cur, w_bit, mask_bit) }
              end
            when 'V4_fork_2p'
              RNG.parallel_map(seeds_b, workers: 2) do |init, _|
                cur = init
                t_bit.times { cur = ECA.step_bitset_min(rule, cur, w_bit, mask_bit) }
                cur
              end
            when 'V4_fork_4p'
              RNG.parallel_map(seeds_b, workers: 4) do |init, _|
                cur = init
                t_bit.times { cur = ECA.step_bitset_min(rule, cur, w_bit, mask_bit) }
                cur
              end
            end
            el_s = Process.clock_gettime(Process::CLOCK_MONOTONIC) - ts
          end

          el_ms = el_s * 1000.0
          thr = work_cells / [el_s, 1e-9].max
          times_ms << el_ms
          thrs << thr
          rep_rows << [vname, rep, work_cells, el_ms, thr]
        end

        med_t, mad_t = Stats.median_mad(times_ms)
        med_thr, mad_thr = Stats.median_mad(thrs)
        thr_meds << med_thr
        thr_mads << mad_thr
        sum_rows << [vname, work_cells, med_t, mad_t, med_thr, mad_thr]
      end

      ctx.metrics[:c21_versions] = versions
      ctx.metrics[:c21_thr_meds] = thr_meds
      ctx.metrics[:c21_thr_mads] = thr_mads
      monotonic = thr_meds.each_cons(2).all? { |a, b| b > a }
      ctx.metrics[:c21_monotonic] = monotonic

      gc_stat = GC.stat
      ctx.write_csv('S77', 'out/s77_ladder_repeats.csv',
                    %w[version repeat work_cells elapsed_ms cells_per_sec], rep_rows, deterministic: false)
      ctx.write_csv('S77', 'out/s77_ladder_summary.csv',
                    %w[version work_cells median_ms mad_ms cells_per_sec_median cells_per_sec_mad], sum_rows, deterministic: false)
      ctx.write_csv('S77', 'out/s77_gc_stat.csv',
                    %w[gc_count heap_live_slots total_allocated_objects],
                    [[gc_stat[:count], gc_stat[:heap_live_slots], gc_stat[:total_allocated_objects]]],
                    deterministic: false)

      SVG.write_bars(ctx.fig_path('day010a_s77_opt_ladder.svg'),
                     title: 'S77: Optimization Ladder V0..V4 Throughput (Cells/sec, Log Scale)',
                     subtitle: "V0 Array naive -> V1 LUT -> V2 Bitset 8-term -> V3 Bitset Min -> V4 Fork 2/4p (monotonic=#{monotonic})",
                     ylabel: 'Median cells/sec', labels: versions, vals: thr_meds, colors: colors, log_y: true)
      ctx.register_svg('S77', 'day010a_s77_opt_ladder.svg',
                       family: 'Analysis', title: 'S77 Optimization Ladder',
                       subtitle: "V0..V4 cells/sec median +- MAD")
      ctx.record_stage('S77', 'optimization_ladder', Time.now - t0, 4)
    end

    def s78_life_speedup(ctx)
      t0 = Time.now
      w = 64
      h = 64
      steps = 40
      n_rep = ctx.small? ? 3 : 5
      b_m, s_m = Life.parse_bs('B3/S23')

      arr_times = []
      bit_times = []
      n_rep.times do |rep|
        rng = RNG.for_stage(78, rep)
        g_bits = Life.random_grid(w, h, 0.35, rng)
        g_arr = Life.bitset_to_grid2d(g_bits, w)

        t1 = Process.clock_gettime(Process::CLOCK_MONOTONIC)
        cur_a = g_arr
        steps.times { cur_a = Life.step_bs_array(cur_a, b_m, s_m) }
        arr_times << (Process.clock_gettime(Process::CLOCK_MONOTONIC) - t1) * 1000.0

        t2 = Process.clock_gettime(Process::CLOCK_MONOTONIC)
        cur_b = g_bits
        steps.times { cur_b = Life.step_conway_bitsliced(cur_b, w) }
        bit_times << (Process.clock_gettime(Process::CLOCK_MONOTONIC) - t2) * 1000.0
      end

      med_a, mad_a = Stats.median_mad(arr_times)
      med_b, mad_b = Stats.median_mad(bit_times)
      work = w * h * steps
      rows = [
        ['array_2d_naive', med_a, mad_a, work / (med_a / 1000.0)],
        ['bitsliced_adder', med_b, mad_b, work / (med_b / 1000.0)]
      ]
      ctx.write_csv('S78', 'out/s78_life_speedup.csv',
                    %w[engine median_ms mad_ms cells_per_sec], rows, deterministic: false)

      SVG.write_bars(ctx.fig_path('day010a_s78_life_speedup.svg'),
                     title: 'S78: Conway Life 64x64 Engine Speedup (Array vs Bit-Sliced Adder)',
                     subtitle: "#{format('%.1fx', med_a / [med_b, 1e-6].max)} speedup with Boolean half/full-adder bitsets",
                     ylabel: 'Median runtime (ms)', labels: %w[Array_2D BitSliced_Adder], vals: [med_a, med_b],
                     colors: %w[#dc2626 #16a34a])
      ctx.register_svg('S78', 'day010a_s78_life_speedup.svg',
                       family: 'Analysis', title: 'S78 Life Bit-Sliced Speedup',
                       subtitle: "#{format('%.1fx', med_a / [med_b, 1e-6].max)} faster")
      ctx.record_stage('S78', 'life_speedup', Time.now - t0, 2)
    end

    def s79_zlib_roundtrip(ctx)
      t0 = Time.now
      rules = [0, 4, 30, 45, 54, 90, 108, 110, 150, 184, 204, 255]
      w = 128
      steps = 128
      rows = []
      mism = 0

      rules.each do |r|
        rng = RNG.for_stage(79, r)
        sp = ECA.simulate_bitset(r, RNG.random_bits(w, 0.5, rng), w, steps)
        rep = Stats.compress_spacetime_zlib(sp, w)
        mism += 1 unless rep[:exact_roundtrip]
        rows << [r, w, steps, rep[:raw_bytes], rep[:comp_bytes], rep[:ratio], rep[:inverse_ratio], rep[:exact_roundtrip] ? 1 : 0]
      end

      ctx.metrics[:s79_zlib_mismatches] = mism
      ctx.write_csv('S79', 'out/s79_zlib_roundtrip.csv',
                    %w[rule width steps raw_bytes comp_bytes comp_ratio inv_ratio exact_roundtrip], rows)
      ctx.record_stage('S79', 'zlib_roundtrip', Time.now - t0, 1)
    end

    # Deterministic multi-family cross-worker hash used by S80 and `ca_atlas workers <w>`.
    def deterministic_fork_hash(workers)
      tasks = (0...24).to_a
      res = RNG.parallel_map(tasks, workers: workers) do |tid, _|
        rng = RNG.for_stage(80, tid)
        rule = (tid * 11) % 256
        sp = ECA.simulate_bitset(rule, RNG.random_bits(64, 0.5, rng), 64, 48)
        e3 = Families.simulate_e3((tid * 97) % 2187, Array.new(24) { rng.rand(3) }, 24)
        format('%d:%d:%s:%s', tid, sp.last, e3.last.join, sp.sum.to_s(16))
      end
      Stats.fnv1a_hex(res.join("\n"))
    end

    def s80_fork_determinism(ctx)
      t0 = Time.now
      h1 = deterministic_fork_hash(1)
      h2 = deterministic_fork_hash(2)
      h4 = deterministic_fork_hash(4)
      h1_b = deterministic_fork_hash(1)

      w_ok = (h1 == h2 && h1 == h4)
      r_ok = (h1 == h1_b)
      ctx.metrics[:c16_hash_1p] = h1
      ctx.metrics[:c16_hash_2p] = h2
      ctx.metrics[:c16_hash_4p] = h4
      ctx.metrics[:c16_workers_identical] = w_ok
      ctx.metrics[:c16_runs_identical] = r_ok

      rows = [
        [1, h1, 1],
        [2, h2, h2 == h1 ? 1 : 0],
        [4, h4, h4 == h1 ? 1 : 0],
        [100, h1_b, h1_b == h1 ? 1 : 0]
      ]
      ctx.write_csv('S80', 'out/s80_fork_determinism.csv',
                    %w[workers result_fnv1a bit_exact_vs_1p], rows)
      ctx.record_stage('S80', 'fork_determinism', Time.now - t0, 1)
    end

    def s81_group_timings(ctx)
      t0 = Time.now
      grp_defs = [
        ['A:S01-08', 1..8],
        ['B:S09-28', 9..28],
        ['C:S29-40', 29..40],
        ['D:S41-52', 41..52],
        ['E:S53-68', 53..68],
        ['F:S69-76', 69..76],
        ['G:S77-81', 77..81]
      ]
      rows = grp_defs.map do |label, rng|
        matched = ctx.stages.select { |s| rng.cover?(s['id'][1..].to_i) }
        [label, matched.length, matched.sum { |s| s['elapsed_sec'] }, matched.sum { |s| s['files'] }]
      end

      ctx.write_csv('S81', 'out/s81_group_timings.csv',
                    %w[group stages_count elapsed_sec files_written], rows, deterministic: false)

      SVG.write_bars(ctx.fig_path('day010a_s81_stage_timings.svg'),
                     title: 'S81: Execution Time Across Stage Groups A..G',
                     subtitle: "Workers=#{ctx.workers}, scale=#{ctx.scale}",
                     ylabel: 'Elapsed time (s)',
                     labels: rows.map { |r| r[0] },
                     vals: rows.map { |r| r[2] },
                     colors: %w[#2563eb #0891b2 #16a34a #65a30d #d97706 #ea580c #9333ea])
      ctx.register_svg('S81', 'day010a_s81_stage_timings.svg',
                       family: 'Analysis', title: 'S81 Group Timings',
                       subtitle: 'Elapsed sec per group A..G')
      ctx.record_stage('S81', 'group_timings', Time.now - t0, 2)
    end
  end
end
