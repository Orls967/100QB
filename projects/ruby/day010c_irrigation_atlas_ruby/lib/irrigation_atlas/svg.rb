# frozen_string_literal: true

require 'fileutils'
require 'rexml/document'
require_relative 'valley'

module IrrigationAtlas
  # Pure-Ruby hand-written XML SVG generator for Lembah Sagara reservoir-canal-field schematics
  # and seasonal XY / bar / heatmap plots (<= 30 KB each, strict REXML validated).
  module SVG
    FONT = 'Helvetica,Arial,sans-serif'
    BRANCH_COLORS = ['#0284c7', '#16a34a', '#d97706'].freeze

    module_function

    def esc(str)
      str.to_s.gsub('&', '&amp;').gsub('<', '&lt;').gsub('>', '&gt;').gsub('"', '&quot;')
    end

    def header(w, h, title, subtitle)
      lines = [
        '<?xml version="1.0" encoding="UTF-8"?>',
        %(<svg xmlns="http://www.w3.org/2000/svg" width="#{w}" height="#{h}" viewBox="0 0 #{w} #{h}">),
        %(  <rect x="0" y="0" width="#{w}" height="#{h}" fill="#fafbfc"/>),
        %(  <rect x="1" y="1" width="#{w - 2}" height="#{h - 2}" fill="none" stroke="#cbd5e1" stroke-width="1"/>),
        %(  <text x="#{w / 2}" y="24" text-anchor="middle" font-family="#{FONT}" font-size="13.5" font-weight="bold" fill="#0f172a">#{esc(title)}</text>)
      ]
      lines << %(  <text x="#{w / 2}" y="40" text-anchor="middle" font-family="#{FONT}" font-size="10" fill="#475569">#{esc(subtitle)}</text>) if subtitle && !subtitle.empty?
      lines
    end

    def yield_color(y_idx)
      t = [[y_idx.to_f, 0.0].max, 1.0].min
      if t < 0.45
        u = t / 0.45
        format('#%02x%02x%02x', (220 - 15 * u).round, (50 + 135 * u).round, (50 + 20 * u).round)
      elsif t < 0.80
        u = (t - 0.45) / 0.35
        format('#%02x%02x%02x', (245 - 125 * u).round, (195 + 10 * u).round, (70 + 30 * u).round)
      else
        u = (t - 0.80) / 0.20
        format('#%02x%02x%02x', (74 - 50 * u).round, (205 - 45 * u).round, (95 - 20 * u).round)
      end
    end

    # Unique 1-reservoir -> 3-branch -> 12-field schematic of Lembah Sagara (distinct from any city grid).
    def render_valley_schematic(field_yields, field_deliv_mm, portfolio_idx, canal_idx, quota_frac, title:, subtitle: '')
      w = 560; h = 410
      out = header(w, h, title, subtitle)

      # Top reservoir node (Waduk Sagara)
      rx = 185; ry = 54; rw = 190; rh = 38
      q_w = (rw * [[quota_frac, 0.0].max, 1.0].min).round(1)
      out << %(  <rect x="#{rx}" y="#{ry}" width="#{rw}" height="#{rh}" rx="8" fill="#e0f2fe" stroke="#0284c7" stroke-width="1.6"/>)
      out << %(  <rect x="#{rx + 2}" y="#{ry + rh - 8}" width="#{q_w}" height="6" rx="2" fill="#0284c7"/>) if q_w > 1.0
      out << format('  <text x="%d" y="%d" text-anchor="middle" font-family="%s" font-size="11" font-weight="bold" fill="#0f172a">Waduk Sagara (Quota %.0f%%)</text>', w / 2, ry + 20, FONT, 100.0 * quota_frac)

      crops = Valley::PORTFOLIOS[portfolio_idx][:crops]
      mults = Valley::CANAL_CONDITIONS[canal_idx][:cap_mults]
      branch_x = [85, 280, 475]

      trunk_open = []; trunk_rest = []
      3.times do |bi|
        bx = branch_x[bi]
        seg = "M280 #{ry + rh}L#{bx} 122V362"
        if mults[bi] < 1.0 then trunk_rest << seg else trunk_open << seg end
        br = Valley::BRANCHES[bi]
        b_col = mults[bi] < 1.0 ? '#dc2626' : '#0284c7'
        out << format('  <text x="%d" y="114" text-anchor="middle" font-family="%s" font-size="10" font-weight="bold" fill="%s">%s cap=%.0f%% (loss %.0f%%)</text>',
                      bx, FONT, b_col, br[:code], 100.0 * mults[bi], 100.0 * br[:loss_frac])

        4.times do |k|
          fid = bi * 4 + k
          fy = 136 + k * 60
          fx = bx - 64
          yv = field_yields[fid]
          dv = field_deliv_mm[fid]
          col = yield_color(yv)
          txt_col = yv < 0.35 ? '#ffffff' : '#0f172a'
          crop_lbl = Valley::CROPS[crops[fid]][:code]
          out << %(  <rect x="#{fx}" y="#{fy}" width="128" height="48" rx="5" fill="#{col}" stroke="#475569" stroke-width="0.9"/>)
          bar_w = (116 * [[dv / 450.0, 0.0].max, 1.0].min).round(1)
          out << %(  <rect x="#{fx + 6}" y="#{fy + 38}" width="#{bar_w}" height="4" fill="#0284c7"/>) if bar_w > 0.5
          out << format('  <text x="%d" y="%d" font-family="%s" font-size="9.5" font-weight="bold" fill="%s">F%d (%s)</text>', fx + 7, fy + 16, FONT, txt_col, fid, crop_lbl)
          out << format('  <text x="%d" y="%d" text-anchor="end" font-family="%s" font-size="10" fill="%s">Y=%.2f | %.0fmm</text>', fx + 121, fy + 31, FONT, txt_col, yv, dv)
        end
      end

      out << %(  <path d="#{trunk_open.join}" stroke="#0284c7" stroke-width="2.2" stroke-opacity="0.55" fill="none"/>) unless trunk_open.empty?
      out << %(  <path d="#{trunk_rest.join}" stroke="#dc2626" stroke-width="2.4" stroke-dasharray="5,3" fill="none"/>) unless trunk_rest.empty?
      out << '</svg>'
      "#{out.join("\n")}\n"
    end

    def render_xy(title:, subtitle: '', xlabel:, ylabel:, series:, width: 720, height: 420)
      ml = 72; mr = 24; mt = 56; mb = 52
      pw = width - ml - mr; ph = height - mt - mb

      xs_all = []; ys_all = []
      series.each do |sr|
        sr[:x].each_with_index do |xv, i|
          yv = sr[:y][i]
          next unless xv.finite? && yv.finite?

          xs_all << xv; ys_all << yv
          if sr[:yerr] && sr[:yerr][i]&.finite?
            e = sr[:yerr][i].abs
            ys_all << (yv - e) << (yv + e)
          end
        end
      end
      xmin, xmax = xs_all.empty? ? [0.0, 1.0] : [xs_all.min, xs_all.max]
      ymin, ymax = ys_all.empty? ? [0.0, 1.0] : [ys_all.min, ys_all.max]
      xmin, xmax = [xmin - 1.0, xmax + 1.0] if xmin >= xmax
      ymin, ymax = [ymin - 1.0, ymax + 1.0] if ymin >= ymax
      xpad = 0.03 * (xmax - xmin); ypad = 0.08 * (ymax - ymin)
      xmin -= xpad; xmax += xpad; ymin -= ypad; ymax += ypad

      out = header(width, height, title, subtitle)
      out << %(  <rect x="#{ml}" y="#{mt}" width="#{pw}" height="#{ph}" fill="#ffffff" stroke="#94a3b8"/>)

      grid_segs = []
      6.times do |t|
        frac = t / 5.0
        gx = ml + frac * pw; gy = mt + ph - frac * ph
        grid_segs << format('M%.1f %dV%dM%d %.1fH%d', gx, mt, mt + ph, ml, gy, ml + pw)
        out << format('  <text x="%.1f" y="%d" text-anchor="middle" font-family="%s" font-size="9.5" fill="#334155">%.3g</text>', gx, mt + ph + 15, FONT, xmin + frac * (xmax - xmin))
        out << format('  <text x="%d" y="%.1f" text-anchor="end" font-family="%s" font-size="9.5" fill="#334155">%.3g</text>', ml - 6, gy + 3.5, FONT, ymin + frac * (ymax - ymin))
      end
      out << %(  <path d="#{grid_segs.join}" stroke="#e2e8f0" stroke-width="1" fill="none"/>)

      series.each do |sr|
        col = sr[:color] || '#2563eb'
        step = sr[:x].length > 150 ? 2 : 1
        d_parts = []; err_parts = []; pts = []
        sr[:x].each_with_index do |xv, i|
          next if (i % step) != 0 && i != sr[:x].length - 1

          yv = sr[:y][i]
          next unless xv.finite? && yv.finite?

          px = ml + ((xv - xmin) / (xmax - xmin)) * pw
          py = mt + ph - ((yv - ymin) / (ymax - ymin)) * ph
          d_parts << format('%s%.1f %.1f', d_parts.empty? ? 'M' : 'L', px, py)
          pts << [px, py]
          if sr[:yerr] && sr[:yerr][i]&.positive?
            e = sr[:yerr][i].abs
            py1 = mt + ph - ((yv - e - ymin) / (ymax - ymin)) * ph
            py2 = mt + ph - ((yv + e - ymin) / (ymax - ymin)) * ph
            err_parts << format('M%.1f %.1fV%.1f', px, py1, py2)
          end
        end
        dash = sr[:dashed] ? ' stroke-dasharray="5,3"' : ''
        out << %(  <path d="#{d_parts.join}" fill="none" stroke="#{col}" stroke-width="2"#{dash}/>) unless d_parts.empty?
        out << %(  <path d="#{err_parts.join}" fill="none" stroke="#{col}" stroke-width="1.2"/>) unless err_parts.empty?
        if sr.fetch(:points, pts.length <= 36)
          pts.each { |px, py| out << format('  <circle cx="%.1f" cy="%.1f" r="2.6" fill="%s"/>', px, py, col) }
        end
      end

      unless series.empty?
        lx = ml + pw - 196; ly = mt + 8
        out << %(  <rect x="#{lx}" y="#{ly}" width="188" height="#{15 * series.length + 8}" rx="3" fill="#ffffff" fill-opacity="0.9" stroke="#cbd5e1"/>)
        series.each_with_index do |sr, si|
          cy = ly + 14 + si * 15
          out << %(  <path d="M#{lx + 8} #{cy - 3}h16" stroke="#{sr[:color] || '#2563eb'}" stroke-width="2.2"/>)
          out << %(  <text x="#{lx + 28}" y="#{cy}" font-family="#{FONT}" font-size="9.5" fill="#1e293b">#{esc(sr[:label])}</text>)
        end
      end

      out << %(  <text x="#{ml + pw / 2}" y="#{height - 12}" text-anchor="middle" font-family="#{FONT}" font-size="11" fill="#0f172a">#{esc(xlabel)}</text>)
      out << %(  <text x="16" y="#{mt + ph / 2}" text-anchor="middle" font-family="#{FONT}" font-size="11" fill="#0f172a" transform="rotate(-90 16 #{mt + ph / 2})">#{esc(ylabel)}</text>)
      out << '</svg>'
      "#{out.join("\n")}\n"
    end

    def render_bars(title:, subtitle: '', ylabel:, labels:, vals:, errs: nil, colors: nil)
      w = 700; h = 400; ml = 74; mr = 24; mt = 56; mb = 64
      pw = w - ml - mr; ph = h - mt - mb
      highs = vals.each_with_index.map { |v, i| v + (errs ? errs[i].to_f.abs : 0.0) }
      lows = vals.each_with_index.map { |v, i| v - (errs ? errs[i].to_f.abs : 0.0) }
      ymin = [0.0, lows.min].min; ymax = [highs.max, ymin + 0.1].max * 1.12

      out = header(w, h, title, subtitle)
      out << %(  <rect x="#{ml}" y="#{mt}" width="#{pw}" height="#{ph}" fill="#ffffff" stroke="#94a3b8"/>)
      gsegs = []
      6.times do |t|
        frac = t / 5.0; gy = mt + ph - frac * ph; dy = ymin + frac * (ymax - ymin)
        gsegs << format('M%d %.1fH%d', ml, gy, ml + pw)
        out << format('  <text x="%d" y="%.1f" text-anchor="end" font-family="%s" font-size="9.5" fill="#334155">%.3g</text>', ml - 6, gy + 3.5, FONT, dy)
      end
      out << %(  <path d="#{gsegs.join}" stroke="#e2e8f0" stroke-width="1" fill="none"/>)

      slot = pw.to_f / [labels.length, 1].max; bw = slot * 0.56
      y0 = mt + ph - ((0.0 - ymin) / (ymax - ymin)) * ph
      labels.each_with_index do |lbl, i|
        cx = ml + (i + 0.5) * slot
        py = mt + ph - ((vals[i] - ymin) / (ymax - ymin)) * ph
        top = [py, y0].min; bh = (y0 - py).abs
        out << format('  <rect x="%.1f" y="%.1f" width="%.1f" height="%.1f" fill="%s" fill-opacity="0.88" stroke="#1e293b" stroke-width="0.7"/>', cx - 0.5 * bw, top, bw, bh, colors ? colors[i] : '#2563eb')
        if errs && errs[i]&.positive?
          py1 = mt + ph - ((vals[i] - errs[i] - ymin) / (ymax - ymin)) * ph
          py2 = mt + ph - ((vals[i] + errs[i] - ymin) / (ymax - ymin)) * ph
          out << format('  <path d="M%.1f %.1fV%.1f" stroke="#0f172a" stroke-width="1.4"/>', cx, py1, py2)
        end
        out << format('  <text x="%.1f" y="%.1f" text-anchor="middle" font-family="%s" font-size="9" fill="#0f172a">%.3g</text>', cx, top - 4, FONT, vals[i])
        out << format('  <text x="%.1f" y="%d" text-anchor="middle" font-family="%s" font-size="9.5" fill="#334155">%s</text>', cx, mt + ph + 16, FONT, esc(lbl))
      end
      out << %(  <text x="16" y="#{mt + ph / 2}" text-anchor="middle" font-family="#{FONT}" font-size="11" fill="#0f172a" transform="rotate(-90 16 #{mt + ph / 2})">#{esc(ylabel)}</text>)
      out << '</svg>'
      "#{out.join("\n")}\n"
    end

    def render_heatmap(matrix, row_labels:, col_labels:, title:, subtitle: '', xlabel:, ylabel:, fmt_str: '%.2f')
      nr = matrix.length; nc = matrix[0].length
      ml = 82; mr = 24; mt = 56; mb = 50; cw = 64; ch = 44
      w = ml + nc * cw + mr; h = mt + nr * ch + mb
      vmax = [matrix.flatten.max.to_f, 1e-9].max

      out = header(w, h, title, subtitle)
      nr.times do |r|
        nc.times do |c|
          val = matrix[r][c].to_f
          v = [[val / vmax, 0.0].max, 1.0].min
          hex = format('#%02x%02x%02x', (240 - 15 * v).round, (245 - 175 * v).round, (250 - 190 * v).round)
          x = ml + c * cw; y = mt + r * ch
          out << %(  <rect x="#{x}" y="#{y}" width="#{cw}" height="#{ch}" fill="#{hex}" stroke="#cbd5e1" stroke-width="0.8"/>)
          out << format("  <text x=\"%d\" y=\"%d\" text-anchor=\"middle\" font-family=\"%s\" font-size=\"10\" fill=\"%s\">#{fmt_str}</text>", x + cw / 2, y + ch / 2 + 3, FONT, v > 0.55 ? '#ffffff' : '#0f172a', val)
        end
        out << %(  <text x="#{ml - 8}" y="#{mt + r * ch + ch / 2 + 4}" text-anchor="end" font-family="#{FONT}" font-size="10" fill="#334155">#{esc(row_labels[r])}</text>)
      end
      nc.times { |c| out << %(  <text x="#{ml + c * cw + cw / 2}" y="#{mt + nr * ch + 16}" text-anchor="middle" font-family="#{FONT}" font-size="10" fill="#334155">#{esc(col_labels[c])}</text>) }
      out << %(  <text x="#{ml + (nc * cw) / 2}" y="#{h - 12}" text-anchor="middle" font-family="#{FONT}" font-size="11" fill="#0f172a">#{esc(xlabel)}</text>)
      out << %(  <text x="16" y="#{mt + (nr * ch) / 2}" text-anchor="middle" font-family="#{FONT}" font-size="11" fill="#0f172a" transform="rotate(-90 16 #{mt + (nr * ch) / 2})">#{esc(ylabel)}</text>)
      out << '</svg>'
      "#{out.join("\n")}\n"
    end

    def validate_svg_xml(content, max_bytes: 30_720)
      return [false, 'exceeds_30kb'] if content.bytesize > max_bytes
      return [false, 'missing_svg_ns'] unless content.include?('<svg xmlns="http://www.w3.org/2000/svg"')

      doc = REXML::Document.new(content)
      return [false, 'missing_root_svg'] unless doc.root && doc.root.name == 'svg'

      [true, 'ok']
    rescue REXML::ParseException => e
      [false, "rexml_error_#{e.line}"]
    end
  end
end
