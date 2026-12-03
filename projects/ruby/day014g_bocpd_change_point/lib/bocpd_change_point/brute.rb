# frozen_string_literal: true

module BocpdChangePoint
  module Brute
    module_function

    # Exact brute-force enumeration over all 2^(T-1) changepoint configurations.
    # Returns { log_evidence:, cp_posteriors:, map_log_joint:, map_changepoints:, run_length_posteriors_final: }.
    def enumerate(xs, model, hazard)
      t_len = xs.size
      raise ArgumentError, "T=#{t_len} too large for brute-force" if t_len > 16

      seg = Offline.segment_log_marginals(xs, model)
      n_configs = 1 << (t_len - 1)

      log_joints = Array.new(n_configs)
      cp_terms = Array.new(t_len - 1) { [] }
      rl_terms = Array.new(t_len + 1) { [] }

      best_joint = -Float::INFINITY
      best_cps = nil

      n_configs.times do |mask|
        # Bit b (0..T-2) = 1 means changepoint after observation b+1 (0-based index b)
        start = 0
        lj = 0.0
        cps = []
        (t_len - 1).times do |b|
          next unless ((mask >> b) & 1) == 1

          len = b - start + 1
          lj += seg[start][b] + hazard.log_segment_prior(len, is_last: false)
          cps << (b + 1)
          start = b + 1
        end
        last_len = (t_len - 1) - start + 1
        lj += seg[start][t_len - 1] + hazard.log_segment_prior(last_len, is_last: true)

        log_joints[mask] = lj
        if lj > best_joint
          best_joint = lj
          best_cps = cps
        end

        (t_len - 1).times do |b|
          cp_terms[b] << lj if ((mask >> b) & 1) == 1
        end

        # Final run-length distribution after virtual boundary at T:
        # With prob H(last_len - 1), r_T = 0; with prob 1 - H(last_len - 1), r_T = last_len
        rl_terms[0] << (lj + hazard.log_hazard(last_len - 1))
        rl_terms[last_len] << (lj + hazard.log_survival(last_len - 1))
      end

      log_ev = Special.log_sum_exp(log_joints)
      cp_post = cp_terms.map do |arr|
        arr.empty? ? 0.0 : Math.exp(Special.log_sum_exp(arr) - log_ev)
      end
      rl_post = rl_terms.map do |arr|
        arr.empty? ? 0.0 : Math.exp(Special.log_sum_exp(arr) - log_ev)
      end

      {
        log_evidence: log_ev,
        cp_posteriors: cp_post,
        map_log_joint: best_joint,
        map_changepoints: best_cps,
        run_length_posteriors_final: rl_post
      }
    end
  end
end
