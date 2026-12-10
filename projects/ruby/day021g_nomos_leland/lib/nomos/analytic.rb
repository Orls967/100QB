# frozen_string_literal: true

module Nomos
  module Analytic
    INV_SQRT2 = 1.0 / Math.sqrt(2.0)
    INV_SQRT2PI = 1.0 / Math.sqrt(2.0 * Math::PI)
    SQRT_2_OVER_PI = Math.sqrt(2.0 / Math::PI)

    module_function

    def norm_cdf(x)
      0.5 * Math.erfc(-x * INV_SQRT2)
    end

    def norm_pdf(x)
      INV_SQRT2PI * Math.exp(-0.5 * x * x)
    end

    def bs_call(s, k, r, sigma, t)
      return [s - k, 0.0].max if t <= 0.0

      sqrt_t = Math.sqrt(t)
      sig_sqrt_t = sigma * sqrt_t
      d1 = (Math.log(s / k) + (r + 0.5 * sigma * sigma) * t) / sig_sqrt_t
      d2 = d1 - sig_sqrt_t
      s * norm_cdf(d1) - k * Math.exp(-r * t) * norm_cdf(d2)
    end

    def bs_put(s, k, r, sigma, t)
      return [k - s, 0.0].max if t <= 0.0

      sqrt_t = Math.sqrt(t)
      sig_sqrt_t = sigma * sqrt_t
      d1 = (Math.log(s / k) + (r + 0.5 * sigma * sigma) * t) / sig_sqrt_t
      d2 = d1 - sig_sqrt_t
      k * Math.exp(-r * t) * norm_cdf(-d2) - s * norm_cdf(-d1)
    end

    def bs_delta_call(s, k, r, sigma, t)
      return (s > k ? 1.0 : 0.0) if t <= 0.0

      sqrt_t = Math.sqrt(t)
      d1 = (Math.log(s / k) + (r + 0.5 * sigma * sigma) * t) / (sigma * sqrt_t)
      norm_cdf(d1)
    end

    def bs_gamma(s, k, r, sigma, t)
      return 0.0 if t <= 0.0

      sqrt_t = Math.sqrt(t)
      sig_sqrt_t = sigma * sqrt_t
      d1 = (Math.log(s / k) + (r + 0.5 * sigma * sigma) * t) / sig_sqrt_t
      norm_pdf(d1) / (s * sig_sqrt_t)
    end

    def leland_number(k_rt, sigma, dt)
      SQRT_2_OVER_PI * (k_rt / (sigma * Math.sqrt(dt)))
    end

    def leland_sigma_short(k_rt, sigma, dt)
      le = leland_number(k_rt, sigma, dt)
      sigma * Math.sqrt(1.0 + le)
    end

    def leland_sigma_long(k_rt, sigma, dt)
      le = leland_number(k_rt, sigma, dt)
      return Float::NAN if le >= 1.0

      sigma * Math.sqrt(1.0 - le)
    end

    # Independent numerical integration over lognormal density E[e^(-rT) max(S_T - K, 0)]
    # splitting at z_kink so composite Simpson achieves < 1e-8 accuracy.
    def independent_call_quadrature(s0, k_strike, r, sigma_eff, t, n_sub: 400)
      sqrt_t = Math.sqrt(t)
      sig_sqrt_t = sigma_eff * sqrt_t
      drift = (r - 0.5 * sigma_eff * sigma_eff) * t
      disc = Math.exp(-r * t)
      z_kink = (Math.log(k_strike / s0) - drift) / sig_sqrt_t
      z_min = [z_kink, -10.0].max
      z_max = 10.0
      return 0.0 if z_min >= z_max

      n = n_sub.even? ? n_sub : n_sub + 1
      h = (z_max - z_min) / n
      sum = 0.0
      (0..n).each do |i|
        z = z_min + i * h
        st = s0 * Math.exp(drift + sig_sqrt_t * z)
        payoff = st > k_strike ? (st - k_strike) : 0.0
        w = (i.zero? || i == n) ? 1.0 : (i.odd? ? 4.0 : 2.0)
        sum += w * payoff * norm_pdf(z)
      end
      disc * (h / 3.0) * sum
    end
  end
end
