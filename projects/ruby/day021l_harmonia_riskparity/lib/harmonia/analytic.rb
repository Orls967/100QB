# frozen_string_literal: true

module Harmonia
  module Analytic
    module_function

    def cholesky(mat)
      n = mat.length
      l = Array.new(n) { Array.new(n, 0.0) }
      n.times do |i|
        (0..i).each do |j|
          sum = mat[i][j]
          j.times { |k| sum -= l[i][k] * l[j][k] }
          if i == j
            raise ArgumentError, "Matrix is not SPD at #{i}: #{sum}" if sum <= 0.0

            l[i][j] = Math.sqrt(sum)
          else
            l[i][j] = sum / l[j][j]
          end
        end
      end
      l
    end

    def cholesky_solve(mat, rhs)
      n = mat.length
      l = cholesky(mat)
      y = Array.new(n, 0.0)
      n.times do |i|
        sum = rhs[i]
        i.times { |k| sum -= l[i][k] * y[k] }
        y[i] = sum / l[i][i]
      end
      x = Array.new(n, 0.0)
      (n - 1).downto(0) do |i|
        sum = y[i]
        ((i + 1)...n).each { |k| sum -= l[k][i] * x[k] }
        x[i] = sum / l[i][i]
      end
      x
    end

    def mat_vec(mat, v)
      n = mat.length
      Array.new(n) do |i|
        s = 0.0
        row = mat[i]
        n.times { |j| s += row[j] * v[j] }
        s
      end
    end

    def quad_form(mat, w)
      sw = mat_vec(mat, w)
      s = 0.0
      w.each_index { |i| s += w[i] * sw[i] }
      s
    end

    def risk_contributions(sigma, w)
      sw = mat_vec(sigma, w)
      var = 0.0
      w.each_index { |i| var += w[i] * sw[i] }
      w.each_index.map { |i| (w[i] * sw[i]) / var }
    end

    def rc_max_dev(sigma, w)
      rc = risk_contributions(sigma, w)
      target = 1.0 / w.length
      rc.map { |r| (r - target).abs }.max
    end

    def hhi(w)
      w.sum { |wi| wi * wi }
    end

    def l1_dist(a, b)
      s = 0.0
      a.each_index { |i| s += (a[i] - b[i]).abs }
      s
    end

    def linf_dist(a, b)
      m = 0.0
      a.each_index do |i|
        d = (a[i] - b[i]).abs
        m = d if d > m
      end
      m
    end

    def weights_ew(n)
      Array.new(n, 1.0 / n)
    end

    def weights_ivol(sigma)
      n = sigma.length
      inv_vol = Array.new(n) { |i| 1.0 / Math.sqrt(sigma[i][i]) }
      tot = inv_vol.sum
      inv_vol.map { |v| v / tot }
    end

    def weights_gmv(sigma)
      n = sigma.length
      ones = Array.new(n, 1.0)
      raw = cholesky_solve(sigma, ones)
      tot = raw.sum
      raw.map { |v| v / tot }
    end

    def build_covariance(structure, n)
      case structure
      when "BLOCK_ASYM"
        half = n / 2
        vols = Array.new(n) { |i| 0.08 + (0.27 * i) / [n - 1, 1].max }
        Array.new(n) do |i|
          Array.new(n) do |j|
            if i == j
              vols[i] * vols[i]
            else
              same_block = (i < half) == (j < half)
              rho = same_block ? 0.70 : 0.15
              vols[i] * vols[j] * rho
            end
          end
        end
      when "FACTOR_HET"
        sigma_m = 0.18
        betas = Array.new(n) { |i| 0.5 + (1.3 * i) / [n - 1, 1].max }
        psis = Array.new(n) { |i| 0.08 + (0.20 * (n - 1 - i)) / [n - 1, 1].max }
        Array.new(n) do |i|
          Array.new(n) do |j|
            cov = (sigma_m * sigma_m) * betas[i] * betas[j]
            cov += psis[i] * psis[i] if i == j
            cov
          end
        end
      when "ISO_PLB"
        s0_sq = 0.20 * 0.20
        Array.new(n) { |i| Array.new(n) { |j| i == j ? s0_sq : 0.0 } }
      else
        raise ArgumentError, "Unknown structure: #{structure}"
      end
    end

    def build_uniform_corr(vols, rho)
      n = vols.length
      Array.new(n) do |i|
        Array.new(n) do |j|
          i == j ? vols[i] * vols[i] : vols[i] * vols[j] * rho
        end
      end
    end

    def generate_sample_cov(chol_l, t_obs, rng)
      n = chol_l.length
      x = Array.new(t_obs) do
        z = Array.new(n) { rng.next_normal }
        Array.new(n) do |i|
          s = 0.0
          row = chol_l[i]
          (0..i).each { |k| s += row[k] * z[k] }
          s
        end
      end
      means = Array.new(n, 0.0)
      x.each do |row|
        n.times { |j| means[j] += row[j] }
      end
      n.times { |j| means[j] /= t_obs }

      s_hat = Array.new(n) { Array.new(n, 0.0) }
      x.each do |row|
        n.times do |i|
          di = row[i] - means[i]
          (0..i).each do |j|
            s_hat[i][j] += di * (row[j] - means[j])
          end
        end
      end
      denom = (t_obs - 1).to_f
      n.times do |i|
        (0..i).each do |j|
          v = s_hat[i][j] / denom
          s_hat[i][j] = v
          s_hat[j][i] = v
        end
      end
      s_hat
    end
  end
end
