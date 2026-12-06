# frozen_string_literal: true

require 'fileutils'

module EranosCredibility
  module SVG
    def self.xml_esc(s)
      s.to_s.gsub('&', '&amp;').gsub('<', '&lt;').gsub('>', '&gt;')
    end

    def self.render_line_chart(title, x_labels, series_list)
      w = 640
      h = 360
      pad_l = 70
      pad_r = 30
      pad_t = 44
      pad_b = 56
      plot_w = w - pad_l - pad_r
      plot_h = h - pad_t - pad_b

      all_y = series_list.flat_map { |s| s[:values] }
      y_min = all_y.min || 0.0
      y_max = all_y.max || 1.0
      if (y_max - y_min).abs < 1e-12
        y_min -= 0.5
        y_max += 0.5
      end
      pad_y = (y_max - y_min) * 0.08
      y0 = y_min - pad_y
      y1 = y_max + pad_y
      span_y = y1 - y0

      n_x = [x_labels.length, 2].max
      colors = ['#1f77b4', '#d62728', '#2ca02c', '#ff7f0e']

      out = +%(<?xml version="1.0" encoding="UTF-8"?>\n)
      out << %(<svg xmlns="http://www.w3.org/2000/svg" width="#{w}" height="#{h}" viewBox="0 0 #{w} #{h}">\n)
      out << %(<rect x="0" y="0" width="#{w}" height="#{h}" fill="#ffffff"/>\n)
      out << %(<text x="#{w / 2}" y="26" text-anchor="middle" font-family="sans-serif" font-size="14" font-weight="bold" fill="#1a202c">#{xml_esc(title)}</text>\n)
      out << %(<line x1="#{pad_l}" y1="#{pad_t}" x2="#{pad_l}" y2="#{pad_t + plot_h}" stroke="#4a5568" stroke-width="1"/>\n)
      out << %(<line x1="#{pad_l}" y1="#{pad_t + plot_h}" x2="#{pad_l + plot_w}" y2="#{pad_t + plot_h}" stroke="#4a5568" stroke-width="1"/>\n)

      5.times do |k|
        frac = k / 4.0
        yv = y0 + frac * span_y
        yp = (pad_t + plot_h - frac * plot_h).round(1)
        out << %(<line x1="#{pad_l}" y1="#{yp}" x2="#{pad_l + plot_w}" y2="#{yp}" stroke="#e2e8f0" stroke-width="1"/>\n)
        out << %(<text x="#{pad_l - 8}" y="#{yp + 4}" text-anchor="end" font-family="sans-serif" font-size="10" fill="#4a5568">#{format('%.3g', yv)}</text>\n)
      end

      x_labels.each_with_index do |lbl, i|
        xp = (pad_l + (i.to_f / (n_x - 1)) * plot_w).round(1)
        out << %(<text x="#{xp}" y="#{pad_t + plot_h + 18}" text-anchor="middle" font-family="sans-serif" font-size="10" fill="#4a5568">#{lbl}</text>\n)
      end

      series_list.each_with_index do |ser, s_idx|
        col = colors[s_idx % colors.length]
        pts = ser[:values].each_with_index.map do |v, i|
          xp = (pad_l + (i.to_f / (n_x - 1)) * plot_w).round(1)
          yp = (pad_t + plot_h - ((v - y0) / span_y) * plot_h).round(1)
          [xp, yp]
        end
        pts_str = pts.map { |x, y| "#{x},#{y}" }.join(' ')
        out << %(<polyline fill="none" stroke="#{col}" stroke-width="2" points="#{pts_str}"/>\n)
        pts.each do |x, y|
          out << %(<circle cx="#{x}" cy="#{y}" r="3.5" fill="#{col}"/>\n)
        end
        lx = pad_l + 12 + s_idx * 155
        out << %(<rect x="#{lx}" y="#{h - 22}" width="10" height="10" fill="#{col}"/>\n)
        out << %(<text x="#{lx + 15}" y="#{h - 13}" font-family="sans-serif" font-size="10" fill="#2d3748">#{xml_esc(ser[:name])}</text>\n)
      end

      out << "</svg>\n"
      out
    end

    def self.generate_all(out_dir, results)
      FileUtils.mkdir_p(out_dir)
      svgs = []
      c_labels = Grid::C_MULTS.map { |c| format('%.2f', c) }
      i_labels = Grid::I_COUNTS.map(&:to_s)
      k_labels = Grid::KAPPAS.map { |k| format('%.1f', k) }
      cv_labels = Grid::CV_WS.map { |c| format('%.1f', c) }

      # fig_01..fig_03: MSE vs c multiplier
      Grid::FAMILIES.each_with_index do |fam, idx|
        sub = results.select { |r| r[:family] == fam }
        vals = Array.new(Grid::C_MULTS.length) { |ci| sub.sum { |r| r[:c_means][ci] } / sub.length.to_f }
        svg = render_line_chart("MSE vs Z Multiplier c (#{fam.upcase})", c_labels, [{ name: 'Oracle c*Z', values: vals }])
        svgs << ["fig_#{format('%02d', idx + 1)}.svg", svg]
      end

      # fig_04..fig_06: Est/Oracle MSE ratio vs I
      Grid::FAMILIES.each_with_index do |fam, idx|
        vals = Grid::I_COUNTS.map do |ic|
          sub = results.select { |r| r[:family] == fam && r[:i_cnt] == ic }
          sub.sum { |r| r[:est_oracle_ratio] } / sub.length.to_f
        end
        svg = render_line_chart("Price of Estimation: Est/Oracle MSE vs I (#{fam.upcase})", i_labels, [{ name: 'Est/Oracle', values: vals }])
        svgs << ["fig_#{format('%02d', idx + 4)}.svg", svg]
      end

      # fig_07..fig_09: Truncation frequency a_hat_raw <= 0 vs kappa
      Grid::FAMILIES.each_with_index do |fam, idx|
        vals = Grid::KAPPAS.map do |kap|
          sub = results.select { |r| r[:family] == fam && (r[:kappa] - kap).abs < 1e-9 }
          sub.sum { |r| r[:a_neg_freq] } / sub.length.to_f
        end
        svg = render_line_chart("Truncation Freq P(a_hat <= 0) vs kappa (#{fam.upcase})", k_labels, [{ name: 'P(a<=0)', values: vals }])
        svgs << ["fig_#{format('%02d', idx + 7)}.svg", svg]
      end

      # fig_10..fig_12: Weighted BS vs Unweighted Buhlmann vs CV(w)
      Grid::FAMILIES.each_with_index do |fam, idx|
        bs_vals = Grid::CV_WS.map do |cv|
          sub = results.select { |r| r[:family] == fam && (r[:cv_w] - cv).abs < 1e-9 }
          sub.sum { |r| r[:mse_est] } / sub.length.to_f
        end
        uw_vals = Grid::CV_WS.map do |cv|
          sub = results.select { |r| r[:family] == fam && (r[:cv_w] - cv).abs < 1e-9 }
          sub.sum { |r| r[:mse_unweighted] } / sub.length.to_f
        end
        svg = render_line_chart(
          "Buhlmann-Straub vs Unweighted vs CV(w) (#{fam.upcase})",
          cv_labels,
          [{ name: 'Buhlmann-Straub', values: bs_vals }, { name: 'Unweighted', values: uw_vals }]
        )
        svgs << ["fig_#{format('%02d', idx + 10)}.svg", svg]
      end

      # fig_13..fig_15: F3 Nonlinearity gap vs kappa, I, and n
      f3 = results.select { |r| r[:family] == :f3 }
      g_kap = Grid::KAPPAS.map do |kap|
        sub = f3.select { |r| (r[:kappa] - kap).abs < 1e-9 }
        sub.sum { |r| r[:diff_or_bayes] } / sub.length.to_f
      end
      svgs << ['fig_13.svg', render_line_chart('F3 Nonlinearity Gap (Oracle - Bayes) vs kappa', k_labels, [{ name: 'MSE Gap', values: g_kap }])]

      g_i = Grid::I_COUNTS.map do |ic|
        sub = f3.select { |r| r[:i_cnt] == ic }
        sub.sum { |r| r[:diff_or_bayes] } / sub.length.to_f
      end
      svgs << ['fig_14.svg', render_line_chart('F3 Nonlinearity Gap (Oracle - Bayes) vs I', i_labels, [{ name: 'MSE Gap', values: g_i }])]

      g_n = Grid::N_PERIODS.map do |np|
        sub = f3.select { |r| r[:n_per] == np }
        sub.sum { |r| r[:diff_or_bayes] } / sub.length.to_f
      end
      svgs << ['fig_15.svg', render_line_chart('F3 Nonlinearity Gap (Oracle - Bayes) vs n', Grid::N_PERIODS.map(&:to_s), [{ name: 'MSE Gap', values: g_n }])]

      hash_concat = +''
      svgs.each do |fname, content|
        File.write(File.join(out_dir, fname), content)
        hash_concat << RNG.fnv1a_64(content)
      end

      html = +"<!DOCTYPE html><html><head><meta charset=\"utf-8\"><title>Eranos day018h SVG Gallery</title></head><body><h1>Eranos (day018h) — Buhlmann-Straub Credibility</h1>\n"
      svgs.each do |fname, _|
        html << %(<div><h3>#{fname}</h3><img src="#{fname}" alt="#{fname}"/></div>\n)
      end
      html << "</body></html>\n"
      File.write(File.join(out_dir, 'gallery.html'), html)

      { count: svgs.length, svg_checksum_fnv1a: RNG.fnv1a_64(hash_concat) }
    end
  end
end
