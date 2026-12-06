# frozen_string_literal: true

module EranosCredibility
  module Estimators
    def self.buhlmann_straub(weights, x_mat)
      i_cnt = weights.length
      w_dots = Array.new(i_cnt, 0.0)
      x_bars = Array.new(i_cnt, 0.0)
      df_within = 0

      i_cnt.times do |i|
        wi = weights[i]
        xi = x_mat[i]
        w_sum = 0.0
        wx_sum = 0.0
        wi.length.times do |j|
          w = wi[j]
          w_sum += w
          wx_sum += w * xi[j]
        end
        w_dots[i] = w_sum
        x_bars[i] = w_sum > 0.0 ? (wx_sum / w_sum) : 0.0
        df_within += (wi.length - 1) if wi.length > 1
      end

      ss_within = 0.0
      i_cnt.times do |i|
        wi = weights[i]
        xi = x_mat[i]
        xb = x_bars[i]
        wi.length.times do |j|
          diff = xi[j] - xb
          ss_within += wi[j] * diff * diff
        end
      end
      s2_hat = df_within > 0 ? (ss_within / df_within.to_f) : 0.0

      w_tot = w_dots.sum
      x_bar_w = w_tot > 0.0 ? (0...i_cnt).sum { |i| w_dots[i] * x_bars[i] } / w_tot : 0.0

      if i_cnt <= 1 || w_tot <= 0.0
        return {
          s2_hat: s2_hat,
          a_hat_raw: 0.0,
          a_hat: 0.0,
          kappa_hat: Float::INFINITY,
          mu_cred: x_bar_w,
          x_bar_w: x_bar_w,
          z: Array.new(i_cnt, 0.0),
          premiums: Array.new(i_cnt, x_bar_w),
          w_dots: w_dots,
          x_bars: x_bars
        }
      end

      sum_w2 = w_dots.sum { |wd| wd * wd }
      c_w = w_tot - (sum_w2 / w_tot)
      ss_between = (0...i_cnt).sum do |i|
        d = x_bars[i] - x_bar_w
        w_dots[i] * d * d
      end
      a_hat_raw = c_w > 1e-15 ? ((ss_between - (i_cnt - 1) * s2_hat) / c_w) : 0.0
      a_hat = [0.0, a_hat_raw].max

      if a_hat <= 0.0 || s2_hat <= 0.0
        z = a_hat > 0.0 ? Array.new(i_cnt, 1.0) : Array.new(i_cnt, 0.0)
        mu_cred = x_bar_w
        premiums = Array.new(i_cnt) { |i| z[i] * x_bars[i] + (1.0 - z[i]) * mu_cred }
        kappa_hat = a_hat > 0.0 ? 0.0 : Float::INFINITY
      else
        kappa_hat = s2_hat / a_hat
        z = w_dots.map { |wd| wd / (wd + kappa_hat) }
        z_sum = z.sum
        mu_cred = z_sum > 0.0 ? (0...i_cnt).sum { |i| z[i] * x_bars[i] } / z_sum : x_bar_w
        premiums = Array.new(i_cnt) { |i| z[i] * x_bars[i] + (1.0 - z[i]) * mu_cred }
      end

      {
        s2_hat: s2_hat,
        a_hat_raw: a_hat_raw,
        a_hat: a_hat,
        kappa_hat: kappa_hat,
        mu_cred: mu_cred,
        x_bar_w: x_bar_w,
        z: z,
        premiums: premiums,
        w_dots: w_dots,
        x_bars: x_bars
      }
    end

    def self.unweighted_buhlmann(x_mat)
      i_cnt = x_mat.length
      unit_w = Array.new(i_cnt) { |i| Array.new(x_mat[i].length, 1.0) }
      buhlmann_straub(unit_w, x_mat)[:premiums]
    end

    def self.oracle_credibility(w_dots, x_bars, mu0, kappa, c_mult: 1.0)
      i_cnt = w_dots.length
      Array.new(i_cnt) do |i|
        wd = w_dots[i]
        z_or = wd / (wd + kappa)
        z_c = (c_mult * z_or).clamp(0.0, 1.0)
        z_c * x_bars[i] + (1.0 - z_c) * mu0
      end
    end

    def self.mse(preds, truths)
      n = preds.length
      return 0.0 if n.zero?

      sum = 0.0
      n.times do |i|
        d = preds[i] - truths[i]
        sum += d * d
      end
      sum / n.to_f
    end
  end
end
