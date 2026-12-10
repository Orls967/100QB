# frozen_string_literal: true

module Nomos
  module Metrics
    module_function

    def mean(arr)
      return 0.0 if arr.empty?

      arr.sum(0.0) / arr.size
    end

    def mean_sd_se(arr)
      n = arr.size
      return [0.0, 0.0, 0.0] if n.zero?

      m = mean(arr)
      return [m, 0.0, 0.0] if n < 2

      ss = arr.sum(0.0) { |x| (x - m) * (x - m) }
      sd = Math.sqrt(ss / (n - 1))
      [m, sd, sd / Math.sqrt(n)]
    end

    def distribution_summary(arr)
      n = arr.size
      sorted = arr.sort
      m, sd, _ = mean_sd_se(sorted)
      skew = 0.0
      if sd > 0.0 && n >= 3
        m3 = sorted.sum(0.0) { |x| ((x - m) / sd)**3 } / n
        skew = m3
      end

      quantile = lambda do |q|
        idx = q * (n - 1)
        lo = idx.floor
        hi = idx.ceil
        return sorted[lo] if lo == hi

        sorted[lo] + (idx - lo) * (sorted[hi] - sorted[lo])
      end

      tail_count = [(0.05 * n).ceil, 1].max
      cvar5 = sorted.first(tail_count).sum(0.0) / tail_count

      {
        mean: m,
        sd: sd,
        skewness: skew,
        p5: quantile.call(0.05),
        p50: quantile.call(0.50),
        p95: quantile.call(0.95),
        cvar5: cvar5
      }
    end

    def paired_t(a, b)
      diff = a.zip(b).map { |x, y| x - y }
      m, sd, se = mean_sd_se(diff)
      t_stat = se > 0.0 ? (m / se) : 0.0
      cohen_d = sd > 0.0 ? (m / sd) : 0.0
      [m, se, t_stat, cohen_d]
    end

    def ols_log_slope(xs, ys)
      pairs = xs.zip(ys).select { |x, y| x > 0.0 && y > 0.0 }
      return 0.0 if pairs.size < 2

      lxs = pairs.map { |x, _| Math.log(x) }
      lys = pairs.map { |_, y| Math.log(y) }
      mx = mean(lxs)
      my = mean(lys)
      num = 0.0
      den = 0.0
      lxs.each_index do |i|
        dx = lxs[i] - mx
        dy = lys[i] - my
        num += dx * dy
        den += dx * dx
      end
      den > 0.0 ? (num / den) : 0.0
    end
  end
end
