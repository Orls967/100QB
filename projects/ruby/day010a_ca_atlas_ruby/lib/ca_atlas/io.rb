# frozen_string_literal: true

require 'json'
require 'fileutils'
require_relative 'stats'
require_relative 'svg'

module CAAtlas
  # Output routing, CSV emission, FNV-1a determinism tracking, automated anti-vacuous
  # auditing (CSV + spacetime diagram checks), gallery HTML generation, and results.json.
  module IOAudit
    EXEMPT_PARAM_COLS = %w[
      stage step steps t width w height h n k r rule code bits op_count
      trials reps repeat workers id name label family class expected_class
      actual_class rule_str len symmetry_orbit status reason file path kind
      bytes rows cols fnv1a pass bit_exact exact_roundtrip mismatches violations
      total_covered cycle_parity goe_match is_linear is_surjective_z is_injective_z
      hedlund_balanced simple_balanced ant_class highway_detected reversed_ok
      max_n rules_checked ci95_bound n_rules seeds raw_bytes converged
    ].freeze

    class RunContext
      attr_accessor :scale, :workers, :ruby_lines, :ruby_ver, :arch, :cores,
                    :stages, :files, :criteria, :vacuous_flags, :metrics,
                    :total_elapsed_sec, :selftest_ok, :svg_catalog, :analytic_blank_rules

      def initialize(scale: 'full', workers: 4, ruby_lines: 0, ruby_ver: '', arch: '', cores: 4)
        @scale = scale
        @workers = workers
        @ruby_lines = ruby_lines
        @ruby_ver = ruby_ver
        @arch = arch
        @cores = cores
        @stages = []
        @files = []
        @criteria = {}
        @vacuous_flags = []
        @metrics = {}
        @svg_catalog = []
        @analytic_blank_rules = []
        @total_elapsed_sec = 0.0
        @selftest_ok = false
        @det_hash = Stats::FNV_OFFSET
      end

      def small?
        @scale == 'small'
      end

      # Route outputs safely: SCALE=small never overwrites official full outputs.
      def out_path(rel)
        small? ? File.join('out_small', rel.sub(%r{\Aout/}, '')) : rel
      end

      def fig_path(filename)
        if small?
          File.join('tmp', 'small_figures', filename)
        else
          File.join('..', '..', '..', 'outputs', 'figures', filename)
        end
      end

      def day_output_path(filename)
        if small?
          File.join('tmp', 'small_day010a', filename)
        else
          File.join('..', '..', '..', 'outputs', 'day010a', filename)
        end
      end

      def combined_csv_hash_hex
        format('%016x', @det_hash)
      end

      def record_stage(id, name, elapsed_sec, files_written)
        @stages << {
          'id' => id,
          'name' => name,
          'elapsed_sec' => elapsed_sec.round(4),
          'files' => files_written
        }
      end

      def add_criterion(id, status, measured, threshold)
        @criteria[id] = {
          'status' => status,
          'measured' => measured,
          'threshold' => threshold
        }
      end

      def add_flag(stage_id, file, reason)
        @vacuous_flags << { 'stage' => stage_id, 'file' => file, 'reason' => reason }
      end

      def write_csv(stage_id, rel_path, headers, rows, deterministic: true, skip_vacuous: false)
        path = out_path(rel_path)
        FileUtils.mkdir_p(File.dirname(path))
        lines = [headers.join(',')]
        rows.each do |row|
          formatted = row.map do |cell|
            if cell.is_a?(Float)
              if cell.nan? || cell.infinite?
                cell.to_s
              elsif cell != 0.0 && (cell.abs < 1e-4 || cell.abs >= 1e7)
                format('%.6e', cell)
              else
                format('%.8f', cell)
              end
            else
              cell.to_s
            end
          end
          lines << formatted.join(',')
        end
        content = "#{lines.join("\n")}\n"
        File.write(path, content)
        h = Stats.fnv1a_bytes(content)
        audit_csv(stage_id, rel_path, headers, rows) unless skip_vacuous
        @files << {
          'path' => rel_path,
          'kind' => 'csv',
          'bytes' => content.bytesize,
          'rows' => rows.length,
          'cols' => headers.length,
          'fnv1a' => format('%016x', h)
        }
        if deterministic
          @det_hash = Stats.fnv1a_bytes(rel_path, @det_hash)
          @det_hash = Stats.fnv1a_bytes(format('%016x', h), @det_hash)
        end
        path
      end

      def register_svg(stage_id, filename, family: 'general', title: '', subtitle: '',
                       blank_or_full: false, analytic_reason: nil)
        path = fig_path(filename)
        unless File.exist?(path)
          add_flag(stage_id, filename, 'missing_svg')
          return false
        end
        content = File.read(path)
        valid, reason = SVG.validate_svg_xml(content)
        add_flag(stage_id, filename, "invalid_svg_#{reason}") unless valid

        if blank_or_full
          if analytic_reason
            @analytic_blank_rules << { 'stage' => stage_id, 'file' => filename, 'reason' => analytic_reason }
          else
            add_flag(stage_id, filename, 'blank_or_full_diagram_without_analytic_reason')
          end
        end

        rel_repo = small? ? path : "outputs/figures/#{filename}"
        @files << {
          'path' => rel_repo,
          'kind' => 'svg',
          'family' => family,
          'bytes' => content.bytesize,
          'rows' => 0,
          'cols' => 0,
          'fnv1a' => Stats.fnv1a_hex(content)
        }
        @svg_catalog << {
          filename: filename,
          family: family,
          title: title,
          subtitle: subtitle,
          bytes: content.bytesize
        }
        valid
      end

      def audit_csv(stage_id, path, headers, rows)
        if rows.empty?
          add_flag(stage_id, path, 'zero_data_rows')
          return
        end

        headers.each_with_index do |col, ci|
          vals = []
          nonfinite = false
          rows.each do |r|
            v = r[ci]
            next unless v.is_a?(Numeric)

            if v.is_a?(Float) && !v.finite?
              nonfinite = true
            else
              vals << v.to_f
            end
          end

          add_flag(stage_id, path, "non_finite_in_#{col}") if nonfinite
          next if vals.empty?

          # Physical bounds checks
          if col.match?(/\A(density|rho|rho_actual|rho_target|entropy_norm|h_norm|zlib_ratio|violation_frac)\z/)
            add_flag(stage_id, path, "unit_out_of_range_in_#{col}") if vals.any? { |x| x < -1e-9 || x > 1.5 + 1e-6 }
          end
          if col.match?(/\A(elapsed_sec|elapsed_ms|bytes|raw_bytes|comp_bytes|pop_final)\z/)
            add_flag(stage_id, path, "negative_value_in_#{col}") if vals.any? { |x| x < -1e-9 }
          end

          next if EXEMPT_PARAM_COLS.include?(col)
          next if col.match?(/(theory|exact|analytic|ref|target|expected|limit|match|diff|err|pass|flag|count|size|orbit|class|bits)/)

          if vals.length >= 8 && vals.min == vals.max && vals.min.abs > 1e-12
            add_flag(stage_id, path, "constant_measured_col_#{col}=#{vals.min}")
          end
        end
      end

      # Write static HTML atlas gallery (no external JS/CSS) linking all SVGs cleanly.
      def write_gallery_html
        path = day_output_path('atlas_index.html')
        FileUtils.mkdir_p(File.dirname(path))

        by_family = @svg_catalog.group_by { |e| e[:family] }
        order = %w[E1_seed E1_rand E2 E3 E4 E5 E6 E7 E8 Analysis]
        families = (order + by_family.keys).uniq.select { |f| by_family.key?(f) }

        nav_links = families.map do |fam|
          %(<a class="pill" href="#fam-#{fam}">#{fam} (#{by_family[fam].length})</a>)
        end.join("\n        ")

        sections = families.map do |fam|
          items = by_family[fam]
          cards = items.map do |item|
            href = small? ? "../../#{fig_path(item[:filename])}" : "../figures/#{item[:filename]}"
            <<~HTML.chomp
              <div class="card">
                <a href="#{SVG.esc(href)}">
                  <img src="#{SVG.esc(href)}" alt="#{SVG.esc(item[:title])}" loading="lazy" />
                </a>
                <div class="meta"><strong>#{SVG.esc(item[:title])}</strong><span>#{SVG.esc(item[:subtitle])}</span></div>
              </div>
            HTML
          end.join("\n          ")
          <<~SEC
            <section id="fam-#{fam}">
              <h2>#{fam} &mdash; #{items.length} SVG</h2>
              <div class="grid">
                #{cards}
              </div>
            </section>
          SEC
        end.join("\n")

        html = <<~HTML
          <!DOCTYPE html>
          <html lang="id">
          <head>
            <meta charset="UTF-8" />
            <meta name="viewport" content="width=device-width, initial-scale=1.0" />
            <title>Atlas Automata Seluler (day010a) — #{@svg_catalog.length} SVG</title>
            <style>
              body { font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", sans-serif; margin: 24px; background: #f8fafc; color: #0f172a; }
              header { border-bottom: 2px solid #cbd5e1; padding-bottom: 16px; margin-bottom: 20px; }
              h1 { margin: 0 0 8px 0; font-size: 24px; }
              .nav { display: flex; flex-wrap: wrap; gap: 8px; margin-top: 12px; }
              .pill { background: #1e293b; color: #f8fafc; padding: 6px 12px; border-radius: 6px; text-decoration: none; font-size: 13px; }
              .pill:hover { background: #2563eb; }
              section { margin-top: 28px; }
              h2 { font-size: 18px; border-left: 4px solid #2563eb; padding-left: 10px; }
              .grid { display: grid; grid-template-columns: repeat(auto-fill, minmax(220px, 1fr)); gap: 12px; }
              .card { background: #ffffff; border: 1px solid #cbd5e1; border-radius: 6px; padding: 8px; }
              .card img { width: 100%; height: auto; display: block; border: 1px solid #e2e8f0; }
              .meta { margin-top: 6px; font-size: 11px; color: #334155; display: flex; flex-direction: column; gap: 2px; }
            </style>
          </head>
          <body>
            <header>
              <h1>Atlas Automata Seluler (day010a) &mdash; Ruby Stdlib</h1>
              <p>Total #{@svg_catalog.length} SVG tervalidasi XML &middot; 85 tahap (S01&ndash;S85) &middot; Keluarga E1&ndash;E8 &middot; Tanpa JavaScript eksternal</p>
              <nav class="nav">
                #{nav_links}
              </nav>
            </header>
            #{sections}
          </body>
          </html>
        HTML

        File.write(path, html)
        path
      end

      # Verify every href/src relative image/SVG link in atlas_index.html resolves to an existing file.
      def check_gallery_links(gallery_path)
        content = File.read(gallery_path)
        base_dir = File.dirname(gallery_path)
        targets = content.scan(/(?:href|src)="([^"]+)"/).flatten.reject { |t| t.start_with?('#', 'http') }
        broken = []
        targets.uniq.each do |rel|
          full = File.expand_path(rel, base_dir)
          broken << rel unless File.exist?(full)
        end
        { total_links: targets.length, unique_targets: targets.uniq.length, broken: broken }
      end

      def write_results_json
        path = day_output_path('results.json')
        FileUtils.mkdir_p(File.dirname(path))
        n_csv = @files.count { |f| f['kind'] == 'csv' }
        n_svg = @files.count { |f| f['kind'] == 'svg' }
        csv_bytes = @files.select { |f| f['kind'] == 'csv' }.sum { |f| f['bytes'] }
        svg_bytes = @files.select { |f| f['kind'] == 'svg' }.sum { |f| f['bytes'] }

        fam_counts = Hash.new(0)
        @files.each do |f|
          fam = f['family'] || (f['path'].start_with?('out/e1_rules') ? 'E1_csv' : 'stage_csv')
          fam_counts[fam] += 1
        end

        n_pass = @criteria.values.count { |c| c['status'] == 'tercapai' }
        n_part = @criteria.values.count { |c| c['status'] == 'sebagian' }
        n_other = @criteria.size - n_pass - n_part

        payload = {
          'session' => 'day010a',
          'project_path' => 'projects/ruby/day010a_ca_atlas_ruby',
          'scale' => @scale,
          'master_seed' => RNG::MASTER_SEED,
          'workers' => @workers,
          'run_completed_without_errors' => true,
          'machine' => {
            'arch' => @arch,
            'cores' => @cores,
            'ruby_version' => @ruby_ver
          },
          'code_metrics' => {
            'ruby_lines' => @ruby_lines,
            'stages_completed' => @stages.length,
            'total_output_files' => @files.length + 2,
            'csv_files' => n_csv,
            'svg_files' => n_svg,
            'csv_total_bytes' => csv_bytes,
            'svg_total_bytes' => svg_bytes,
            'files_per_family' => fam_counts,
            'total_elapsed_sec' => @total_elapsed_sec.round(4)
          },
          'determinism' => {
            'combined_deterministic_csv_fnv1a' => combined_csv_hash_hex,
            'workers_1_2_4_identical' => @metrics.fetch(:c16_workers_identical, false),
            'two_runs_identical' => @metrics.fetch(:c16_runs_identical, false),
            'worker_hash_1p' => @metrics.fetch(:c16_hash_1p, ''),
            'worker_hash_2p' => @metrics.fetch(:c16_hash_2p, ''),
            'worker_hash_4p' => @metrics.fetch(:c16_hash_4p, '')
          },
          'criteria_summary' => {
            'total' => @criteria.size,
            'tercapai' => n_pass,
            'sebagian' => n_part,
            'lainnya' => n_other
          },
          'criteria' => @criteria,
          'vacuous_flags' => @vacuous_flags,
          'analytic_blank_diagrams_count' => @analytic_blank_rules.length,
          'stages' => @stages
        }
        File.write(path, "#{JSON.pretty_generate(payload)}\n")
        true
      end
    end
  end
end
