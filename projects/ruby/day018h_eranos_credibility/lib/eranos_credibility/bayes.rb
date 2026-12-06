# frozen_string_literal: true

module EranosCredibility
  module Bayes
    def self.f1_posterior_mean(w_dot, x_bar, mu0, s2, a_val)
      return mu0 if a_val <= 0.0

      kappa = s2 / a_val
      z = w_dot / (w_dot + kappa)
      z * x_bar + (1.0 - z) * mu0
    end

    def self.f2_posterior_mean(w_dot, n_tot, alpha, beta)
      (alpha + n_tot) / (beta + w_dot)
    end

    def self.f3_posterior_mean_quad(w_dot, stat_i, nodes, weights, gf:, gs:, l0:, ms:, ss:, e_sev_base:)
      n_tot, sum_ly, sum_ly2 = stat_i
      inv_2ss2 = 1.0 / (2.0 * ss * ss)

      log_integrand = Array.new(nodes.length)
      max_lp = -Float::INFINITY
      nodes.length.times do |k|
        u = nodes[k]
        lam_u = l0 * Math.exp(gf * u)
        mu_u = ms + gs * u
        ll = n_tot * gf * u - w_dot * lam_u
        if n_tot > 0
          ll -= (sum_ly2 - 2.0 * mu_u * sum_ly + n_tot * mu_u * mu_u) * inv_2ss2
        end
        log_integrand[k] = ll
        max_lp = ll if ll > max_lp
      end

      num = 0.0
      den = 0.0
      nodes.length.times do |k|
        u = nodes[k]
        w_post = weights[k] * Math.exp(log_integrand[k] - max_lp)
        mu_true_u = l0 * e_sev_base * Math.exp((gf + gs) * u)
        num += w_post * mu_true_u
        den += w_post
      end
      den > 0.0 ? (num / den) : (l0 * e_sev_base)
    end
  end
end
