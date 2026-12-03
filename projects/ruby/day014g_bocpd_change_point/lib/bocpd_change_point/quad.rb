# frozen_string_literal: true

module BocpdChangePoint
  module Quad
    module_function

    # Gauss-Legendre nodes & weights on [-1, 1] via Newton-Raphson
    def gauss_legendre_unit(n)
      m = (n + 1) / 2
      nodes = Array.new(n, 0.0)
      weights = Array.new(n, 0.0)

      m.times do |i|
        z = Math.cos(Math::PI * (i + 0.75) / (n + 0.5))
        pp = 0.0
        loop do
          p1 = 1.0
          p2 = 0.0
          1.upto(n) do |j|
            p3 = p2
            p2 = p1
            p1 = ((2.0 * j - 1.0) * z * p2 - (j - 1.0) * p3) / j
          end
          pp = n * (z * p1 - p2) / (z * z - 1.0)
          z1 = z
          z = z1 - p1 / pp
          break if (z - z1).abs < 1e-15
        end
        nodes[i] = -z
        nodes[n - 1 - i] = z
        w = 2.0 / ((1.0 - z * z) * pp * pp)
        weights[i] = w
        weights[n - 1 - i] = w
      end
      [nodes, weights]
    end

    def gauss_legendre(n, a, b)
      u_nodes, u_weights = gauss_legendre_unit(n)
      half = 0.5 * (b - a)
      mid = 0.5 * (a + b)
      nodes = u_nodes.map { |u| mid + half * u }
      weights = u_weights.map { |w| half * w }
      [nodes, weights]
    end

    def integrate_2d(nx, ny, ax, bx, ay, by)
      xs, wx = gauss_legendre(nx, ax, bx)
      ys, wy = gauss_legendre(ny, ay, by)
      total = 0.0
      nx.times do |i|
        xi = xs[i]
        wxi = wx[i]
        ny.times do |j|
          total += wxi * wy[j] * yield(xi, ys[j])
        end
      end
      total
    end

    # Gaussian elimination with partial pivoting for dense Ax = b
    def linear_solve(a_mat, b_vec)
      n = b_vec.size
      a = a_mat.map(&:dup)
      b = b_vec.dup

      n.times do |k|
        piv = k
        max_val = a[k][k].abs
        (k + 1).upto(n - 1) do |i|
          v = a[i][k].abs
          if v > max_val
            max_val = v
            piv = i
          end
        end
        raise 'Singular matrix in linear_solve' if max_val < 1e-15

        if piv != k
          a[k], a[piv] = a[piv], a[k]
          b[k], b[piv] = b[piv], b[k]
        end

        akk = a[k][k]
        (k + 1).upto(n - 1) do |i|
          factor = a[i][k] / akk
          next if factor.zero?

          k.upto(n - 1) { |j| a[i][j] -= factor * a[k][j] }
          b[i] -= factor * b[k]
        end
      end

      x = Array.new(n, 0.0)
      (n - 1).downto(0) do |i|
        s = b[i]
        (i + 1).upto(n - 1) { |j| s -= a[i][j] * x[j] }
        x[i] = s / a[i][i]
      end
      x
    end
  end
end
