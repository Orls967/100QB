# frozen_string_literal: true

require 'zlib'

module UrbanFloodAtlas
  # Statistical metrics, inter-district equity indices, FNV-1a hashing, and Zlib checks.
  module Stats
    FNV_OFFSET = 14_695_981_039_346_656_037
    FNV_PRIME = 1_099_511_628_211
    MASK64 = 0xFFFFFFFFFFFFFFFF

    module_function

    def mean(xs)
      xs.empty? ? 0.0 : xs.sum(0.0) / xs.length
    end

    def variance(xs)
      n = xs.length
      return 0.0 if n <= 1

      m = mean(xs)
      xs.sum(0.0) { |x| (x - m) * (x - m) } / (n - 1)
    end

    def sd(xs)
      Math.sqrt(variance(xs))
    end

    def se_iid(xs)
      xs.length <= 1 ? 0.0 : Math.sqrt(variance(xs) / xs.length)
    end

    def ci95(xs)
      m = mean(xs)
      se = se_iid(xs)
      hw = 1.96 * se
      { mean: m, se: se, lo: m - hw, hi: m + hw, half_width: hw }
    end

    def quantile(sorted_xs, q)
      return 0.0 if sorted_xs.empty?
      return sorted_xs.first if sorted_xs.length == 1

      pos = q * (sorted_xs.length - 1)
      lo = pos.floor
      hi = [lo + 1, sorted_xs.length - 1].min
      frac = pos - lo
      sorted_xs[lo] * (1.0 - frac) + sorted_xs[hi] * frac
    end

    def median_iqr(xs)
      return [0.0, 0.0] if xs.empty?

      s = xs.sort
      [quantile(s, 0.5), quantile(s, 0.75) - quantile(s, 0.25)]
    end

    # Jain Fairness Index on non-negative district burden vector d[0..K-1]:
    # J = (sum d)^2 / (K * sum d^2), equal to 1.0 when uniform and 1/K when maximally concentrated.
    def jain_equity(vals)
      k = vals.length
      return 1.0 if k.zero?

      s1 = vals.sum(0.0)
      return 1.0 if s1 <= 1e-12

      s2 = vals.sum(0.0) { |v| v * v }
      s2 > 1e-30 ? (s1 * s1) / (k * s2) : 1.0
    end

    # Normalized Gini disparity across districts in [0, (K-1)/K] (0 = perfectly equal).
    def district_gini(vals)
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
