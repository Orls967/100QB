# frozen_string_literal: true

module BocpdChangePoint
  # Normal-Inverse-Gamma conjugate model for Gaussian with unknown mean and variance
  class NigModel
    attr_reader :mu0, :kappa0, :alpha0, :beta0

    def initialize(mu0: 0.0, kappa0: 0.1, alpha0: 2.0, beta0: 2.0)
      @mu0 = mu0.to_f
      @kappa0 = kappa0.to_f
      @alpha0 = alpha0.to_f
      @beta0 = beta0.to_f
      @lg_alpha0 = Special.lgamma(@alpha0)
      @a0_log_b0 = @alpha0 * Math.log(@beta0)
    end

    def init_state
      [@mu0, @kappa0, @alpha0, @beta0]
    end

    def update_state(state, x)
      mu, kappa, alpha, beta = state
      kappa_new = kappa + 1.0
      dx = x - mu
      mu_new = (kappa * mu + x) / kappa_new
      alpha_new = alpha + 0.5
      beta_new = beta + 0.5 * (kappa / kappa_new) * dx * dx
      [mu_new, kappa_new, alpha_new, beta_new]
    end

    def log_predictive(x, state)
      mu, kappa, alpha, beta = state
      scale_sq = (beta * (kappa + 1.0)) / (alpha * kappa)
      Special.student_t_logpdf(x, 2.0 * alpha, mu, scale_sq)
    end

    def log_marginal(xs)
      n = xs.size
      return 0.0 if n.zero?

      sum_x = 0.0
      xs.each { |x| sum_x += x }
      mean = sum_x / n
      ss = 0.0
      xs.each do |x|
        d = x - mean
        ss += d * d
      end
      kappa_n = @kappa0 + n
      alpha_n = @alpha0 + 0.5 * n
      dm = mean - @mu0
      beta_n = @beta0 + 0.5 * ss + 0.5 * (@kappa0 * n / kappa_n) * dm * dm

      Special.lgamma(alpha_n) - @lg_alpha0 + @a0_log_b0 - alpha_n * Math.log(beta_n) +
        0.5 * Math.log(@kappa0 / kappa_n) - 0.5 * n * Special::LOG_2PI
    end

    # Independent 2D Gauss-Legendre quadrature over (mu, u = log(sigma^2))
    def log_marginal_quad2d(xs, nx: 32, ny: 32, u_min: -2.5, u_max: 7.0)
      n = xs.size
      return 0.0 if n.zero?

      c_prior = @a0_log_b0 - @lg_alpha0 + 0.5 * Math.log(@kappa0) - 0.5 * (n + 1) * Special::LOG_2PI
      sum_x = 0.0
      sum_x2 = 0.0
      xs.each do |x|
        sum_x += x
        sum_x2 += x * x
      end
      mean_x = sum_x / n
      half_w = 6.0

      log_vals = []
      mus, w_mu = Quad.gauss_legendre(nx, mean_x - half_w, mean_x + half_w)
      us, w_u = Quad.gauss_legendre(ny, u_min, u_max)

      nx.times do |i|
        mu = mus[i]
        dm = mu - @mu0
        sse = sum_x2 - 2.0 * mu * sum_x + n * mu * mu
        quad_term = @beta0 + 0.5 * (@kappa0 * dm * dm + sse)
        log_w_mu = Math.log(w_mu[i])

        ny.times do |j|
          u = us[j]
          inv_s2 = Math.exp(-u)
          log_f = c_prior + (-@alpha0 - 0.5 * (n + 1)) * u - quad_term * inv_s2
          log_vals << (log_f + log_w_mu + Math.log(w_u[j]))
        end
      end

      Special.log_sum_exp(log_vals)
    end

    def scaled(a, b)
      NigModel.new(mu0: a * @mu0 + b, kappa0: @kappa0, alpha0: @alpha0, beta0: a * a * @beta0)
    end
  end

  # Gaussian with known variance sigma^2 and Normal prior N(mu0, tau0^2)
  class NormalKnownVarModel
    attr_reader :mu0, :tau0_sq, :sigma_sq

    def initialize(mu0: 0.0, tau0_sq: 4.0, sigma_sq: 1.0)
      @mu0 = mu0.to_f
      @tau0_sq = tau0_sq.to_f
      @sigma_sq = sigma_sq.to_f
    end

    def init_state
      [@mu0, 1.0 / @tau0_sq]
    end

    def update_state(state, x)
      mu, prec = state
      prec_obs = 1.0 / @sigma_sq
      prec_new = prec + prec_obs
      mu_new = (prec * mu + prec_obs * x) / prec_new
      [mu_new, prec_new]
    end

    def log_predictive(x, state)
      mu, prec = state
      var_pred = @sigma_sq + 1.0 / prec
      d = x - mu
      -0.5 * (Special::LOG_2PI + Math.log(var_pred) + d * d / var_pred)
    end

    def log_marginal(xs)
      n = xs.size
      return 0.0 if n.zero?

      sum_x = 0.0
      xs.each { |x| sum_x += x }
      mean = sum_x / n
      ss = 0.0
      xs.each do |x|
        d = x - mean
        ss += d * d
      end
      prec0 = 1.0 / @tau0_sq
      prec_n = prec0 + n / @sigma_sq
      dm = mean - @mu0
      -0.5 * n * Special::LOG_2PI - 0.5 * n * Math.log(@sigma_sq) +
        0.5 * Math.log(prec0 / prec_n) - 0.5 * ss / @sigma_sq -
        0.5 * (prec0 * n / @sigma_sq / prec_n) * dm * dm
    end
  end

  # Poisson-Gamma conjugate model for count data
  class PoissonGammaModel
    attr_reader :a0, :b0

    def initialize(a0: 2.0, b0: 1.0)
      @a0 = a0.to_f
      @b0 = b0.to_f
      @lg_a0 = Special.lgamma(@a0)
      @a0_log_b0 = @a0 * Math.log(@b0)
    end

    def init_state
      [@a0, @b0]
    end

    def update_state(state, x)
      a, b = state
      [a + x, b + 1.0]
    end

    def log_predictive(x, state)
      a, b = state
      Special.lgamma(a + x) - Special.lgamma(a) - Special.lgamma(x + 1.0) +
        a * Math.log(b / (b + 1.0)) + x * Math.log(1.0 / (b + 1.0))
    end

    def log_marginal(xs)
      n = xs.size
      return 0.0 if n.zero?

      sum_x = 0.0
      sum_lg_x1 = 0.0
      xs.each do |x|
        sum_x += x
        sum_lg_x1 += Special.lgamma(x + 1.0)
      end
      an = @a0 + sum_x
      bn = @b0 + n
      Special.lgamma(an) - @lg_a0 + @a0_log_b0 - an * Math.log(bn) - sum_lg_x1
    end
  end

  # Robust Student-t likelihood (online IRLS/EM-weighted NIG with fixed nu_r)
  class StudentTRobustModel
    attr_reader :mu0, :kappa0, :alpha0, :beta0, :nu_r

    def initialize(mu0: 0.0, kappa0: 0.1, alpha0: 2.0, beta0: 2.0, nu_r: 4.0)
      @mu0 = mu0.to_f
      @kappa0 = kappa0.to_f
      @alpha0 = alpha0.to_f
      @beta0 = beta0.to_f
      @nu_r = nu_r.to_f
    end

    def init_state
      [@mu0, @kappa0, @alpha0, @beta0]
    end

    def update_state(state, x)
      mu, kappa, alpha, beta = state
      s2 = beta / alpha
      d = x - mu
      w = (@nu_r + 1.0) / (@nu_r + (d * d) / s2)
      kappa_new = kappa + w
      mu_new = (kappa * mu + w * x) / kappa_new
      alpha_new = alpha + 0.5
      beta_new = beta + 0.5 * (kappa * w / kappa_new) * d * d
      [mu_new, kappa_new, alpha_new, beta_new]
    end

    def log_predictive(x, state)
      mu, kappa, alpha, beta = state
      scale_sq = (beta * (kappa + 1.0)) / (alpha * kappa)
      Special.student_t_logpdf(x, @nu_r, mu, scale_sq)
    end
  end

  # Flat likelihood model for A4 (prior-without-data exact geometric check)
  class FlatLikelihoodModel
    def init_state
      nil
    end

    def update_state(_state, _x)
      nil
    end

    def log_predictive(_x, _state)
      0.0
    end

    def log_marginal(_xs)
      0.0
    end
  end
end
