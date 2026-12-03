# frozen_string_literal: true

module BocpdChangePoint
  module Stats
    module_function

    def mean(xs)
      return 0.0 if xs.empty?

      s = 0.0
      xs.each { |x| s += x }
      s / xs.size
    end

    def variance(xs)
      n = xs.size
      return 0.0 if n < 2

      m = mean(xs)
      ss = 0.0
      xs.each do |x|
        d = x - m
        ss += d * d
      end
      ss / (n - 1)
    end

    def sd(xs)
      Math.sqrt(variance(xs))
    end

    def se(xs)
      n = xs.size
      return 0.0 if n < 2

      sd(xs) / Math.sqrt(n)
    end

    def median_mad(xs)
      return [0.0, 0.0] if xs.empty?

      sorted = xs.sort
      n = sorted.size
      med = n.odd? ? sorted[n / 2] : 0.5 * (sorted[n / 2 - 1] + sorted[n / 2])
      devs = sorted.map { |x| (x - med).abs }.sort
      mad = n.odd? ? devs[n / 2] : 0.5 * (devs[n / 2 - 1] + devs[n / 2])
      [med, mad]
    end

    def paired_stats(xs, ys, se_floor: 1e-12)
      n = xs.size
      raise ArgumentError, 'Length mismatch' unless n == ys.size

      diffs = Array.new(n) { |i| xs[i].to_f - ys[i].to_f }
      m = mean(diffs)
      s = sd(diffs)
      se_val = s / Math.sqrt(n)
      if se_val < se_floor
        return {
          mean: m,
          sd: s,
          se: se_val,
          t: 0.0,
          d: 0.0,
          status: 'hampa',
          reason: 'deterministic by construction (se < floor)'
        }
      end

      t_val = m / se_val
      d_val = m / s
      hampa = t_val.abs > 1000.0 || d_val.abs > 50.0
      {
        mean: m,
        sd: s,
        se: se_val,
        t: t_val,
        d: d_val,
        status: hampa ? 'hampa' : 'ok'
      }
    end
  end
end
