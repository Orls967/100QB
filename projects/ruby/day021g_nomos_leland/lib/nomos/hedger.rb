# frozen_string_literal: true

module Nomos
  module Hedger
    module_function

    def derive_rep_seed(base_seed, k_rt, n_steps, rep)
      h = base_seed ^ ((rep + 1) * 0x9E3779B97F4A7C15)
      h ^= ((k_rt * 100_000).round * 0xBF58476D1CE4E5B9)
      h ^= (n_steps * 0x94D049BB133111EB)
      SplitMix64.new(h).next_u64
    end

    # Simulate M paths for one replication using Common Random Numbers between HEDGE_LELAND and HEDGE_BS.
    def simulate_replication(s0:, k_strike:, r:, sigma:, t:, k_rt:, n_steps:, m_paths:, seed:)
      dt = t.to_f / n_steps
      sqrt_dt = Math.sqrt(dt)
      drift_dt = (r - 0.5 * sigma * sigma) * dt
      sig_sqrt_dt = sigma * sqrt_dt
      accrual = Math.exp(r * dt)
      disc_t = Math.exp(-r * t)
      half_k = 0.5 * k_rt

      sig_lel = Analytic.leland_sigma_short(k_rt, sigma, dt)
      v0_lel = Analytic.bs_call(s0, k_strike, r, sig_lel, t)
      d0_lel = Analytic.bs_delta_call(s0, k_strike, r, sig_lel, t)

      v0_bs = Analytic.bs_call(s0, k_strike, r, sigma, t)
      d0_bs = Analytic.bs_delta_call(s0, k_strike, r, sigma, t)

      rng = Xoshiro256PP.new(seed)

      err_int_lel = Array.new(m_paths, 0.0)
      err_full_lel = Array.new(m_paths, 0.0)
      tc_lel = Array.new(m_paths, 0.0)

      err_int_bs = Array.new(m_paths, 0.0)
      err_full_bs = Array.new(m_paths, 0.0)
      tc_bs = Array.new(m_paths, 0.0)

      m_paths.times do |p|
        s = s0

        d_lel = d0_lel
        b_int_lel = v0_lel - d_lel * s
        b_full_lel = b_int_lel - half_k * d_lel.abs * s
        tc_sum_lel = 0.0

        d_bs = d0_bs
        b_int_bs = v0_bs - d_bs * s
        b_full_bs = b_int_bs - half_k * d_bs.abs * s
        tc_sum_bs = 0.0

        (1..n_steps).each do |i|
          z = rng.next_normal
          s *= Math.exp(drift_dt + sig_sqrt_dt * z)

          b_int_lel *= accrual
          b_full_lel *= accrual
          b_int_bs *= accrual
          b_full_bs *= accrual

          if i < n_steps
            tau = t - i * dt
            disc_i = Math.exp(-r * i * dt)

            nd_lel = Analytic.bs_delta_call(s, k_strike, r, sig_lel, tau)
            dd_lel = nd_lel - d_lel
            c_lel = half_k * dd_lel.abs * s
            b_int_lel -= dd_lel * s + c_lel
            b_full_lel -= dd_lel * s + c_lel
            tc_sum_lel += disc_i * c_lel
            d_lel = nd_lel

            nd_bs = Analytic.bs_delta_call(s, k_strike, r, sigma, tau)
            dd_bs = nd_bs - d_bs
            c_bs = half_k * dd_bs.abs * s
            b_int_bs -= dd_bs * s + c_bs
            b_full_bs -= dd_bs * s + c_bs
            tc_sum_bs += disc_i * c_bs
            d_bs = nd_bs
          end
        end

        payoff = s > k_strike ? (s - k_strike) : 0.0

        vt_int_lel = b_int_lel + d_lel * s
        vt_full_lel = b_full_lel + d_lel * s - half_k * d_lel.abs * s
        err_int_lel[p] = disc_t * (vt_int_lel - payoff)
        err_full_lel[p] = disc_t * (vt_full_lel - payoff)
        tc_lel[p] = tc_sum_lel

        vt_int_bs = b_int_bs + d_bs * s
        vt_full_bs = b_full_bs + d_bs * s - half_k * d_bs.abs * s
        err_int_bs[p] = disc_t * (vt_int_bs - payoff)
        err_full_bs[p] = disc_t * (vt_full_bs - payoff)
        tc_bs[p] = tc_sum_bs
      end

      {
        err_int_lel: err_int_lel,
        err_full_lel: err_full_lel,
        tc_lel: tc_lel,
        err_int_bs: err_int_bs,
        err_full_bs: err_full_bs,
        tc_bs: tc_bs
      }
    end
  end
end
