# frozen_string_literal: true

module EranosCredibility
  module Enumerate
    # Exact enumeration over 5-point discrete prior and Bernoulli(p_theta) with n <= 6
    # Returns { z_formula:, z_quad_min:, z_golden:, mse_formula:, mse_golden:, e_s2_hat:, s2_true:, e_a_hat_raw:, a_true: }
    def self.bernoulli_5pt_exact(n_per: 5, i_contracts: 3)
      thetas = [0.1, 0.25, 0.45, 0.7, 0.9]
      probs = [0.15, 0.25, 0.30, 0.20, 0.10]

      mu0 = (0...5).sum { |k| probs[k] * thetas[k] }
      s2_true = (0...5).sum { |k| probs[k] * thetas[k] * (1.0 - thetas[k]) }
      a_true = (0...5).sum { |k| probs[k] * ((thetas[k] - mu0)**2) }
      kappa = s2_true / a_true
      z_formula = n_per.to_f / (n_per.to_f + kappa)

      # Precompute binomial combinations C(n, x)
      binom = Array.new(n_per + 1, 1)
      (1..n_per).each do |k|
        binom[k] = binom[k - 1] * (n_per - k + 1) / k
      end

      # Compute E[(X_bar - mu)^2], E[(X_bar - mu)(mu0 - mu)], E[(mu0 - mu)^2]
      e_x_m2 = 0.0
      e_xm_m0 = 0.0
      e_m0_m2 = a_true
      5.times do |k|
        th = thetas[k]
        pk = probs[k]
        (0..n_per).each do |s|
          p_s = binom[s] * (th**s) * ((1.0 - th)**(n_per - s))
          xb = s.to_f / n_per.to_f
          e_x_m2 += pk * p_s * ((xb - th)**2)
          e_xm_m0 += pk * p_s * (xb - th) * (mu0 - th)
        end
      end

      # Quadratic MSE(z) = z^2 * (e_x_m2 - 2*e_xm_m0 + e_m0_m2) + 2*z*(e_xm_m0 - e_m0_m2) + e_m0_m2
      a_q = e_x_m2 - 2.0 * e_xm_m0 + e_m0_m2
      b_q = 2.0 * (e_xm_m0 - e_m0_m2)
      z_quad_min = -b_q / (2.0 * a_q)

      mse_fn = ->(z) { a_q * z * z + b_q * z + e_m0_m2 }
      z_golden, mse_golden = Special.golden_section_min(0.0, 1.0, tol: 1e-13, max_iter: 120, &mse_fn)

      # A3: exact unbiasedness of s2_hat and a_hat_raw over all (I) contracts with n_per Bernoulli draws
      # State for each contract: (s_i in 0..n_per) with marginal probability P(S = s_i)
      marg_p = Array.new(n_per + 1, 0.0)
      (0..n_per).each do |s|
        marg_p[s] = (0...5).sum { |k| probs[k] * binom[s] * (thetas[k]**s) * ((1.0 - thetas[k])**(n_per - s)) }
      end

      # Enumerate all (n_per+1)^i_contracts tuples (6^3 = 216 states for n_per=5, i_contracts=3)
      e_s2_hat = 0.0
      e_a_hat_raw = 0.0
      total_states = (n_per + 1)**i_contracts
      total_states.times do |idx|
        tmp = idx
        ss = Array.new(i_contracts)
        p_joint = 1.0
        i_contracts.times do |c|
          s_c = tmp % (n_per + 1)
          tmp /= (n_per + 1)
          ss[c] = s_c
          p_joint *= marg_p[s_c]
        end
        xbars = ss.map { |s| s.to_f / n_per.to_f }
        # Within-contract SS for Bernoulli: sum_j (X_ij - Xbar_i)^2 = s_i*(1 - Xbar_i)
        ss_w = 0.0
        i_contracts.times { |c| ss_w += ss[c] * (1.0 - xbars[c]) }
        s2_h = ss_w / (i_contracts * (n_per - 1)).to_f
        xbar_tot = xbars.sum / i_contracts.to_f
        ss_b = xbars.sum { |xb| n_per * ((xb - xbar_tot)**2) }
        c_w = (i_contracts * n_per).to_f - (i_contracts * (n_per * n_per)).to_f / (i_contracts * n_per).to_f
        a_h_raw = (ss_b - (i_contracts - 1) * s2_h) / c_w

        e_s2_hat += p_joint * s2_h
        e_a_hat_raw += p_joint * a_h_raw
      end

      {
        z_formula: z_formula,
        z_quad_min: z_quad_min,
        z_golden: z_golden,
        mse_formula: mse_fn.call(z_formula),
        mse_golden: mse_golden,
        e_s2_hat: e_s2_hat,
        s2_true: s2_true,
        e_a_hat_raw: e_a_hat_raw,
        a_true: a_true
      }
    end
  end
end
