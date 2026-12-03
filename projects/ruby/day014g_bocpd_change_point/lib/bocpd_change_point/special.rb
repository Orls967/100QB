# frozen_string_literal: true

module BocpdChangePoint
  module Special
    INV_SQRT_2PI = 1.0 / Math.sqrt(2.0 * Math::PI)
    INV_SQRT_2 = 1.0 / Math.sqrt(2.0)
    LOG_2PI = Math.log(2.0 * Math::PI)

    module_function

    def lgamma(x)
      Math.lgamma(x).first
    end

    def log_add_exp(a, b)
      return b if a == -Float::INFINITY
      return a if b == -Float::INFINITY

      if a >= b
        a + Math.log1p(Math.exp(b - a))
      else
        b + Math.log1p(Math.exp(a - b))
      end
    end

    def log_sum_exp(arr)
      return -Float::INFINITY if arr.empty?

      m = arr.max
      return -Float::INFINITY if m == -Float::INFINITY

      s = 0.0
      arr.each { |v| s += Math.exp(v - m) unless v == -Float::INFINITY }
      m + Math.log(s)
    end

    def norm_pdf(x)
      INV_SQRT_2PI * Math.exp(-0.5 * x * x)
    end

    def norm_cdf(x)
      0.5 * Math.erfc(-x * INV_SQRT_2)
    end

    # Acklam's inverse normal CDF approximation
    def norm_ppf(p)
      raise ArgumentError, "p out of (0,1): #{p}" if p <= 0.0 || p >= 1.0

      a = [-3.969683028665376e+01, 2.209460984245205e+02, -2.759285104469687e+02,
           1.383577518672690e+02, -3.066479806614716e+01, 2.506628277459239e+00]
      b = [-5.447609879822406e+01, 1.615858368580409e+02, -1.556989798598866e+02,
           6.680131188771972e+01, -1.328068155288572e+01]
      c = [-7.784894002430293e-03, -3.223964580411365e-01, -2.400758277161838e+00,
           -2.549732539343734e+00, 4.374664141464968e+00, 2.938163982698783e+00]
      d = [7.784695709041462e-03, 3.224671290700398e-01, 2.445134137142996e+00,
           3.754408661907416e+00]

      plow = 0.02425
      phigh = 1.0 - plow

      if p < plow
        q = Math.sqrt(-2.0 * Math.log(p))
        (((((c[0] * q + c[1]) * q + c[2]) * q + c[3]) * q + c[4]) * q + c[5]) /
          ((((d[0] * q + d[1]) * q + d[2]) * q + d[3]) * q + 1.0)
      elsif p <= phigh
        q = p - 0.5
        r = q * q
        (((((a[0] * r + a[1]) * r + a[2]) * r + a[3]) * r + a[4]) * r + a[5]) * q /
          (((((b[0] * r + b[1]) * r + b[2]) * r + b[3]) * r + b[4]) * r + 1.0)
      else
        q = Math.sqrt(-2.0 * Math.log(1.0 - p))
        -(((((c[0] * q + c[1]) * q + c[2]) * q + c[3]) * q + c[4]) * q + c[5]) /
          ((((d[0] * q + d[1]) * q + d[2]) * q + d[3]) * q + 1.0)
      end
    end

    def student_t_logpdf(x, df, loc = 0.0, scale_sq = 1.0)
      z = x - loc
      half_np1 = 0.5 * (df + 1.0)
      half_n = 0.5 * df
      lgamma(half_np1) - lgamma(half_n) - 0.5 * Math.log(df * Math::PI * scale_sq) -
        half_np1 * Math.log1p((z * z) / (df * scale_sq))
    end
  end
end
