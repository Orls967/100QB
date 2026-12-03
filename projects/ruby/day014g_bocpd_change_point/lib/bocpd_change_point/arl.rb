# frozen_string_literal: true

module BocpdChangePoint
  module Arl
    SIEGMUND_RHO = 1.166

    module_function

    # Exact 1-sided CUSUM ARL via Brook-Evans / Nystrom integral equation with N-point Gauss-Legendre
    def brook_evans_onesided(h_c, k: 0.5, delta: 0.0, n_quad: 64)
      nodes, weights = Quad.gauss_legendre(n_quad, 0.0, h_c)
      dim = n_quad + 1
      a_mat = Array.new(dim) { Array.new(dim, 0.0) }
      b_vec = Array.new(dim, 1.0)

      # Row 0: s = 0
      a_mat[0][0] = 1.0 - Special.norm_cdf(k - delta)
      n_quad.times do |j|
        a_mat[0][j + 1] = -weights[j] * Special.norm_pdf(nodes[j] + k - delta)
      end

      # Rows 1..N: s = nodes[i]
      n_quad.times do |i|
        si = nodes[i]
        row = i + 1
        a_mat[row][0] = -Special.norm_cdf(k - si - delta)
        n_quad.times do |j|
          a_mat[row][j + 1] = (i == j ? 1.0 : 0.0) - weights[j] * Special.norm_pdf(nodes[j] - si + k - delta)
        end
      end

      sol = Quad.linear_solve(a_mat, b_vec)
      sol[0]
    end

    # Two-sided CUSUM ARL approximation from independent one-sided rates: 1/ARL2 = 1/ARL+(delta) + 1/ARL+(-delta)
    def brook_evans_twosided(h_c, k: 0.5, delta: 0.0, n_quad: 32)
      arl_pos = brook_evans_onesided(h_c, k: k, delta: delta, n_quad: n_quad)
      if delta.zero?
        0.5 * arl_pos
      else
        arl_neg = brook_evans_onesided(h_c, k: k, delta: -delta, n_quad: n_quad)
        1.0 / ((1.0 / arl_pos) + (1.0 / arl_neg))
      end
    end

    # Siegmund (1985) corrected Brownian motion approximation for one-sided CUSUM ARL
    def siegmund_onesided(h_c, k: 0.5, delta: 0.0)
      b = h_c + SIEGMUND_RHO
      mu = delta - k
      return b * b if mu.abs < 1e-12

      (Math.exp(-2.0 * mu * b) + 2.0 * mu * b - 1.0) / (2.0 * mu * mu)
    end

    # Bisection root-finder for two-sided CUSUM threshold h_c matching target ARL0
    def calibrate_cusum_threshold(target_arl0, k: 0.5, n_quad: 32, tol: 1e-8)
      lo = 0.5
      hi = 15.0
      hi *= 1.5 while brook_evans_twosided(hi, k: k, delta: 0.0, n_quad: n_quad) < target_arl0

      100.times do
        mid = 0.5 * (lo + hi)
        val = brook_evans_twosided(mid, k: k, delta: 0.0, n_quad: n_quad)
        if val < target_arl0
          lo = mid
        else
          hi = mid
        end
        break if (hi - lo) <= tol
      end
      0.5 * (lo + hi)
    end
  end
end
