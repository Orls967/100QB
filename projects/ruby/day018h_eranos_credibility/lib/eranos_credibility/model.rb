# frozen_string_literal: true

module EranosCredibility
  module Model
    F3_PARAMS = {
      lambda0: 1.4,
      gamma_f: 0.45,
      mu_s: 0.20,
      gamma_s: 0.35,
      sigma_s: 0.55
    }.freeze

    # Exact structural parameters (mu0, s2, a, kappa) for F3 given latent U ~ N(0,1)
    # Using MGF of Normal: E[exp(c*U)] = exp(0.5*c^2)
    def self.f3_structural_params(gamma_f: F3_PARAMS[:gamma_f], gamma_s: F3_PARAMS[:gamma_s],
                                  lambda0: F3_PARAMS[:lambda0], mu_s: F3_PARAMS[:mu_s],
                                  sigma_s: F3_PARAMS[:sigma_s])
      c1 = gamma_f + gamma_s
      e_s = Math.exp(mu_s + 0.5 * sigma_s * sigma_s)
      e_s2 = Math.exp(2.0 * mu_s + 2.0 * sigma_s * sigma_s)
      mu0 = lambda0 * e_s * Math.exp(0.5 * c1 * c1)
      e_mu2 = (lambda0 * e_s)**2 * Math.exp(2.0 * c1 * c1)
      a_val = e_mu2 - mu0 * mu0
      c2 = gamma_f + 2.0 * gamma_s
      s2_val = lambda0 * e_s2 * Math.exp(0.5 * c2 * c2)
      { mu0: mu0, s2: s2_val, a: a_val, kappa: s2_val / a_val }
    end

    def self.generate_weights(i_cnt, n_per, cv_w, rng)
      weights = Array.new(i_cnt)
      if cv_w <= 1e-12
        i_cnt.times { |i| weights[i] = Array.new(n_per, 1.0) }
      else
        # Gamma weights with mean 1.0 and CV = cv_w => shape = 1 / cv_w^2, scale = cv_w^2
        shape = 1.0 / (cv_w * cv_w)
        scale = cv_w * cv_w
        i_cnt.times do |i|
          weights[i] = Array.new(n_per) { [rng.gamma(shape, scale), 0.05].max }
        end
      end
      weights
    end

    def self.simulate_portfolio(family:, i_cnt:, n_per:, cv_w:, kappa:, rng:)
      weights = generate_weights(i_cnt, n_per, cv_w, rng)
      x_mat = Array.new(i_cnt)
      true_mu = Array.new(i_cnt, 0.0)
      f3_stats = nil

      case family
      when :f1
        mu0 = 10.0
        s2 = 4.0
        a_val = s2 / kappa
        sd_mu = Math.sqrt(a_val)
        sd_s = Math.sqrt(s2)
        i_cnt.times do |i|
          mu_i = rng.normal(mu0, sd_mu)
          true_mu[i] = mu_i
          x_mat[i] = Array.new(n_per) { |j| rng.normal(mu_i, sd_s / Math.sqrt(weights[i][j])) }
        end
        { family: :f1, weights: weights, x: x_mat, true_mu: true_mu, mu0: mu0, s2: s2, a: a_val, kappa: kappa }
      when :f2
        mu0 = 2.5
        s2 = mu0
        a_val = s2 / kappa
        alpha = mu0 * kappa
        beta = kappa
        i_cnt.times do |i|
          theta_i = rng.gamma(alpha, 1.0 / beta)
          true_mu[i] = theta_i
          x_mat[i] = Array.new(n_per) do |j|
            w = weights[i][j]
            rng.poisson(w * theta_i).to_f / w
          end
        end
        { family: :f2, weights: weights, x: x_mat, true_mu: true_mu, mu0: mu0, s2: s2, a: a_val, kappa: kappa,
          alpha: alpha, beta: beta }
      when :f3
        # Scale gamma_f/gamma_s slightly by target kappa via a_scale so kappa varies meaningfully
        # Base kappa is ~1.16; scale gamma_f and gamma_s to match requested kappa roughly while preserving nonlinearity
        scale_g = case kappa
                  when 0.5 then 1.35
                  when 2.0 then 0.85
                  else 0.45
                  end
        gf = F3_PARAMS[:gamma_f] * scale_g
        gs = F3_PARAMS[:gamma_s] * scale_g
        l0 = F3_PARAMS[:lambda0]
        ms = F3_PARAMS[:mu_s]
        ss = F3_PARAMS[:sigma_s]
        sp = f3_structural_params(gamma_f: gf, gamma_s: gs, lambda0: l0, mu_s: ms, sigma_s: ss)
        e_sev_base = Math.exp(ms + 0.5 * ss * ss)

        f3_stats = Array.new(i_cnt)
        i_cnt.times do |i|
          u_i = rng.normal(0.0, 1.0)
          lam_i = l0 * Math.exp(gf * u_i)
          mu_sev_i = ms + gs * u_i
          true_mu[i] = lam_i * Math.exp(mu_sev_i + 0.5 * ss * ss)

          n_tot = 0
          sum_log_y = 0.0
          sum_log_y2 = 0.0
          x_mat[i] = Array.new(n_per) do |j|
            w = weights[i][j]
            n_ij = rng.poisson(w * lam_i)
            n_tot += n_ij
            agg = 0.0
            n_ij.times do
              ly = rng.normal(mu_sev_i, ss)
              sum_log_y += ly
              sum_log_y2 += ly * ly
              agg += Math.exp(ly)
            end
            agg / w
          end
          f3_stats[i] = [n_tot, sum_log_y, sum_log_y2]
        end
        { family: :f3, weights: weights, x: x_mat, true_mu: true_mu, mu0: sp[:mu0], s2: sp[:s2], a: sp[:a],
          kappa: sp[:kappa], f3_stats: f3_stats, gf: gf, gs: gs, l0: l0, ms: ms, ss: ss,
          e_sev_base: e_sev_base }
      else
        raise ArgumentError, "Unknown family #{family}"
      end
    end
  end
end
