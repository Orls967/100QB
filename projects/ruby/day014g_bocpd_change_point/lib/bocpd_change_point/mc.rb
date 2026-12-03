# frozen_string_literal: true

module BocpdChangePoint
  module Mc
    module_function

    # Deterministic parallel map using Process.fork + IO.pipe, ordered by item index
    def parallel_map(items, workers: 4)
      n = items.size
      return [] if n.zero?
      return items.each_with_index.map { |item, idx| yield(item, idx) } if workers <= 1 || n == 1

      w = [workers, n].min
      buckets = Array.new(w) { [] }
      items.each_with_index { |item, idx| buckets[idx % w] << [idx, item] }

      pipes = []
      pids = []

      w.times do |wid|
        reader, writer = IO.pipe
        pid = Process.fork do
          reader.close
          local_res = buckets[wid].map do |idx, item|
            [idx, yield(item, idx)]
          end
          Marshal.dump(local_res, writer)
          writer.close
          exit!(0)
        end
        writer.close
        pipes << reader
        pids << pid
      end

      results = Array.new(n)
      pipes.each_with_index do |reader, i|
        data = reader.read
        reader.close
        _, status = Process.wait2(pids[i])
        raise "Worker #{i} failed with status #{status.exitstatus}" unless status.success?

        pairs = Marshal.load(data)
        pairs.each { |idx, val| results[idx] = val }
      end
      results
    end

    # Record sparse running-max (t, max_prob) pairs for a single calibration path
    def record_running_max_path(kind:, max_t:, seed:, k_win: 10, h: 0.005, r_max: 60)
      rng = Rng.new(seed)
      gen = Detectors::StreamGenerator.new(:gaussian_iid, rng)
      det = Detectors::FastBocpdStream.new(kind: kind, h: h, r_max: r_max)

      records = []
      cur_max = -1.0
      1.upto(max_t) do |t|
        x = gen.next_unit_noise
        p = det.step_and_cp_prob(x, k_win)
        if p > cur_max
          cur_max = p
          records << [t, cur_max]
        end
      end
      records
    end

    def stopping_time_from_records(records, tau, max_t)
      records.each do |t, p|
        return t if p > tau
      end
      max_t
    end

    # Calibrate tau for target ARL0 values using CRN sparse running-max records
    def calibrate_bocpd_thresholds(kind:, target_arl0s:, r_cal: 600, workers: 4, base_seed: 20_261_203,
                                   k_win: 10, h: 0.005, r_max: 45)
      max_t = 6 * target_arl0s.max
      cell_tag = kind == :bocpd_gaussian ? 9001 : 9002
      indices = (0...r_cal).to_a

      all_records = parallel_map(indices, workers: workers) do |rep|
        seed = Rng.seed_for(base_seed, cell_tag, rep)
        record_running_max_path(kind: kind, max_t: max_t, seed: seed, k_win: k_win, h: h, r_max: r_max)
      end

      calibrated = {}
      target_arl0s.each do |target|
        cap_t = 6 * target
        lo = 0.01
        hi = 0.99999
        60.times do
          mid = 0.5 * (lo + hi)
          sum_t = 0.0
          all_records.each { |rec| sum_t += stopping_time_from_records(rec, mid, cap_t) }
          arl = sum_t / r_cal
          if arl < target
            lo = mid
          else
            hi = mid
          end
          break if (hi - lo) < 1e-10
        end
        tau = 0.5 * (lo + hi)
        times = all_records.map { |rec| stopping_time_from_records(rec, tau, cap_t).to_f }
        calibrated[target] = {
          tau: tau,
          cal_arl0: Stats.mean(times),
          cal_se: Stats.se(times)
        }
      end
      calibrated
    end

    # Verify ARL0 and fixed-horizon false alarm rate (T=200) on independent CRN paths
    def eval_in_control(noise_spec:, arl0_target:, thresholds:, r_reps:, workers:, base_seed:,
                        cell_index:, horizon: 200, k_win: 10, h: 0.005, r_max: 45)
      max_t = [6 * arl0_target, horizon].max
      indices = (0...r_reps).to_a

      rows = parallel_map(indices, workers: workers) do |rep|
        seed = Rng.seed_for(base_seed, cell_index, rep)
        rng = Rng.new(seed)
        gen = Detectors::StreamGenerator.new(noise_spec, rng)

        cusum = CusumDetector.new(k: 0.5, h_c: thresholds[:cusum_hc])
        bg = Detectors::FastBocpdStream.new(kind: :bocpd_gaussian, h: h, r_max: r_max)
        bs = Detectors::FastBocpdStream.new(kind: :bocpd_student_t, h: h, r_max: r_max)

        tau_g = thresholds[:bocpd_g_tau]
        tau_s = thresholds[:bocpd_s_tau]

        t_c = nil
        t_g = nil
        t_s = nil

        1.upto(max_t) do |t|
          x = gen.next_unit_noise
          t_c ||= t if cusum.step_and_alarm?(x)
          t_g ||= t if bg.step_and_cp_prob(x, k_win) > tau_g
          t_s ||= t if bs.step_and_cp_prob(x, k_win) > tau_s
          break if t_c && t_g && t_s
        end

        [t_c || max_t, t_g || max_t, t_s || max_t]
      end

      tc_arr = rows.map { |r| r[0].to_f }
      tg_arr = rows.map { |r| r[1].to_f }
      ts_arr = rows.map { |r| r[2].to_f }

      fa_c = tc_arr.map { |t| t <= horizon ? 1.0 : 0.0 }
      fa_g = tg_arr.map { |t| t <= horizon ? 1.0 : 0.0 }
      fa_s = ts_arr.map { |t| t <= horizon ? 1.0 : 0.0 }

      {
        cusum: { arl0: Stats.mean(tc_arr), arl0_se: Stats.se(tc_arr), far: Stats.mean(fa_c), far_se: Stats.se(fa_c) },
        bocpd_gaussian: { arl0: Stats.mean(tg_arr), arl0_se: Stats.se(tg_arr), far: Stats.mean(fa_g), far_se: Stats.se(fa_g) },
        bocpd_student_t: { arl0: Stats.mean(ts_arr), arl0_se: Stats.se(ts_arr), far: Stats.mean(fa_s), far_se: Stats.se(fa_s) }
      }
    end

    # Evaluate detection delay for a (arl0_target, jump_type, noise_spec) cell with CRN across detectors
    def eval_delay_cell(noise_spec:, jump_type:, thresholds:, r_reps:, workers:, base_seed:,
                        cell_index:, t0: 50, max_delay: 400, k_win: 10, h: 0.005, r_max: 45)
      indices = (0...r_reps).to_a

      rows = parallel_map(indices, workers: workers) do |rep|
        seed = Rng.seed_for(base_seed, cell_index, rep)
        rng = Rng.new(seed)
        gen = Detectors::StreamGenerator.new(noise_spec, rng)
        actual_jump = Detectors::StreamGenerator.resolve_jump(jump_type, rng)

        cusum = CusumDetector.new(k: 0.5, h_c: thresholds[:cusum_hc])
        bg = Detectors::FastBocpdStream.new(kind: :bocpd_gaussian, h: h, r_max: r_max)
        bs = Detectors::FastBocpdStream.new(kind: :bocpd_student_t, h: h, r_max: r_max)

        tau_g = thresholds[:bocpd_g_tau]
        tau_s = thresholds[:bocpd_s_tau]

        t0.times do
          x = gen.next_unit_noise
          cusum.step_and_alarm?(x)
          bg.step_and_cp_prob(x, k_win)
          bs.step_and_cp_prob(x, k_win)
        end

        d_c = nil
        d_g = nil
        d_s = nil

        1.upto(max_delay) do |d|
          x = Detectors::StreamGenerator.apply_jump(gen.next_unit_noise, actual_jump)
          d_c ||= d if cusum.step_and_alarm?(x)
          d_g ||= d if bg.step_and_cp_prob(x, k_win) > tau_g
          d_s ||= d if bs.step_and_cp_prob(x, k_win) > tau_s
          break if d_c && d_g && d_s
        end

        [d_c || max_delay, d_g || max_delay, d_s || max_delay]
      end

      dc_arr = rows.map { |r| r[0].to_f }
      dg_arr = rows.map { |r| r[1].to_f }
      ds_arr = rows.map { |r| r[2].to_f }

      {
        cusum: { delay: Stats.mean(dc_arr), se: Stats.se(dc_arr), sd: Stats.sd(dc_arr), raw: dc_arr },
        bocpd_gaussian: { delay: Stats.mean(dg_arr), se: Stats.se(dg_arr), sd: Stats.sd(dg_arr), raw: dg_arr },
        bocpd_student_t: { delay: Stats.mean(ds_arr), se: Stats.se(ds_arr), sd: Stats.sd(ds_arr), raw: ds_arr },
        crn_bg_minus_cusum: Stats.paired_stats(dg_arr, dc_arr),
        crn_bs_minus_bg: Stats.paired_stats(ds_arr, dg_arr)
      }
    end

    # Time-reversal placebo negative control on gaussian_iid streams of length T=200
    def eval_placebo_reversal(tau_g:, r_reps:, workers:, base_seed:, horizon: 200, k_win: 10, h: 0.005, r_max: 45)
      indices = (0...r_reps).to_a
      rows = parallel_map(indices, workers: workers) do |rep|
        seed = Rng.seed_for(base_seed, 99_999, rep)
        rng = Rng.new(seed)
        xs = Array.new(horizon) { rng.normal }

        bg_fwd = Detectors::FastBocpdStream.new(kind: :bocpd_gaussian, h: h, r_max: r_max)
        fa_fwd = 0.0
        xs.each do |x|
          if bg_fwd.step_and_cp_prob(x, k_win) > tau_g
            fa_fwd = 1.0
            break
          end
        end

        bg_rev = Detectors::FastBocpdStream.new(kind: :bocpd_gaussian, h: h, r_max: r_max)
        fa_rev = 0.0
        xs.reverse_each do |x|
          if bg_rev.step_and_cp_prob(x, k_win) > tau_g
            fa_rev = 1.0
            break
          end
        end

        [fa_fwd, fa_rev]
      end

      fwd = rows.map { |r| r[0] }
      rev = rows.map { |r| r[1] }
      Stats.paired_stats(fwd, rev)
    end
  end
end
