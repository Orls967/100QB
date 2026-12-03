# frozen_string_literal: true

module BocpdChangePoint
  module Svg
    module_function

    def r2(v)
      v.to_f.round(2)
    end

    def xml_escape(str)
      str.to_s.gsub('&', '&amp;').gsub('<', '&lt;').gsub('>', '&gt;').gsub('"', '&quot;')
    end

    def line_chart_svg(title:, xlab:, ylab:, series:, width: 640, height: 360)
      pad_l = 65.0
      pad_r = 25.0
      pad_t = 40.0
      pad_b = 50.0
      pw = width - pad_l - pad_r
      ph = height - pad_t - pad_b

      all_x = series.flat_map { |s| s[:xs] }
      all_y = series.flat_map { |s| s[:ys] }
      xmin = all_x.min.to_f
      xmax = all_x.max.to_f
      ymin = all_y.min.to_f
      ymax = all_y.max.to_f
      xmax += 1.0 if (xmax - xmin).abs < 1e-12
      ymax += 1.0 if (ymax - ymin).abs < 1e-12

      sx = ->(x) { pad_l + (x - xmin) / (xmax - xmin) * pw }
      sy = ->(y) { pad_t + ph - (y - ymin) / (ymax - ymin) * ph }

      lines = []
      lines << %(<?xml version="1.0" encoding="UTF-8"?>)
      lines << %(<svg xmlns="http://www.w3.org/2000/svg" width="#{width}" height="#{height}" viewBox="0 0 #{width} #{height}">)
      lines << %(<rect width="#{width}" height="#{height}" fill="#ffffff"/>)
      lines << %(<text x="#{r2(width / 2.0)}" y="24" text-anchor="middle" font-family="sans-serif" font-size="14" font-weight="bold" fill="#111827">#{xml_escape(title)}</text>)

      # Grid & axes
      5.times do |i|
        frac = i / 4.0
        yv = ymin + frac * (ymax - ymin)
        yp = r2(sy.call(yv))
        lines << %(<line x1="#{r2(pad_l)}" y1="#{yp}" x2="#{r2(pad_l + pw)}" y2="#{yp}" stroke="#e5e7eb" stroke-width="1"/>)
        lines << %(<text x="#{r2(pad_l - 8)}" y="#{r2(yp + 4)}" text-anchor="end" font-family="sans-serif" font-size="10" fill="#4b5563">#{yv.round(2)}</text>)
      end
      5.times do |i|
        frac = i / 4.0
        xv = xmin + frac * (xmax - xmin)
        xp = r2(sx.call(xv))
        lines << %(<line x1="#{xp}" y1="#{r2(pad_t)}" x2="#{xp}" y2="#{r2(pad_t + ph)}" stroke="#e5e7eb" stroke-width="1"/>)
        lines << %(<text x="#{xp}" y="#{r2(pad_t + ph + 16)}" text-anchor="middle" font-family="sans-serif" font-size="10" fill="#4b5563">#{xv.round(2)}</text>)
      end
      lines << %(<rect x="#{r2(pad_l)}" y="#{r2(pad_t)}" width="#{r2(pw)}" height="#{r2(ph)}" fill="none" stroke="#9ca3af" stroke-width="1"/>)
      lines << %(<text x="#{r2(pad_l + pw / 2.0)}" y="#{r2(height - 10)}" text-anchor="middle" font-family="sans-serif" font-size="11" fill="#374151">#{xml_escape(xlab)}</text>)
      lines << %(<text x="16" y="#{r2(pad_t + ph / 2.0)}" text-anchor="middle" font-family="sans-serif" font-size="11" fill="#374151" transform="rotate(-90 16 #{r2(pad_t + ph / 2.0)})">#{xml_escape(ylab)}</text>)

      series.each_with_index do |s, idx|
        pts = s[:xs].zip(s[:ys]).map { |x, y| "#{r2(sx.call(x))},#{r2(sy.call(y))}" }.join(' ')
        col = s[:color] || '#2563eb'
        dash = s[:dash] ? %( stroke-dasharray="#{s[:dash]}") : ''
        lines << %(<polyline fill="none" stroke="#{col}" stroke-width="2"#{dash} points="#{pts}"/>)
        lx = pad_l + 10 + idx * 145
        ly = pad_t + 16
        lines << %(<line x1="#{r2(lx)}" y1="#{r2(ly - 4)}" x2="#{r2(lx + 18)}" y2="#{r2(ly - 4)}" stroke="#{col}" stroke-width="2"#{dash}/>)
        lines << %(<text x="#{r2(lx + 24)}" y="#{r2(ly)}" font-family="sans-serif" font-size="10" fill="#111827">#{xml_escape(s[:label])}</text>)
      end

      lines << '</svg>'
      lines.join("\n")
    end

    def heatmap_svg(title:, rows:, cols:, values:, labels:, width: 640, height: 360)
      pad_l = 120.0
      pad_r = 25.0
      pad_t = 45.0
      pad_b = 55.0
      pw = width - pad_l - pad_r
      ph = height - pad_t - pad_b
      cw = pw / cols.size
      ch = ph / rows.size

      colors = {
        cusum: '#2563eb',
        bocpd_gaussian: '#16a34a',
        bocpd_student_t: '#dc2626'
      }

      lines = []
      lines << %(<?xml version="1.0" encoding="UTF-8"?>)
      lines << %(<svg xmlns="http://www.w3.org/2000/svg" width="#{width}" height="#{height}" viewBox="0 0 #{width} #{height}">)
      lines << %(<rect width="#{width}" height="#{height}" fill="#ffffff"/>)
      lines << %(<text x="#{r2(width / 2.0)}" y="24" text-anchor="middle" font-family="sans-serif" font-size="14" font-weight="bold" fill="#111827">#{xml_escape(title)}</text>)

      rows.each_with_index do |rname, ri|
        y = r2(pad_t + ri * ch)
        lines << %(<text x="#{r2(pad_l - 8)}" y="#{r2(y + ch * 0.55)}" text-anchor="end" font-family="sans-serif" font-size="10" fill="#111827">#{xml_escape(rname)}</text>)
        cols.each_with_index do |cname, ci|
          x = r2(pad_l + ci * cw)
          w_key = values[ri][ci]
          col = colors[w_key] || '#6b7280'
          txt = labels[ri][ci]
          lines << %(<rect x="#{x}" y="#{y}" width="#{r2(cw - 2)}" height="#{r2(ch - 2)}" fill="#{col}" fill-opacity="0.82" rx="3"/>)
          lines << %(<text x="#{r2(x + cw * 0.5)}" y="#{r2(y + ch * 0.58)}" text-anchor="middle" font-family="sans-serif" font-size="10" fill="#ffffff" font-weight="bold">#{xml_escape(txt)}</text>)
          if ri == rows.size - 1
            lines << %(<text x="#{r2(x + cw * 0.5)}" y="#{r2(pad_t + ph + 16)}" text-anchor="middle" font-family="sans-serif" font-size="10" fill="#374151">#{xml_escape(cname)}</text>)
          end
        end
      end

      # Legend
      [['cusum', '#2563eb'], ['bocpd_gaussian', '#16a34a'], ['bocpd_student_t', '#dc2626']].each_with_index do |(nm, c), i|
        lx = pad_l + i * 155
        ly = height - 18
        lines << %(<rect x="#{r2(lx)}" y="#{r2(ly - 9)}" width="10" height="10" fill="#{c}"/>)
        lines << %(<text x="#{r2(lx + 14)}" y="#{r2(ly)}" font-family="sans-serif" font-size="10" fill="#111827">#{nm}</text>)
      end

      lines << '</svg>'
      lines.join("\n")
    end

    def generate_all(out_dir, anchors_res, grid_res)
      files = []

      # 1. Sample BOCPD run-length posterior mean on a synthetic 2-changepoint stream
      rng = Rng.new(20_261_203)
      xs_demo = Array.new(120) do |t|
        if t < 40
          rng.normal
        elsif t < 80
          rng.normal + 1.5
        else
          rng.normal * 2.0
        end
      end
      demo_res = Bocpd.run(xs_demo, NigModel.new, ConstantHazard.new(1.0 / 40.0))
      ts = (1..120).to_a
      mean_rl = demo_res[:run_length_posteriors].map do |p|
        s = 0.0
        p.each_with_index { |pr, r| s += r * pr }
        s
      end
      cp_prob = demo_res[:run_length_posteriors].map do |p|
        p[0..[9, p.size - 1].min].sum
      end

      files << write_svg(out_dir, '01_demo_stream.svg', line_chart_svg(
        title: 'Synthetic Return Stream (jumps at t=40, t=80)',
        xlab: 't', ylab: 'x_t',
        series: [{ label: 'x_t', xs: ts, ys: xs_demo, color: '#2563eb' }]
      ))
      files << write_svg(out_dir, '02_bocpd_expected_run_length.svg', line_chart_svg(
        title: 'BOCPD Posterior Expected Run-Length E[r_t | x_{1:t}]',
        xlab: 't', ylab: 'E[r_t]',
        series: [{ label: 'E[r_t]', xs: ts, ys: mean_rl, color: '#16a34a' }]
      ))
      files << write_svg(out_dir, '03_bocpd_cp_prob_k10.svg', line_chart_svg(
        title: 'BOCPD Recent Changepoint Prob P(r_t < 10 | x_{1:t})',
        xlab: 't', ylab: 'Probability',
        series: [{ label: 'P(r_t < 10)', xs: ts, ys: cp_prob, color: '#dc2626' }]
      ))

      # 4. Offline Fearnhead changepoint posterior on the same demo stream
      off = Offline.fearnhead(xs_demo, NigModel.new, ConstantHazard.new(1.0 / 40.0))
      files << write_svg(out_dir, '04_fearnhead_offline_posterior.svg', line_chart_svg(
        title: 'Fearnhead Offline Posterior P(c_t = 1 | x_{1:T})',
        xlab: 't', ylab: 'P(c_t=1)',
        series: [{ label: 'Offline CP', xs: (1...120).to_a, ys: off[:cp_posteriors], color: '#7c3aed' }]
      ))

      # 5. ARL0 curve vs h_c (Brook-Evans vs Siegmund)
      hcs = (2..12).map { |i| i * 0.5 }
      be_vals = hcs.map { |hc| Math.log10(Arl.brook_evans_onesided(hc, k: 0.5, delta: 0.0, n_quad: 32)) }
      sg_vals = hcs.map { |hc| Math.log10(Arl.siegmund_onesided(hc, k: 0.5, delta: 0.0)) }
      files << write_svg(out_dir, '05_arl0_brook_evans_vs_siegmund.svg', line_chart_svg(
        title: 'One-sided CUSUM log10(ARL0): Brook-Evans vs Siegmund (k=0.5)',
        xlab: 'Threshold h_c', ylab: 'log10(ARL0)',
        series: [
          { label: 'Brook-Evans (N=32)', xs: hcs, ys: be_vals, color: '#2563eb' },
          { label: 'Siegmund', xs: hcs, ys: sg_vals, color: '#dc2626', dash: '5,3' }
        ]
      ))

      # 6. ARL1 vs delta for h_c at ARL0=500
      hc500 = grid_res[:calibration][500][:cusum_hc]
      deltas = [0.0, 0.25, 0.5, 0.75, 1.0, 1.5, 2.0]
      arl1_be = deltas.map { |d| Arl.brook_evans_onesided(hc500, k: 0.5, delta: d, n_quad: 32) }
      arl1_sg = deltas.map { |d| Arl.siegmund_onesided(hc500, k: 0.5, delta: d) }
      files << write_svg(out_dir, '06_arl1_vs_shift_delta.svg', line_chart_svg(
        title: "One-sided CUSUM ARL1 vs Mean Shift (h_c=#{hc500.round(3)})",
        xlab: 'Shift delta (sigma)', ylab: 'ARL1',
        series: [
          { label: 'Brook-Evans', xs: deltas, ys: arl1_be, color: '#2563eb' },
          { label: 'Siegmund', xs: deltas, ys: arl1_sg, color: '#dc2626', dash: '5,3' }
        ]
      ))

      # 7-10. Delay-ARL0 frontiers for gaussian_iid across jump types
      %i[mean_0_5 mean_1_0 var_2x mixed_unknown].each_with_index do |jtype, jidx|
        rows = grid_res[:delay_rows].select { |r| r[:jump_type] == jtype && r[:noise_spec] == :gaussian_iid }
                                    .sort_by { |r| r[:arl0_target] }
        xs = rows.map { |r| Math.log10(r[:arl0_target].to_f) }
        files << write_svg(out_dir, format('%02d_frontier_%s.svg', 7 + jidx, jtype), line_chart_svg(
          title: "Delay vs log10(ARL0) Frontier (gaussian_iid, #{jtype})",
          xlab: 'log10(ARL0)', ylab: 'Mean Delay (steps)',
          series: [
            { label: 'CUSUM', xs: xs, ys: rows.map { |r| r[:cusum][:delay] }, color: '#2563eb' },
            { label: 'BOCPD-Gauss', xs: xs, ys: rows.map { |r| r[:bocpd_gaussian][:delay] }, color: '#16a34a' },
            { label: 'BOCPD-t4', xs: xs, ys: rows.map { |r| r[:bocpd_student_t][:delay] }, color: '#dc2626' }
          ]
        ))
      end

      # 11. Misspecification False Alarm Rate at ARL0=500 across 5 noise specs
      ic_rows = grid_res[:in_control_rows].select { |r| r[:arl0_target] == 500 }
      n_idx = (0...ic_rows.size).to_a
      files << write_svg(out_dir, '11_misspec_far_arl500.svg', line_chart_svg(
        title: 'False Alarm Rate (T=200, ARL0=500) Across Noise Specs',
        xlab: 'Noise Index (0:Gauss, 1:t3, 2:t5, 3:GARCH, 4:AR1)', ylab: 'FAR (T<=200)',
        series: [
          { label: 'CUSUM', xs: n_idx, ys: ic_rows.map { |r| r[:res][:cusum][:far] }, color: '#2563eb' },
          { label: 'BOCPD-Gauss', xs: n_idx, ys: ic_rows.map { |r| r[:res][:bocpd_gaussian][:far] }, color: '#16a34a' },
          { label: 'BOCPD-t4', xs: n_idx, ys: ic_rows.map { |r| r[:res][:bocpd_student_t][:far] }, color: '#dc2626' }
        ]
      ))

      # 12. Winner map heatmap at ARL0=500
      rows_500 = grid_res[:delay_rows].select { |r| r[:arl0_target] == 500 }
      jumps = Detectors::JUMP_TYPES.map(&:to_s)
      noises = Detectors::NOISE_SPECS.map(&:to_s)
      w_mat = Detectors::JUMP_TYPES.map do |j|
        Detectors::NOISE_SPECS.map do |n|
          cell = rows_500.find { |r| r[:jump_type] == j && r[:noise_spec] == n }
          cell[:winner]
        end
      end
      l_mat = Detectors::JUMP_TYPES.map do |j|
        Detectors::NOISE_SPECS.map do |n|
          cell = rows_500.find { |r| r[:jump_type] == j && r[:noise_spec] == n }
          w = cell[:winner]
          cell[w][:delay].round(1).to_s
        end
      end
      files << write_svg(out_dir, '12_winner_map_arl500.svg', heatmap_svg(
        title: 'Winner Map & Mean Delay (ARL0 = 500)',
        rows: jumps, cols: noises, values: w_mat, labels: l_mat
      ))

      # 13. Anchor A1 quadrature convergence
      q_ns = anchors_res[:a1][:quad_ns]
      q_errs = anchors_res[:a1][:quad_errs].map { |e| Math.log10([e, 1e-16].max) }
      files << write_svg(out_dir, '13_anchor_a1_quad_conv.svg', line_chart_svg(
        title: 'A1 NIG 2D Gauss-Legendre Convergence',
        xlab: 'Quadrature points N', ylab: 'log10(|error|)',
        series: [{ label: '2D GL Error', xs: q_ns, ys: q_errs, color: '#2563eb' }]
      ))

      # 14. Anchor A5 Brook-Evans Nystrom convergence
      be_ns = anchors_res[:a5][:nystrom_ns]
      be_errs = anchors_res[:a5][:nystrom_diffs].map { |e| Math.log10([e, 1e-16].max) }
      files << write_svg(out_dir, '14_anchor_a5_nystrom_conv.svg', line_chart_svg(
        title: 'A5 Brook-Evans Nystrom Convergence vs N=128',
        xlab: 'Quadrature points N', ylab: 'log10(|ARL(N) - ARL(128)|)',
        series: [{ label: 'Nystrom Diff', xs: be_ns, ys: be_errs, color: '#16a34a' }]
      ))

      write_gallery(out_dir, files)
      files
    end

    def write_svg(out_dir, filename, content)
      path = File.join(out_dir, filename)
      File.write(path, content)
      filename
    end

    def write_gallery(out_dir, svg_files)
      cards = svg_files.map do |f|
        %(<div class="card"><h3>#{xml_escape(f)}</h3><img src="#{xml_escape(f)}" alt="#{xml_escape(f)}"/></div>)
      end.join("\n")

      html = <<~HTML
        <!DOCTYPE html>
        <html lang="id">
        <head>
          <meta charset="utf-8"/>
          <title>Day 014g — BOCPD vs CUSUM Gallery</title>
          <style>
            body { font-family: system-ui, sans-serif; margin: 24px; background: #f9fafb; color: #111827; }
            .grid { display: grid; grid-template-columns: repeat(auto-fit, minmax(520px, 1fr)); gap: 18px; }
            .card { background: #fff; border: 1px solid #e5e7eb; border-radius: 8px; padding: 12px; }
            .card h3 { margin: 0 0 8px 0; font-size: 14px; }
            .card img { width: 100%; height: auto; display: block; }
          </style>
        </head>
        <body>
          <h1>Day 014g — BOCPD vs CUSUM (Ruby Murni)</h1>
          <div class="grid">
            #{cards}
          </div>
        </body>
        </html>
      HTML
      File.write(File.join(out_dir, 'index.html'), html)
    end
  end
end
