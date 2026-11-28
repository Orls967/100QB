# frozen_string_literal: true

require 'fileutils'

module CAAtlas
  # Hand-written pure-Ruby XML SVG generator using compact horizontal run-length <path>
  # encoding for spacetime/2D grids, plus XY/bar/heatmap plots and strict XML validation.
  module SVG
    PALETTE_3 = ['#f8fafc', '#1e3a8a', '#f59e0b'].freeze
    PALETTE_ANTS = %w[#f8fafc #0f172a #2563eb #dc2626 #16a34a #d97706 #9333ea #0891b2].freeze
    FONT = 'Helvetica,Arial,sans-serif'

    module_function

    def esc(str)
      str.to_s.gsub('&', '&amp;').gsub('<', '&lt;').gsub('>', '&gt;').gsub('"', '&quot;')
    end

    def rle_path_bitset(rows, width, color_val: 1)
      segs = []
      rows.each_with_index do |row, y|
        x = 0
        while x < width
          if ((row >> x) & 1) == color_val
            x0 = x
            x += 1
            x += 1 while x < width && ((row >> x) & 1) == color_val
            segs << "M#{x0} #{y}h#{x - x0}"
          else
            x += 1
          end
        end
      end
      segs.join
    end

    def rle_paths_grid(grid, width, height, states)
      paths = states.to_h { |st| [st, []] }
      height.times do |y|
        row = grid[y]
        x = 0
        while x < width
          st = row[x]
          x0 = x
          x += 1
          x += 1 while x < width && row[x] == st
          paths[st] << "M#{x0} #{y}h#{x - x0}" if paths.key?(st)
        end
      end
      paths.transform_values(&:join)
    end

    def raster_svg_header(w, h, title, subtitle)
      [
        '<?xml version="1.0" encoding="UTF-8"?>',
        %(<svg xmlns="http://www.w3.org/2000/svg" width="#{w}" height="#{h}" viewBox="0 0 #{w} #{h}">),
        %(  <rect x="0" y="0" width="#{w}" height="#{h}" fill="#ffffff"/>),
        %(  <text x="#{w / 2}" y="18" text-anchor="middle" font-family="#{FONT}" font-size="12" font-weight="bold" fill="#111827">#{esc(title)}</text>),
        %(  <text x="#{w / 2}" y="32" text-anchor="middle" font-family="#{FONT}" font-size="9.5" fill="#4b5563">#{esc(subtitle)}</text>)
      ]
    end

    def write_spacetime_1bit(path, rows, width, title:, subtitle: '', fg: '#0f172a', bg: '#f8fafc', cell_px: 4)
      FileUtils.mkdir_p(File.dirname(path))
      ml = 12; mt = 40
      gw = width * cell_px; gh = rows.length * cell_px
      w = gw + 24; h = gh + 52
      d = rle_path_bitset(rows, width, color_val: 1)
      lines = raster_svg_header(w, h, title, subtitle)
      lines << %(  <rect x="#{ml}" y="#{mt}" width="#{gw}" height="#{gh}" fill="#{bg}" stroke="#cbd5e1" stroke-width="1"/>)
      lines << %(  <path d="#{d}" fill="#{fg}" transform="translate(#{ml},#{mt}) scale(#{cell_px},#{cell_px})"/>) unless d.empty?
      lines << '</svg>'
      File.write(path, "#{lines.join("\n")}\n")
    end

    def write_grid_multicolor(path, grid, width, height, title:, subtitle: '', palette: PALETTE_ANTS, cell_px: 4)
      FileUtils.mkdir_p(File.dirname(path))
      ml = 12; mt = 40
      gw = width * cell_px; gh = height * cell_px
      w = gw + 24; h = gh + 52
      non_bg = (1...palette.length).to_a
      paths = rle_paths_grid(grid, width, height, non_bg)
      lines = raster_svg_header(w, h, title, subtitle)
      lines << %(  <rect x="#{ml}" y="#{mt}" width="#{gw}" height="#{gh}" fill="#{palette[0]}" stroke="#cbd5e1" stroke-width="1"/>)
      non_bg.each do |st|
        d = paths[st]
        lines << %(  <path d="#{d}" fill="#{palette[st]}" transform="translate(#{ml},#{mt}) scale(#{cell_px},#{cell_px})"/>) unless d.nil? || d.empty?
      end
      lines << '</svg>'
      File.write(path, "#{lines.join("\n")}\n")
    end

    def plot_header(w, h, title, subtitle)
      lines = [
        '<?xml version="1.0" encoding="UTF-8"?>',
        %(<svg xmlns="http://www.w3.org/2000/svg" width="#{w}" height="#{h}" viewBox="0 0 #{w} #{h}">),
        %(  <rect x="0" y="0" width="#{w}" height="#{h}" fill="#fafbfc"/>),
        %(  <rect x="1" y="1" width="#{w - 2}" height="#{h - 2}" fill="none" stroke="#d8dee9" stroke-width="1"/>),
        %(  <text x="#{w / 2}" y="28" text-anchor="middle" font-family="#{FONT}" font-size="15" font-weight="bold" fill="#1f2937">#{esc(title)}</text>)
      ]
      lines << %(  <text x="#{w / 2}" y="46" text-anchor="middle" font-family="#{FONT}" font-size="11" fill="#4b5563">#{esc(subtitle)}</text>) if subtitle && !subtitle.empty?
      lines
    end

    def safe_tx(v, is_log)
      is_log ? Math.log10(v > 1e-30 ? v : 1e-30) : v
    end

    def draw_y_ticks(out, ml, mt, pw, ph, ymin, ymax, log_y)
      6.times do |t|
        frac = t / 5.0
        gy = mt + ph - frac * ph
        vy = ymin + frac * (ymax - ymin)
        dy = log_y ? (10.0**vy) : vy
        out << format('  <line x1="%d" y1="%.1f" x2="%d" y2="%.1f" stroke="#e5e7eb"/>', ml, gy, ml + pw, gy)
        out << format('  <text x="%d" y="%.1f" text-anchor="end" font-family="%s" font-size="10" fill="#374151">%.3g</text>', ml - 8, gy + 3.5, FONT, dy)
      end
    end

    def write_xy(path, title:, subtitle: '', xlabel:, ylabel:, series:,
                 width: 760, height: 460, log_x: false, log_y: false, ref_y: nil, ref_label: nil)
      FileUtils.mkdir_p(File.dirname(path))
      ml = 78; mr = 32; mt = 62; mb = 60
      pw = width - ml - mr; ph = height - mt - mb

      xs_all = []; ys_all = []
      series.each do |sr|
        sr[:x].each_with_index do |xv, i|
          yv = sr[:y][i]
          next unless xv.finite? && yv.finite? && (!log_x || xv > 0.0) && (!log_y || yv > 0.0)

          xs_all << safe_tx(xv, log_x)
          ty = safe_tx(yv, log_y)
          ys_all << ty
          if sr[:yerr] && !log_y && sr[:yerr][i]&.finite?
            e = sr[:yerr][i].abs
            ys_all << (ty - e) << (ty + e)
          end
        end
      end
      ys_all << safe_tx(ref_y, log_y) if ref_y && (!log_y || ref_y > 0.0)

      xmin, xmax = xs_all.empty? ? [0.0, 1.0] : [xs_all.min, xs_all.max]
      ymin, ymax = ys_all.empty? ? [0.0, 1.0] : [ys_all.min, ys_all.max]
      xmin, xmax = [xmin - 1.0, xmax + 1.0] if xmin >= xmax
      ymin, ymax = [ymin - 1.0, ymax + 1.0] if ymin >= ymax
      xpad = 0.04 * (xmax - xmin); ypad = 0.08 * (ymax - ymin)
      xmin -= xpad; xmax += xpad; ymin -= ypad; ymax += ypad

      out = plot_header(width, height, title, subtitle)
      out << %(  <rect x="#{ml}" y="#{mt}" width="#{pw}" height="#{ph}" fill="#ffffff" stroke="#9ca3af"/>)
      draw_y_ticks(out, ml, mt, pw, ph, ymin, ymax, log_y)
      6.times do |t|
        frac = t / 5.0
        gx = ml + frac * pw
        dx = log_x ? (10.0**(xmin + frac * (xmax - xmin))) : (xmin + frac * (xmax - xmin))
        out << format('  <line x1="%.1f" y1="%d" x2="%.1f" y2="%d" stroke="#e5e7eb"/>', gx, mt, gx, mt + ph)
        out << format('  <text x="%.1f" y="%d" text-anchor="middle" font-family="%s" font-size="10" fill="#374151">%.3g</text>', gx, mt + ph + 16, FONT, dx)
      end

      out << %(  <text x="#{ml + pw / 2}" y="#{height - 14}" text-anchor="middle" font-family="#{FONT}" font-size="12" fill="#111827">#{esc(xlabel)}</text>)
      out << %(  <text x="18" y="#{mt + ph / 2}" text-anchor="middle" font-family="#{FONT}" font-size="12" fill="#111827" transform="rotate(-90 18 #{mt + ph / 2})">#{esc(ylabel)}</text>)

      if ref_y && (!log_y || ref_y > 0.0)
        py = mt + ph - ((safe_tx(ref_y, log_y) - ymin) / (ymax - ymin)) * ph
        out << format('  <line x1="%d" y1="%.1f" x2="%d" y2="%.1f" stroke="#6b7280" stroke-width="1.2" stroke-dasharray="5,4"/>', ml, py, ml + pw, py)
        out << format('  <text x="%d" y="%.1f" text-anchor="end" font-family="%s" font-size="10" fill="#4b5563">%s</text>', ml + pw - 6, py - 4.0, FONT, esc(ref_label)) if ref_label && !ref_label.empty?
      end

      series.each do |sr|
        col = sr[:color] || '#2563eb'
        pts = []; coords = []
        sr[:x].each_with_index do |xv, i|
          yv = sr[:y][i]
          next unless xv.finite? && yv.finite? && (!log_x || xv > 0.0) && (!log_y || yv > 0.0)

          px = ml + ((safe_tx(xv, log_x) - xmin) / (xmax - xmin)) * pw
          py = mt + ph - ((safe_tx(yv, log_y) - ymin) / (ymax - ymin)) * ph
          pts << format('%.1f,%.1f', px, py)
          coords << [px, py, yv, sr[:yerr] ? sr[:yerr][i] : nil]
        end
        if sr.fetch(:line, true) && pts.length >= 2
          dash = sr[:dashed] ? ' stroke-dasharray="6,4"' : ''
          out << %(  <polyline fill="none" stroke="#{col}" stroke-width="2"#{dash} points="#{pts.join(' ')}"/>)
        end
        if sr[:yerr] && !log_y
          coords.each do |px, _py, yv, ev|
            next unless ev&.finite? && ev > 0.0

            py1 = mt + ph - ((yv - ev.abs - ymin) / (ymax - ymin)) * ph
            py2 = mt + ph - ((yv + ev.abs - ymin) / (ymax - ymin)) * ph
            out << format('  <line x1="%.1f" y1="%.1f" x2="%.1f" y2="%.1f" stroke="%s" stroke-width="1.2"/>', px, py1, px, py2, col)
          end
        end
        if sr.fetch(:points, true)
          coords.each { |px, py, _| out << format('  <circle cx="%.1f" cy="%.1f" r="2.8" fill="%s" stroke="#ffffff" stroke-width="0.7"/>', px, py, col) }
        end
      end

      unless series.empty?
        lx = ml + pw - 208; ly = mt + 10
        out << %(  <rect x="#{lx}" y="#{ly}" width="200" height="#{16 * series.length + 10}" rx="4" fill="#ffffff" fill-opacity="0.92" stroke="#d1d5db"/>)
        series.each_with_index do |sr, si|
          cy = ly + 15 + si * 16
          dash = sr[:dashed] ? ' stroke-dasharray="4,3"' : ''
          out << %(  <line x1="#{lx + 8}" y1="#{cy - 3}" x2="#{lx + 26}" y2="#{cy - 3}" stroke="#{sr[:color] || '#2563eb'}" stroke-width="2.2"#{dash}/>)
          out << %(  <text x="#{lx + 32}" y="#{cy}" font-family="#{FONT}" font-size="10" fill="#1f2937">#{esc(sr[:label])}</text>)
        end
      end
      out << '</svg>'
      File.write(path, "#{out.join("\n")}\n")
    end

    def write_bars(path, title:, subtitle: '', ylabel:, labels:, vals:, errs: nil, colors: nil, log_y: false)
      FileUtils.mkdir_p(File.dirname(path))
      w = 760; h = 460; ml = 80; mr = 30; mt = 62; mb = 74
      pw = w - ml - mr; ph = h - mt - mb

      if log_y
        lvs = vals.map { |v| safe_tx(v > 1e-12 ? v : 1e-12, true) }
        ymin = lvs.min - 0.3; ymax = lvs.max + 0.3
      else
        lows = vals.each_with_index.map { |v, i| v - (errs ? errs[i].to_f.abs : 0.0) }
        highs = vals.each_with_index.map { |v, i| v + (errs ? errs[i].to_f.abs : 0.0) }
        ymin = [0.0, lows.min].min; ymax = highs.max
        ymax = ymin + 1.0 if ymin >= ymax
        ymax += 0.14 * (ymax - ymin)
      end

      out = plot_header(w, h, title, subtitle)
      out << %(  <rect x="#{ml}" y="#{mt}" width="#{pw}" height="#{ph}" fill="#ffffff" stroke="#9ca3af"/>)
      draw_y_ticks(out, ml, mt, pw, ph, ymin, ymax, log_y)

      slot = pw.to_f / [labels.length, 1].max
      bw = slot * 0.56
      y0_px = log_y ? (mt + ph) : [mt + ph - ((0.0 - ymin) / (ymax - ymin)) * ph, mt + ph].min

      labels.each_with_index do |lbl, i|
        cx = ml + (i + 0.5) * slot
        tv = log_y ? safe_tx(vals[i] > 1e-12 ? vals[i] : 1e-12, true) : vals[i]
        py = mt + ph - ((tv - ymin) / (ymax - ymin)) * ph
        top = [py, y0_px].min; bh = (y0_px - py).abs
        out << format('  <rect x="%.1f" y="%.1f" width="%.1f" height="%.1f" fill="%s" fill-opacity="0.85" stroke="#1f2937" stroke-width="0.8"/>', cx - 0.5 * bw, top, bw, bh, colors ? colors[i] : '#2563eb')
        if errs && errs[i]&.positive? && !log_y
          py1 = mt + ph - ((vals[i] - errs[i] - ymin) / (ymax - ymin)) * ph
          py2 = mt + ph - ((vals[i] + errs[i] - ymin) / (ymax - ymin)) * ph
          out << format('  <line x1="%.1f" y1="%.1f" x2="%.1f" y2="%.1f" stroke="#111827" stroke-width="1.4"/>', cx, py1, cx, py2)
        end
        out << format('  <text x="%.1f" y="%.1f" text-anchor="middle" font-family="%s" font-size="9.5" fill="#111827">%.3g</text>', cx, top - 5.0, FONT, vals[i])
        out << format('  <text x="%.1f" y="%d" text-anchor="middle" font-family="%s" font-size="10" fill="#374151">%s</text>', cx, mt + ph + 18, FONT, esc(lbl))
      end

      out << %(  <text x="18" y="#{mt + ph / 2}" text-anchor="middle" font-family="#{FONT}" font-size="12" fill="#111827" transform="rotate(-90 18 #{mt + ph / 2})">#{esc(ylabel)}</text>)
      out << '</svg>'
      File.write(path, "#{out.join("\n")}\n")
    end

    def write_heatmap(path, matrix, row_labels:, col_labels:, title:, subtitle: '', xlabel:, ylabel:)
      FileUtils.mkdir_p(File.dirname(path))
      nr = matrix.length; nc = matrix[0].length
      ml = 78; mr = 30; mt = 64; mb = 56; cw = 48; ch = 48
      pw = nc * cw; ph = nr * ch
      w = ml + pw + mr; h = mt + ph + mb
      vmax = [matrix.flatten.max.to_f, 1e-12].max

      out = plot_header(w, h, title, subtitle)
      nr.times do |r|
        nc.times do |c|
          v = [[matrix[r][c].to_f / vmax, 0.0].max, 1.0].min
          hex = format('#%02x%02x%02x', (240 - 195 * v).round, (245 - 170 * v).round, (255 - 80 * v).round)
          x = ml + c * cw; y = mt + r * ch
          out << %(  <rect x="#{x}" y="#{y}" width="#{cw}" height="#{ch}" fill="#{hex}" stroke="#cbd5e1" stroke-width="0.8"/>)
          out << format('  <text x="%d" y="%d" text-anchor="middle" font-family="%s" font-size="10" fill="%s">%.2f</text>', x + cw / 2, y + ch / 2 + 3, FONT, v > 0.55 ? '#ffffff' : '#111827', matrix[r][c].to_f)
        end
        out << %(  <text x="#{ml - 8}" y="#{mt + r * ch + ch / 2 + 4}" text-anchor="end" font-family="#{FONT}" font-size="10" fill="#374151">#{esc(row_labels[r])}</text>)
      end
      nc.times { |c| out << %(  <text x="#{ml + c * cw + cw / 2}" y="#{mt + ph + 16}" text-anchor="middle" font-family="#{FONT}" font-size="10" fill="#374151">#{esc(col_labels[c])}</text>) }
      out << %(  <text x="#{ml + pw / 2}" y="#{h - 14}" text-anchor="middle" font-family="#{FONT}" font-size="12" fill="#111827">#{esc(xlabel)}</text>)
      out << %(  <text x="18" y="#{mt + ph / 2}" text-anchor="middle" font-family="#{FONT}" font-size="12" fill="#111827" transform="rotate(-90 18 #{mt + ph / 2})">#{esc(ylabel)}</text>)
      out << '</svg>'
      File.write(path, "#{out.join("\n")}\n")
    end

    def validate_svg_xml(content, max_bytes: 61_440)
      return [false, 'exceeds_60kb'] if content.bytesize > max_bytes
      return [false, 'missing_xml_decl'] unless content.start_with?('<?xml version="1.0" encoding="UTF-8"?>')
      return [false, 'missing_svg_ns'] unless content.include?('<svg xmlns="http://www.w3.org/2000/svg"')

      stack = []; pos = 0
      body = content.sub(/\A<\?xml[^?]*\?>\s*/, '')
      amp_re = /&(?!amp;|lt;|gt;|quot;|apos;|#\d+;|#x[0-9a-fA-F]+;)/
      while pos < body.length
        lt = body.index('<', pos)
        if lt.nil?
          return [false, 'unescaped_amp_text'] if body[pos..].match?(amp_re)

          break
        end
        return [false, 'unescaped_amp_text'] if body[pos...lt].match?(amp_re)

        gt = body.index('>', lt + 1)
        return [false, 'unclosed_tag'] if gt.nil?

        tag = body[(lt + 1)...gt]
        return [false, 'nested_lt_in_tag'] if tag.include?('<')

        if tag.start_with?('/')
          name = tag[1..].strip
          expected = stack.pop
          return [false, "mismatched_#{name}_vs_#{expected}"] if expected != name
        elsif !tag.end_with?('/')
          name = tag.split(/\s+/, 2).first
          return [false, 'empty_tag'] if name.nil? || name.empty?

          stack.push(name)
        end
        pos = gt + 1
      end
      return [false, "unclosed_#{stack.join(',')}"] unless stack.empty?

      [true, 'ok']
    end
  end
end
