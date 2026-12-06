# frozen_string_literal: true

module EranosCredibility
  module Quad
    # Probabilists' / Physicists' Gauss-Hermite quadrature for E[f(Z)] where Z ~ N(0, 1).
    # Returns [z_nodes, norm_weights] such that sum_k norm_weights[k] * f(z_nodes[k]) ~= E[f(Z)].
    def self.gauss_hermite_normal(n)
      eps = 1e-14
      pim4 = 0.7511255444649425 # pi^(-1/4)
      m = (n + 1) / 2
      x_nodes = Array.new(n, 0.0)
      w_phys = Array.new(n, 0.0)
      z = 0.0

      (1..m).each do |i|
        z = case i
            when 1 then Math.sqrt(2.0 * n + 1.0) - 1.85575 * ((2.0 * n + 1.0)**(-1.0 / 6.0))
            when 2 then z - 1.14 * (n**0.426) / z
            when 3 then 1.86 * z - 0.86 * x_nodes[n - 1]
            when 4 then 1.91 * z - 0.91 * x_nodes[n - 2]
            else 2.0 * z - x_nodes[n - i + 2]
            end
        pp = 0.0
        60.times do
          p1 = pim4
          p2 = 0.0
          (1..n).each do |j|
            p3 = p2
            p2 = p1
            p1 = z * Math.sqrt(2.0 / j) * p2 - Math.sqrt((j - 1.0) / j) * p3
          end
          pp = Math.sqrt(2.0 * n) * p2
          z1 = z
          z = z1 - p1 / pp
          break if (z - z1).abs <= eps
        end
        x_nodes[i - 1] = -z
        x_nodes[n - i] = z
        w = 2.0 / (pp * pp)
        w_phys[i - 1] = w
        w_phys[n - i] = w
      end

      inv_sqrt_pi = 1.0 / Math.sqrt(Math::PI)
      sqrt2 = Math.sqrt(2.0)
      z_norm = x_nodes.map { |x| sqrt2 * x }
      w_norm = w_phys.map { |w| w * inv_sqrt_pi }
      [z_norm, w_norm]
    end

    def self.trapezoidal_normal(lower, upper, n_pts)
      h = (upper - lower) / (n_pts - 1).to_f
      inv_sqrt_2pi = 1.0 / Math.sqrt(2.0 * Math::PI)
      nodes = Array.new(n_pts)
      weights = Array.new(n_pts)
      n_pts.times do |i|
        z = lower + i * h
        w_trap = (i.zero? || i == n_pts - 1) ? 0.5 * h : h
        nodes[i] = z
        weights[i] = w_trap * inv_sqrt_2pi * Math.exp(-0.5 * z * z)
      end
      [nodes, weights]
    end
  end
end
