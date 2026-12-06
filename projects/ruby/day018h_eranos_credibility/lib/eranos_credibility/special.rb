# frozen_string_literal: true

module EranosCredibility
  module Special
    PHI = (Math.sqrt(5.0) - 1.0) / 2.0

    def self.golden_section_min(a, b, tol: 1e-12, max_iter: 120)
      x1 = b - PHI * (b - a)
      x2 = a + PHI * (b - a)
      f1 = yield(x1)
      f2 = yield(x2)
      max_iter.times do
        break if (b - a).abs < tol
        break if f1 == f2 && (b - a).abs < 1e-6

        if f1 < f2
          b = x2
          x2 = x1
          f2 = f1
          x1 = b - PHI * (b - a)
          f1 = yield(x1)
        else
          a = x1
          x1 = x2
          f1 = f2
          x2 = a + PHI * (b - a)
          f2 = yield(x2)
        end
      end
      x_mid = 0.5 * (a + b)
      [x_mid, yield(x_mid)]
    end

    def self.mean_se(arr)
      n = arr.length
      return [0.0, 1e-12] if n.zero?

      m = arr.sum / n.to_f
      return [m, 1e-12] if n < 2

      var = arr.sum { |v| (v - m) * (v - m) } / (n - 1).to_f
      se = Math.sqrt(var / n.to_f)
      [m, [se, 1e-12].max]
    end

    def self.paired_t_and_d(ctrl, treat)
      n = [ctrl.length, treat.length].min
      return [0.0, 1e-12, 0.0, 0.0] if n < 2

      diffs = Array.new(n) { |i| treat[i] - ctrl[i] }
      md, se = mean_se(diffs)
      t_stat = md / se
      _, sc = mean_se(ctrl)
      _, st = mean_se(treat)
      sd_c = sc * Math.sqrt(n.to_f)
      sd_t = st * Math.sqrt(n.to_f)
      pooled = Math.sqrt(0.5 * (sd_c * sd_c + sd_t * sd_t))
      pooled = 1e-12 if pooled < 1e-12
      [md, se, t_stat, md / pooled]
    end
  end
end
