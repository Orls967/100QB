# frozen_string_literal: true

require 'fileutils'
require 'rexml/document'
require_relative 'city'

module UrbanFloodAtlas
  # Hand-written pure-Ruby XML SVG generator using compact <path> geometry (<= 30 KB each)
  # and strict REXML XML validation.
  module SVG
    FONT = 'Helvetica,Arial,sans-serif'
    DIST_NAMES = %w[NW NE SW SE].freeze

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
        %(  <text x="#{w / 2}" y="24" text-anchor="middle" font-family="#{FONT}" font-size="14" font-weight="bold" fill="#0f172a">#{esc(title)}</text>)
      ]
      lines << %(  <text x="#{w / 2}" y="40" text-anchor="middle" font-family="#{FONT}" font-size="10" fill="#475569">#{esc(subtitle)}</text>) if subtitle && !subtitle.empty?
      lines
    end

    def depth_color(depth_mm)
      return '#f1f5f9' if depth_mm <= 1.0

      t = [[depth_mm / 150.0, 0.0].max, 1.0].min
      if t < 0.35
        u = t / 0.35
        format('#%02x%02x%02x', (219 - 70 * u).round, (234 - 30 * u).round, (254 - 4 * u).round)
      elsif t < 0.70
        u = (t - 0.35) / 0.35
        format('#%02x%02x%02x', (253 - 8 * u).round, (224 - 90 * u).round, (120 - 80 * u).round)
      else
        u = (t - 0.70) / 0.30
        format('#%02x%02x%02x', (239 - 60 * u).round, (68 - 45 * u).round, (68 - 45 * u).round)
      end
    end

    def render_city_map(depths_mm, green_alloc, topology, drainage_idx, title:, subtitle: '')
      w = 460; h = 440; ml = 40; mt = 56; cell = 90
      out = header(w, h, title, subtitle)

      16.times do |i|
        r = i / 4; c = i % 4
        x = ml + c * cell; y = mt + r * cell
        d = depths_mm[i]
        col = depth_color(d)
        txt_col = d > 110.0 ? '#ffffff' : '#0f172a'
        out << %(  <rect x="#{x + 3}" y="#{y + 3}" width="#{cell - 6}" height="#{cell - 6}" rx="4" fill="#{col}" stroke="#94a3b8" stroke-width="0.8"/>)
        gw = ((cell - 12) * [[green_alloc[i] / 0.45, 0.0].max, 1.0].min).round(1)
        out << %(  <rect x="#{x + 6}" y="#{y + cell - 11}" width="#{gw}" height="4" fill="#16a34a"/>) if gw > 0.5
        out << format('  <text x="%d" y="%d" font-family="%s" font-size="9" font-weight="bold" fill="%s">S%d</text>', x + 8, y + 17, FONT, txt_col, i)
        out << format('  <text x="%d" y="%d" text-anchor="middle" font-family="%s" font-size="11" fill="%s">%.1f mm</text>', x + cell / 2, y + 48, FONT, txt_col, d)
      end

      mid_x = ml + 2 * cell; mid_y = mt + 2 * cell
      out << %(  <path d="M#{mid_x} #{mt}V#{mt + 4 * cell}M#{ml} #{mid_y}H#{ml + 4 * cell}" stroke="#0f172a" stroke-width="1.8" stroke-dasharray="5,3" fill="none"/>)

      norm_p = []; part_p = []; blk_p = []
      topology[:edges].each do |u, v, _cap|
        mult = City.edge_multiplier(drainage_idx, u, v)
        x1 = ml + (u % 4) * cell + cell / 2; y1 = mt + (u / 4) * cell + cell / 2 + 12
        x2 = ml + (v % 4) * cell + cell / 2; y2 = mt + (v / 4) * cell + cell / 2 - 14
        seg = "M#{x1} #{y1}L#{x2} #{y2}"
        if mult <= 0.0 then blk_p << seg
        elsif mult < 1.0 then part_p << seg
        else norm_p << seg
        end
      end
      out << %(  <path d="#{norm_p.join}" stroke="#2563eb" stroke-width="1.4" stroke-opacity="0.55" fill="none"/>) unless norm_p.empty?
      out << %(  <path d="#{part_p.join}" stroke="#d97706" stroke-width="2.0" stroke-dasharray="4,2" fill="none"/>) unless part_p.empty?
      out << %(  <path d="#{blk_p.join}" stroke="#dc2626" stroke-width="2.4" stroke-dasharray="3,2" fill="none"/>) unless blk_p.empty?

      [12, 13, 14, 15].each do |oid|
        ox = ml + (oid % 4) * cell + cell / 2
        oy = mt + 4 * cell
        om = City.outlet_multiplier(drainage_idx, oid)
        oc = om <= 0.0 ? '#dc2626' : (om < 1.0 ? '#d97706' : '#0284c7')
        out << %(  <path d="M#{ox} #{oy - 6}v18" stroke="#{oc}" stroke-width="3" fill="none"/>)
        out << format('  <text x="%d" y="%d" text-anchor="middle" font-family="%s" font-size="9" fill="%s">Out%d (%.0f%%)</text>', ox, oy + 22, FONT, oc, oid, 100 * om)
      end

      out << '</svg>'
      "#{out.join("\n")}\n"
    end

    def write_city_map(path, depths_mm, green_alloc, topology, drainage_idx, title:, subtitle: '')
      FileUtils.mkdir_p(File.dirname(path))
      File.write(path, render_city_map(depths_mm, green_alloc, topology, drainage_idx, title: title, subtitle: subtitle))
    end

    def render_dag_schematic(topology, drainage_idx, title:, subtitle: '')
      render_city_map(Array.new(16, 0.0), Array.new(16, 0.0), topology, drainage_idx, title: title, subtitle: subtitle)
    end

    def write_dag_schematic(path, topology, drainage_idx, title:, subtitle: '')
      write_city_map(path, Array.new(16, 0.0), Array.new(16, 0.0), topology, drainage_idx, title: title, subtitle: subtitle)
    end

    def render_xy(title:, subtitle: '', xlabel:, ylabel:, series:,
                  width: 720, height: 420, ref_y: nil, ref_label: nil)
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
      ys_all << ref_y if ref_y&.finite?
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

      if ref_y&.finite?
        py = mt + ph - ((ref_y - ymin) / (ymax - ymin)) * ph
        out << format('  <path d="M%d %.1fH%d" stroke="#64748b" stroke-width="1.2" stroke-dasharray="5,3" fill="none"/>', ml, py, ml + pw)
        out << format('  <text x="%d" y="%.1f" text-anchor="end" font-family="%s" font-size="9" fill="#475569">%s</text>', ml + pw - 4, py - 4, FONT, esc(ref_label)) if ref_label
      end

      series.each do |sr|
        col = sr[:color] || '#2563eb'
        step = sr[:x].length > 160 ? 2 : 1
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
        if sr.fetch(:points, pts.length <= 40)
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

    def write_xy(path, **kwargs)
      FileUtils.mkdir_p(File.dirname(path))
      File.write(path, render_xy(**kwargs))
    end

    def render_bars(title:, subtitle: '', ylabel:, labels:, vals:, errs: nil, colors: nil)
      w = 700; h = 400; ml = 74; mr = 24; mt = 56; mb = 64
      pw = w - ml - mr; ph = h - mt - mb
      highs = vals.each_with_index.map { |v, i| v + (errs ? errs[i].to_f.abs : 0.0) }
      lows = vals.each_with_index.map { |v, i| v - (errs ? errs[i].to_f.abs : 0.0) }
      ymin = [0.0, lows.min].min; ymax = [highs.max, ymin + 1.0].max * 1.12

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

    def write_bars(path, **kwargs)
      FileUtils.mkdir_p(File.dirname(path))
      File.write(path, render_bars(**kwargs))
    end

    def render_heatmap(matrix, row_labels:, col_labels:, title:, subtitle: '', xlabel:, ylabel:)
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
          out << format('  <text x="%d" y="%d" text-anchor="middle" font-family="%s" font-size="10" fill="%s">%.1f</text>', x + cw / 2, y + ch / 2 + 3, FONT, v > 0.55 ? '#ffffff' : '#0f172a', val)
        end
        out << %(  <text x="#{ml - 8}" y="#{mt + r * ch + ch / 2 + 4}" text-anchor="end" font-family="#{FONT}" font-size="10" fill="#334155">#{esc(row_labels[r])}</text>)
      end
      nc.times { |c| out << %(  <text x="#{ml + c * cw + cw / 2}" y="#{mt + nr * ch + 16}" text-anchor="middle" font-family="#{FONT}" font-size="10" fill="#334155">#{esc(col_labels[c])}</text>) }
      out << %(  <text x="#{ml + (nc * cw) / 2}" y="#{h - 12}" text-anchor="middle" font-family="#{FONT}" font-size="11" fill="#0f172a">#{esc(xlabel)}</text>)
      out << %(  <text x="16" y="#{mt + (nr * ch) / 2}" text-anchor="middle" font-family="#{FONT}" font-size="11" fill="#0f172a" transform="rotate(-90 16 #{mt + (nr * ch) / 2})">#{esc(ylabel)}</text>)
      out << '</svg>'
      "#{out.join("\n")}\n"
    end

    def write_heatmap(path, matrix, **kwargs)
      FileUtils.mkdir_p(File.dirname(path))
      File.write(path, render_heatmap(matrix, **kwargs))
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
