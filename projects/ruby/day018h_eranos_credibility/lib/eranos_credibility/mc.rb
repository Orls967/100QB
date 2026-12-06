# frozen_string_literal: true

module EranosCredibility
  module MC
    def self.run_cell(cell, reps, gh_nodes, gh_weights)
      rng = RNG::Xoshiro256PlusPlus.new(cell[:seed])
      fam = cell[:family]
      i_cnt = cell[:i_cnt]
      n_per = cell[:n_per]
      cv_w = cell[:cv_w]
      kappa = cell[:kappa]

      mse_est_sum = 0.0
      mse_est_sq = 0.0
      mse_or_sum = 0.0
      mse_or_sq = 0.0
      mse_uw_sum = 0.0
      mse_uw_sq = 0.0
      mse_full_sum = 0.0
      mse_zero_sum = 0.0
      mse_bayes_sum = 0.0
      mse_bayes_sq = 0.0
      mse_c_sums = Array.new(Grid::C_MULTS.length, 0.0)
      mse_c_sqs = Array.new(Grid::C_MULTS.length, 0.0)
      a_neg_cnt = 0
      ratio_sum = 0.0
      ratio_sq = 0.0
      diff_uw_bs_sum = 0.0
      diff_uw_bs_sq = 0.0
      diff_or_bay_sum = 0.0
      diff_or_bay_sq = 0.0

      reps.times do
        sim = Model.simulate_portfolio(
          family: fam, i_cnt: i_cnt, n_per: n_per, cv_w: cv_w, kappa: kappa, rng: rng
        )
        weights = sim[:weights]
        x_mat = sim[:x]
        truth = sim[:true_mu]

        bs = Estimators.buhlmann_straub(weights, x_mat)
        a_neg_cnt += 1 if bs[:a_hat_raw] <= 0.0
        w_dots = bs[:w_dots]
        x_bars = bs[:x_bars]

        mse_est = Estimators.mse(bs[:premiums], truth)
        p_uw = Estimators.unweighted_buhlmann(x_mat)
        mse_uw = Estimators.mse(p_uw, truth)
        mse_full = Estimators.mse(x_bars, truth)
        p_zero = Array.new(i_cnt, bs[:x_bar_w])
        mse_zero = Estimators.mse(p_zero, truth)

        # CRN across c multipliers using oracle kappa & mu0
        mse_c1 = 0.0
        Grid::C_MULTS.each_with_index do |cm, ci|
          p_c = Estimators.oracle_credibility(w_dots, x_bars, sim[:mu0], sim[:kappa], c_mult: cm)
          mc_val = Estimators.mse(p_c, truth)
          mse_c_sums[ci] += mc_val
          mse_c_sqs[ci] += mc_val * mc_val
          mse_c1 = mc_val if (cm - 1.0).abs < 1e-9
        end
        mse_or = mse_c1

        mse_bay = case fam
                  when :f1, :f2
                    mse_or
                  when :f3
                    p_bay = Array.new(i_cnt) do |i|
                      Bayes.f3_posterior_mean_quad(
                        w_dots[i], sim[:f3_stats][i], gh_nodes, gh_weights,
                        gf: sim[:gf], gs: sim[:gs], l0: sim[:l0], ms: sim[:ms], ss: sim[:ss],
                        e_sev_base: sim[:e_sev_base]
                      )
                    end
                    Estimators.mse(p_bay, truth)
                  end

        mse_est_sum += mse_est
        mse_est_sq += mse_est * mse_est
        mse_or_sum += mse_or
        mse_or_sq += mse_or * mse_or
        mse_uw_sum += mse_uw
        mse_uw_sq += mse_uw * mse_uw
        mse_full_sum += mse_full
        mse_zero_sum += mse_zero
        mse_bayes_sum += mse_bay
        mse_bayes_sq += mse_bay * mse_bay

        rat = mse_or > 1e-15 ? (mse_est / mse_or) : 1.0
        ratio_sum += rat
        ratio_sq += rat * rat

        duw = mse_uw - mse_est
        diff_uw_bs_sum += duw
        diff_uw_bs_sq += duw * duw

        dor = mse_or - mse_bay
        diff_or_bay_sum += dor
        diff_or_bay_sq += dor * dor
      end

      r_f = reps.to_f
      mean_se_fn = lambda do |sum, sq|
        m = sum / r_f
        var = ((sq / r_f) - m * m).clamp(0.0, Float::INFINITY) * (r_f / [r_f - 1.0, 1.0].max)
        se = [Math.sqrt(var / r_f), 1e-12].max
        [m, se]
      end

      m_est, se_est = mean_se_fn.call(mse_est_sum, mse_est_sq)
      m_or, se_or = mean_se_fn.call(mse_or_sum, mse_or_sq)
      m_uw, se_uw = mean_se_fn.call(mse_uw_sum, mse_uw_sq)
      m_bay, se_bay = mean_se_fn.call(mse_bayes_sum, mse_bayes_sq)
      m_rat, se_rat = mean_se_fn.call(ratio_sum, ratio_sq)
      m_duw, se_duw = mean_se_fn.call(diff_uw_bs_sum, diff_uw_bs_sq)
      m_dor, se_dor = mean_se_fn.call(diff_or_bay_sum, diff_or_bay_sq)

      c_means = Array.new(Grid::C_MULTS.length)
      c_ses = Array.new(Grid::C_MULTS.length)
      Grid::C_MULTS.length.times do |ci|
        c_means[ci], c_ses[ci] = mean_se_fn.call(mse_c_sums[ci], mse_c_sqs[ci])
      end

      {
        cell_id: cell[:cell_id],
        family: fam,
        cv_w: cv_w,
        kappa: kappa,
        i_cnt: i_cnt,
        n_per: n_per,
        reps: reps,
        mse_est: m_est,
        se_est: se_est,
        mse_oracle: m_or,
        se_oracle: se_or,
        mse_unweighted: m_uw,
        se_unweighted: se_uw,
        mse_full: mse_full_sum / r_f,
        mse_zero: mse_zero_sum / r_f,
        mse_bayes: m_bay,
        se_bayes: se_bay,
        est_oracle_ratio: m_rat,
        se_ratio: se_rat,
        a_neg_freq: a_neg_cnt.to_f / r_f,
        diff_uw_bs: m_duw,
        se_diff_uw_bs: se_duw,
        diff_or_bayes: m_dor,
        se_diff_or_bayes: se_dor,
        c_means: c_means,
        c_ses: c_ses
      }
    end

    def self.run_grid_parallel(cells, reps, workers:)
      gh_nodes, gh_weights = Quad.gauss_hermite_normal(20)
      w = [[workers, 1].max, cells.length].min
      if w == 1
        return cells.map { |c| run_cell(c, reps, gh_nodes, gh_weights) }
      end

      buckets = Array.new(w) { [] }
      cells.each_with_index { |c, idx| buckets[idx % w] << c }

      pipes = []
      pids = []
      buckets.each do |bucket|
        rd, wr = IO.pipe
        pid = Process.fork do
          rd.close
          res = bucket.map { |c| run_cell(c, reps, gh_nodes, gh_weights) }
          Marshal.dump(res, wr)
          wr.close
          exit!(0)
        end
        wr.close
        pipes << rd
        pids << pid
      end

      all_res = []
      pipes.each do |rd|
        data = rd.read
        rd.close
        all_res.concat(Marshal.load(data)) unless data.empty?
      end
      pids.each { |pid| Process.wait(pid) }
      all_res.sort_by { |r| r[:cell_id] }
    end

    def self.run_placebo(reps: 2000)
      rng = RNG::Xoshiro256PlusPlus.new(20_261_208)
      i_cnt = 50
      n_per = 6
      mu0 = 10.0
      s2 = 4.0
      sd_s = Math.sqrt(s2)

      a_raws = Array.new(reps)
      diffs_est_zero = Array.new(reps)
      reps.times do |r|
        w_mat = Model.generate_weights(i_cnt, n_per, 0.5, rng)
        # Homogeneous portfolio: a = 0 by construction (all contracts share mu0)
        x_mat = Array.new(i_cnt) do |i|
          Array.new(n_per) { |j| rng.normal(mu0, sd_s / Math.sqrt(w_mat[i][j])) }
        end
        # Random permutation of contract weight/period labels
        perm = (0...i_cnt).to_a
        (i_cnt - 1).downto(1) do |k|
          j = rng.next_u64 % (k + 1)
          perm[k], perm[j] = perm[j], perm[k]
        end
        w_shuf = perm.map { |idx| w_mat[idx] }
        x_shuf = perm.map { |idx| x_mat[idx] }

        bs = Estimators.buhlmann_straub(w_shuf, x_shuf)
        truth = Array.new(i_cnt, mu0)
        mse_est = Estimators.mse(bs[:premiums], truth)
        mse_zero = Estimators.mse(Array.new(i_cnt, bs[:x_bar_w]), truth)
        a_raws[r] = bs[:a_hat_raw]
        diffs_est_zero[r] = mse_est - mse_zero
      end

      ma, sea = Special.mean_se(a_raws)
      md, sed = Special.mean_se(diffs_est_zero)
      {
        reps: reps,
        mean_a_raw: ma,
        se_a_raw: sea,
        t_a_raw: ma / sea,
        mean_mse_diff_est_minus_zero: md,
        se_mse_diff: sed,
        t_mse_diff: md / sed
      }
    end

    def self.checksum_results(results)
      lines = results.map do |r|
        format(
          '%d|%s|%.3f|%.3f|%d|%d|%.12f|%.12f|%.12f|%.12f|%.12f|%.12f',
          r[:cell_id], r[:family], r[:cv_w], r[:kappa], r[:i_cnt], r[:n_per],
          r[:mse_est], r[:mse_oracle], r[:mse_unweighted], r[:mse_bayes],
          r[:est_oracle_ratio], r[:a_neg_freq]
        )
      end
      RNG.fnv1a_64(lines.join("\n"))
    end
  end
end
