# frozen_string_literal: true

require_relative "rng"
require_relative "analytic"
require_relative "solvers"
require_relative "metrics"

module Harmonia
  module Grid
    STRUCTURES = %w[BLOCK_ASYM FACTOR_HET ISO_PLB].freeze
    DIMS = [4, 8, 16].freeze
    SAMPLES = [60, 120, 250, 500].freeze

    module_function

    def run_cell(task)
      structure = task[:structure]
      n = task[:n]
      t_obs = task[:t_obs]
      r_reps = task[:r]
      seed = task[:seed]
      cid = task[:cell_id]

      sigma_true = Analytic.build_covariance(structure, n)
      chol_true = Analytic.cholesky(sigma_true)
      w_erc_true = Solvers.solve_erc_newton(sigma_true)
      w_ccd_true = Solvers.solve_erc_ccd(sigma_true)
      w_gmv_true = Analytic.weights_gmv(sigma_true)
      w_ew_true = Analytic.weights_ew(n)

      solver_diff = Analytic.linf_dist(w_erc_true, w_ccd_true)
      pop_rc_dev_erc = Analytic.rc_max_dev(sigma_true, w_erc_true)
      pop_rc_dev_ew = Analytic.rc_max_dev(sigma_true, w_ew_true)
      pop_vol_gmv = Math.sqrt(Analytic.quad_form(sigma_true, w_gmv_true))
      pop_vol_erc = Math.sqrt(Analytic.quad_form(sigma_true, w_erc_true))
      pop_vol_ew = Math.sqrt(Analytic.quad_form(sigma_true, w_ew_true))

      err_l1_erc = Array.new(r_reps)
      err_l1_gmv = Array.new(r_reps)
      hhi_erc = Array.new(r_reps)
      hhi_gmv = Array.new(r_reps)
      rc_dev_oos_erc = Array.new(r_reps)
      rc_dev_oos_ew = Array.new(r_reps, pop_rc_dev_ew)
      oos_var_erc = Array.new(r_reps)
      oos_var_gmv = Array.new(r_reps)
      oos_var_ew = Array.new(r_reps, pop_vol_ew * pop_vol_ew)

      r_reps.times do |rep|
        rng = Harmonia.derive_seed(seed, cid, rep)
        gen = Xoshiro256PP.new(rng)
        s_hat = Analytic.generate_sample_cov(chol_true, t_obs, gen)

        w_erc_hat = Solvers.solve_erc_newton(s_hat)
        w_gmv_hat = Analytic.weights_gmv(s_hat)

        err_l1_erc[rep] = Analytic.l1_dist(w_erc_hat, w_erc_true)
        err_l1_gmv[rep] = Analytic.l1_dist(w_gmv_hat, w_gmv_true)
        hhi_erc[rep] = Analytic.hhi(w_erc_hat)
        hhi_gmv[rep] = Analytic.hhi(w_gmv_hat)
        rc_dev_oos_erc[rep] = Analytic.rc_max_dev(sigma_true, w_erc_hat)
        oos_var_erc[rep] = Analytic.quad_form(sigma_true, w_erc_hat)
        oos_var_gmv[rep] = Analytic.quad_form(sigma_true, w_gmv_hat)
      end

      {
        cell_id: cid,
        structure: structure,
        n: n,
        t_obs: t_obs,
        solver_diff: solver_diff,
        pop_rc_dev_erc: pop_rc_dev_erc,
        pop_rc_dev_ew: pop_rc_dev_ew,
        pop_vol_gmv: pop_vol_gmv,
        pop_vol_erc: pop_vol_erc,
        pop_vol_ew: pop_vol_ew,
        err_l1_erc_mean: Metrics.mean(err_l1_erc),
        err_l1_gmv_mean: Metrics.mean(err_l1_gmv),
        hhi_erc_mean: Metrics.mean(hhi_erc),
        hhi_gmv_mean: Metrics.mean(hhi_gmv),
        rc_dev_oos_erc_mean: Metrics.mean(rc_dev_oos_erc),
        oos_vol_erc_mean: Math.sqrt(Metrics.mean(oos_var_erc)),
        oos_vol_gmv_mean: Math.sqrt(Metrics.mean(oos_var_gmv)),
        oos_vol_ew: pop_vol_ew,
        se_err_erc: Metrics.se(err_l1_erc),
        rep_err_l1_erc: err_l1_erc,
        rep_err_l1_gmv: err_l1_gmv,
        rep_hhi_erc: hhi_erc,
        rep_hhi_gmv: hhi_gmv,
        rep_rc_dev_oos_erc: rc_dev_oos_erc,
        rep_rc_dev_oos_ew: rc_dev_oos_ew,
        rep_oos_var_erc: oos_var_erc,
        rep_oos_var_ew: oos_var_ew
      }
    end

    def build_tasks(small_mode: false, seed: 20_261_210_12)
      r_reps = small_mode ? 8 : 32
      tasks = []
      cid = 0
      STRUCTURES.each do |st|
        DIMS.each do |n|
          SAMPLES.each do |t_obs|
            tasks << { cell_id: cid, structure: st, n: n, t_obs: t_obs, r: r_reps, seed: seed }
            cid += 1
          end
        end
      end
      tasks
    end

    def run_grid(small_mode: false, workers: 4, seed: 20_261_210_12)
      tasks = build_tasks(small_mode: small_mode, seed: seed)
      w_count = [[workers, 1].max, tasks.length].min

      if w_count == 1
        results = tasks.map { |t| run_cell(t) }
      else
        buckets = Array.new(w_count) { [] }
        tasks.each_with_index { |t, idx| buckets[idx % w_count] << t }

        pipes = Array.new(w_count) { IO.pipe }
        pids = []
        w_count.times do |wi|
          rd, wr = pipes[wi]
          pid = Process.fork do
            rd.close
            local_res = buckets[wi].map { |t| run_cell(t) }
            Marshal.dump(local_res, wr)
            wr.close
            exit!(0)
          end
          wr.close
          pids << pid
        end

        results = []
        w_count.times do |wi|
          rd = pipes[wi][0]
          results.concat(Marshal.load(rd))
          rd.close
        end
        pids.each { |pid| Process.waitpid(pid) }
      end

      results.sort_by { |c| c[:cell_id] }
    end

    def compute_grid_checksum(cells)
      h = 14_695_981_039_346_656_037
      prime = 1_099_511_628_211
      mask = 0xFFFFFFFFFFFFFFFF
      cells.each do |c|
        line = format(
          "%d|%s|%d|%d|%.12e|%.12e|%.12e|%.12e|%.12e|%.12e|%.12e\n",
          c[:cell_id], c[:structure], c[:n], c[:t_obs],
          c[:solver_diff], c[:pop_vol_erc], c[:err_l1_erc_mean],
          c[:err_l1_gmv_mean], c[:hhi_erc_mean], c[:rc_dev_oos_erc_mean],
          c[:oos_vol_erc_mean]
        )
        line.each_byte do |b|
          h = ((h ^ b) * prime) & mask
        end
      end
      format("0x%016x", h)
    end
  end
end
