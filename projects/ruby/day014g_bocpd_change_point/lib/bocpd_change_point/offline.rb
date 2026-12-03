# frozen_string_literal: true

module BocpdChangePoint
  module Offline
    module_function

    # Precompute segment log marginal likelihood matrix seg[i][j] for 0 <= i <= j < T
    def segment_log_marginals(xs, model)
      t_len = xs.size
      seg = Array.new(t_len) { Array.new(t_len, 0.0) }
      t_len.times do |i|
        (i...t_len).each do |j|
          seg[i][j] = model.log_marginal(xs[i..j])
        end
      end
      seg
    end

    # Fearnhead (2006) exact offline forward-backward for changepoint posteriors.
    # Returns { log_evidence:, cp_posteriors: (length T-1, P(c_t=1 | x_{1:T}) for boundary after x_{t+1}) }
    def fearnhead(xs, model, hazard)
      t_len = xs.size
      seg = segment_log_marginals(xs, model)

      # Backward recursion: Q[t] = log p(x_{t+1..T} | changepoint right before t) for t = 0..T-1, Q[T] = 0
      q_back = Array.new(t_len + 1, 0.0)
      (t_len - 1).downto(0) do |t|
        terms = []
        (t...t_len).each do |s|
          len = s - t + 1
          is_last = (s == t_len - 1)
          prior = hazard.log_segment_prior(len, is_last: is_last)
          terms << (seg[t][s] + prior + q_back[s + 1])
        end
        q_back[t] = Special.log_sum_exp(terms)
      end

      log_ev = q_back[0]

      # Forward recursion: F[s] = log p(x_{1..s}, changepoint after s) for s = 1..T-1, F[0] = 0
      f_fwd = Array.new(t_len + 1, 0.0)
      1.upto(t_len - 1) do |s|
        terms = []
        0.upto(s - 1) do |t|
          len = s - t
          prior = hazard.log_segment_prior(len, is_last: false)
          terms << (f_fwd[t] + seg[t][s - 1] + prior)
        end
        f_fwd[s] = Special.log_sum_exp(terms)
      end

      # Posterior probability of changepoint after observation s (1..T-1)
      cp_posteriors = Array.new(t_len - 1) do |idx|
        s = idx + 1
        lp = f_fwd[s] + q_back[s] - log_ev
        lp == -Float::INFINITY ? 0.0 : Math.exp(lp)
      end

      {
        log_evidence: log_ev,
        cp_posteriors: cp_posteriors,
        q_back: q_back,
        f_fwd: f_fwd
      }
    end

    # Optimal Partitioning DP for MAP segmentation.
    # Returns { max_log_joint:, changepoints: (1-based boundary indices in 1..T-1), segments: [[i, j], ...] }
    def map_dp(xs, model, hazard)
      t_len = xs.size
      seg = segment_log_marginals(xs, model)

      best = Array.new(t_len + 1, -Float::INFINITY)
      best[0] = 0.0
      prev_cp = Array.new(t_len + 1, 0)

      1.upto(t_len) do |s|
        is_last = (s == t_len)
        best_val = -Float::INFINITY
        best_t = 0
        0.upto(s - 1) do |t|
          len = s - t
          val = best[t] + seg[t][s - 1] + hazard.log_segment_prior(len, is_last: is_last)
          if val > best_val
            best_val = val
            best_t = t
          end
        end
        best[s] = best_val
        prev_cp[s] = best_t
      end

      segments = []
      cps = []
      cur = t_len
      while cur > 0
        prv = prev_cp[cur]
        segments.unshift([prv, cur - 1])
        cps.unshift(prv) if prv > 0
        cur = prv
      end

      {
        max_log_joint: best[t_len],
        changepoints: cps,
        segments: segments
      }
    end
  end
end
