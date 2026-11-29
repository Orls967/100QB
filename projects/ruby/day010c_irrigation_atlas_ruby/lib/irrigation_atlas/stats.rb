# frozen_string_literal: true

require 'zlib'

module IrrigationAtlas
  # Exact descriptive statistics, 95% CIs, Jain & Gini allocation/yield equity indices,
  # FNV-1a 64-bit checksums, and Zlib roundtrip checks.
  module Stats
    FNV_OFFSET = 0xcbf29ce484222325
    FNV_PRIME  = 0x100000001b3
    MASK64     = 0xffffffffffffffff

    module_function

    def mean(xs)
      return 0.0 if xs.empty?

      xs.sum(0.0) / xs.length
    end

    def variance(xs)
      n = xs.length
      return 0.0 if n < 2

      m = mean(xs)
      xs.sum(0.0) { |x| (x - m) * (x - m) } / (n - 1)
    end

    def sd(xs)
      Math.sqrt(variance(xs))
    end

    def se_iid(xs)
      n = xs.length
      return 0.0 if n < 2

      sd(xs) / Math.sqrt(n)
    end

    def ci95(xs)
      m = mean(xs)
      se = se_iid(xs)
      hw = 1.96 * se
      { mean: m, se: se, lo: m - hw, hi: m + hw, half_width: hw }
    end

    def quantile(sorted_xs, q)
      n = sorted_xs.length
      return 0.0 if n.zero?
      return sorted_xs[0].to_f if n == 1

      pos = q * (n - 1)
      lo = pos.floor
      hi = pos.ceil
      frac = pos - lo
      sorted_xs[lo] * (1.0 - frac) + sorted_xs[hi] * frac
    end

    def median_iqr(xs)
      return [0.0, 0.0] if xs.empty?

      s = xs.sort
      [quantile(s, 0.5), quantile(s, 0.75) - quantile(s, 0.25)]
    end

    # Jain Fairness Index in [1/K, 1.0]: J = (sum x)^2 / (K * sum x^2).
    def jain_equity(vals)
      k = vals.length
      return 1.0 if k.zero?

      s1 = vals.sum(0.0)
      return 1.0 if s1 <= 1e-12

      s2 = vals.sum(0.0) { |v| v * v }
      s2 > 1e-30 ? (s1 * s1) / (k * s2) : 1.0
    end

    # Normalized Gini coefficient in [0, (K-1)/K].
    def gini_coeff(vals)
      k = vals.length
      return 0.0 if k <= 1

      tot = vals.sum(0.0)
      return 0.0 if tot <= 1e-12

      pair_diff = 0.0
      k.times { |i| k.times { |j| pair_diff += (vals[i] - vals[j]).abs } }
      pair_diff / (2.0 * k * tot)
    end

    def pearson_corr(xs, ys)
      n = xs.length
      return 0.0 if n < 2

      mx = mean(xs); my = mean(ys)
      sxx = 0.0; syy = 0.0; sxy = 0.0
      n.times do |i|
        dx = xs[i] - mx; dy = ys[i] - my
        sxx += dx * dx; syy += dy * dy; sxy += dx * dy
      end
      den = Math.sqrt(sxx * syy)
      den > 1e-30 ? (sxy / den) : 0.0
    end

    def fnv1a_bytes(str, init = FNV_OFFSET)
      h = init
      str.each_byte { |b| h = ((h ^ b) * FNV_PRIME) & MASK64 }
      h
    end

    def fnv1a_hex(str)
      format('%016x', fnv1a_bytes(str))
    end

    def zlib_roundtrip_check(raw_str)
      raw = raw_str.b
      comp = Zlib::Deflate.deflate(raw, Zlib::DEFAULT_COMPRESSION)
      decomp = Zlib::Inflate.inflate(comp)
      {
        raw_bytes: raw.bytesize,
        comp_bytes: comp.bytesize,
        ratio: raw.bytesize.positive? ? (comp.bytesize.to_f / raw.bytesize) : 0.0,
        exact_roundtrip: (decomp == raw)
      }
    end
  end
end
