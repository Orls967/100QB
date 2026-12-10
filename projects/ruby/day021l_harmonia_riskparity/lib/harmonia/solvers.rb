# frozen_string_literal: true

require_relative "analytic"

module Harmonia
  module Solvers
    module_function

    def spinu_objective(sigma, y)
      quad = 0.5 * Analytic.quad_form(sigma, y)
      log_sum = 0.0
      y.each { |yi| log_sum += Math.log(yi) }
      quad - log_sum
    end

    def spinu_gradient(sigma, y)
      sy = Analytic.mat_vec(sigma, y)
      y.each_index.map { |i| sy[i] - 1.0 / y[i] }
    end

    def solve_erc_newton(sigma, y_init = nil, tol = 1e-12, max_iter = 100)
      n = sigma.length
      y = y_init ? y_init.dup : Array.new(n) { |i| 1.0 / Math.sqrt(n * sigma[i][i]) }

      max_iter.times do
        grad = spinu_gradient(sigma, y)
        g_inf = grad.map(&:abs).max
        break if g_inf <= tol

        hess = Array.new(n) { |i| sigma[i].dup }
        n.times { |i| hess[i][i] += 1.0 / (y[i] * y[i]) }
        neg_grad = grad.map { |g| -g }
        step = Analytic.cholesky_solve(hess, neg_grad)

        f0 = spinu_objective(sigma, y)
        slope = 0.0
        n.times { |i| slope += grad[i] * step[i] }

        alpha = 1.0
        n.times do |i|
          if step[i] < 0.0
            max_a = -0.99 * y[i] / step[i]
            alpha = max_a if max_a < alpha
          end
        end

        30.times do
          y_cand = Array.new(n) { |i| y[i] + alpha * step[i] }
          f_cand = spinu_objective(sigma, y_cand)
          if f_cand <= f0 + 1e-4 * alpha * slope
            y = y_cand
            break
          end
          alpha *= 0.5
        end
      end

      tot = y.sum
      y.map { |yi| yi / tot }
    end

    def solve_erc_ccd(sigma, y_init = nil, tol = 1e-12, max_iter = 2000)
      n = sigma.length
      y = y_init ? y_init.dup : Array.new(n) { |i| 1.0 / Math.sqrt(n * sigma[i][i]) }

      max_iter.times do
        n.times do |i|
          b = 0.0
          row = sigma[i]
          n.times { |j| b += row[j] * y[j] if j != i }
          a = row[i]
          disc = b * b + 4.0 * a
          y[i] = (-b + Math.sqrt(disc)) / (2.0 * a)
        end
        tot = y.sum
        w = y.map { |yi| yi / tot }
        break if Analytic.rc_max_dev(sigma, w) <= tol
      end

      tot = y.sum
      y.map { |yi| yi / tot }
    end

    def check_strict_convexity(sigma, n_trials, rng)
      n = sigma.length
      passed = 0
      n_trials.times do
        ya = Array.new(n) { Math.exp(-2.0 + 4.0 * rng.next_uniform) }
        yb = Array.new(n) { Math.exp(-2.0 + 4.0 * rng.next_uniform) }
        lam = 0.1 + 0.8 * rng.next_uniform
        ym = Array.new(n) { |i| lam * ya[i] + (1.0 - lam) * yb[i] }
        lhs = spinu_objective(sigma, ym)
        rhs = lam * spinu_objective(sigma, ya) + (1.0 - lam) * spinu_objective(sigma, yb)
        passed += 1 if lhs < rhs
      end
      passed
    end
  end
end
