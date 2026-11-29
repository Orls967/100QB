# frozen_string_literal: true

require 'csv'
require 'json'
require 'fileutils'
require_relative 'stats'
require_relative 'svg'

module UrbanFloodAtlas
  # Deterministic CSV/JSON emission, FNV-1a tracking, anti-vacuous auditing,
  # static HTML gallery generation with link checker, and results.json writer.
  module IOAudit
    EXEMPT_PARAM_COLS = %w[
      stage step steps t hour scenario_id sentinel_id rep reps workers
      rain_id cover_id policy_id drainage_id topo_id pair_id node district
      budget total_mm target_mm imp_frac infil_mm_hr rain_mult infil_mult
      area_m2 sub_area_m2 chan_buf_m3 node_rain_m3
      raw_bytes comp_bytes exact_roundtrip id name label family status reason
      file path kind bytes rows cols fnv1a pass worst_node mismatches
      violations n_edges n_outlets visited_nodes is_dag ok scale_factor
      green_alloc green_budget
    ].freeze

    class RunContext
      attr_accessor :scale, :workers, :ruby_lines, :ruby_ver, :arch, :cores,
                    :stages, :files, :criteria, :vacuous_flags, :metrics,
                    :total_elapsed_sec, :selftest_ok, :svg_catalog, :zero_control_notes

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
        @zero_control_notes = []
        @total_elapsed_sec = 0.0
        @selftest_ok = false
        @det_hash = Stats::FNV_OFFSET
      end

      def small?
        @scale == 'small'
      end

      def out_path(rel)
        small? ? File.join('out_small', rel.sub(%r{\Aout/}, '')) : rel
      end

      def fig_path(filename)
        small? ? File.join('tmp', 'small_figures', filename) : File.join('..', '..', '..', 'outputs', 'figures', filename)
      end

      def day_output_path(filename)
        small? ? File.join('tmp', 'small_day010b', filename) : File.join('..', '..', '..', 'outputs', 'day010b', filename)
      end

      def combined_csv_hash_hex
        format('%016x', @det_hash)
      end

      def record_stage(id, name, elapsed_sec, files_written)
        @stages << { 'id' => id, 'name' => name, 'elapsed_sec' => elapsed_sec.round(4), 'files' => files_written }
      end

      def add_criterion(id, status, measured, threshold)
        @criteria[id] = { 'status' => status, 'measured' => measured, 'threshold' => threshold }
      end

      def add_flag(stage_id, file, reason)
        @vacuous_flags << { 'stage' => stage_id, 'file' => file, 'reason' => reason }
      end

      def fmt_cell(cell)
        return cell.to_s unless cell.is_a?(Float)
        return cell.to_s if cell.nan? || cell.infinite?

        (cell != 0.0 && (cell.abs < 1e-4 || cell.abs >= 1e7)) ? format('%.6e', cell) : format('%.6f', cell)
      end

      def write_csv(stage_id, rel_path, headers, rows, deterministic: true, skip_vacuous: false, family: 'stage_csv')
        path = out_path(rel_path)
        dir = File.dirname(path)
        @made_dirs ||= {}
        unless @made_dirs.key?(dir)
          FileUtils.mkdir_p(dir)
          @made_dirs[dir] = true
        end
        # Fast plain-CSV path guarantees byte-identical formatting for numeric / unquoted identifiers
        simple = rows.all? { |r| r.all? { |c| !c.is_a?(String) || !c.match?(/[,"\n\r]/) } }
        content = if simple
                    lines = ["#{headers.join(',')}\n"]
                    rows.each do |r|
                      lines << "#{r.map { |c| fmt_cell(c) }.join(',')}\n"
                    end
                    lines.join
                  else
                    CSV.generate do |csv|
                      csv << headers
                      rows.each { |r| csv << r.map { |c| fmt_cell(c) } }
                    end
                  end
        File.write(path, content)
        h = Stats.fnv1a_bytes(content)
        audit_csv(stage_id, rel_path, headers, rows) unless skip_vacuous
        @files << {
          'path' => rel_path, 'kind' => 'csv', 'family' => family,
          'bytes' => content.bytesize, 'rows' => rows.length, 'cols' => headers.length,
          'fnv1a' => format('%016x', h)
        }
        if deterministic
          @det_hash = Stats.fnv1a_bytes(rel_path, @det_hash)
          @det_hash = Stats.fnv1a_bytes(format('%016x', h), @det_hash)
        end
        path
      end

      def register_prebuilt_svg(stage_id, filename, family, title, subtitle, bytes, fnv1a_hex, valid, reason)
        add_flag(stage_id, filename, "invalid_svg_#{reason}") unless valid
        rel_repo = small? ? fig_path(filename) : "outputs/figures/#{filename}"
        @files << {
          'path' => rel_repo, 'kind' => 'svg', 'family' => family,
          'bytes' => bytes, 'rows' => 0, 'cols' => 0, 'fnv1a' => fnv1a_hex
        }
        @svg_catalog << { filename: filename, family: family, title: title, subtitle: subtitle, bytes: bytes }
        valid
      end

      def register_svg(stage_id, filename, family: 'Analysis', title: '', subtitle: '')
        path = fig_path(filename)
        unless File.exist?(path)
          add_flag(stage_id, filename, 'missing_svg')
          return false
        end
        content = File.read(path)
        valid, reason = SVG.validate_svg_xml(content, max_bytes: 30_720)
        add_flag(stage_id, filename, "invalid_svg_#{reason}") unless valid
        rel_repo = small? ? path : "outputs/figures/#{filename}"
        @files << {
          'path' => rel_repo, 'kind' => 'svg', 'family' => family,
          'bytes' => content.bytesize, 'rows' => 0, 'cols' => 0,
          'fnv1a' => Stats.fnv1a_hex(content)
        }
        @svg_catalog << { filename: filename, family: family, title: title, subtitle: subtitle, bytes: content.bytesize }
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

          if col.match?(/\A(jain_equity|equity)\z/) && vals.any? { |x| x < 0.25 - 1e-6 || x > 1.0 + 1e-6 }
            add_flag(stage_id, path, "equity_out_of_range_in_#{col}")
          end
          if col.match?(/\A(rain_m3|infil_capture_m3|export_m3|final_storage_m3|peak_ponding_m3|max_depth_mm|zone_hours)\z/) && vals.any? { |x| x < -1e-9 }
            add_flag(stage_id, path, "negative_physical_value_in_#{col}")
          end
          if col == 'rel_residual' && vals.any? { |x| x > 1e-9 }
            add_flag(stage_id, path, "water_balance_violation_in_#{col}")
          end
          if col == 'max_edge_util' && vals.any? { |x| x > 1.0 + 1e-9 }
            add_flag(stage_id, path, "channel_capacity_exceeded_in_#{col}")
          end

          next if EXEMPT_PARAM_COLS.include?(col)
          next if col.match?(/(expected|target|analytic|theory|budget|diff|err|residual|pass|match|ok)/)

          if vals.length >= 8 && vals.min == vals.max && vals.min.abs > 1e-12
            add_flag(stage_id, path, "constant_measured_col_#{col}=#{vals.min}")
          end
        end
      end

      def write_gallery_html
        path = day_output_path('atlas_index.html')
        FileUtils.mkdir_p(File.dirname(path))
        by_family = @svg_catalog.group_by { |e| e[:family] }
        order = %w[E1 E2 E3 E4 E5 E6 E7 E8 Analysis]
        families = (order + by_family.keys).uniq.select { |f| by_family.key?(f) }

        nav = families.map { |f| %(<a class="pill" href="#fam-#{f}">#{f} (#{by_family[f].length})</a>) }.join("\n        ")
        secs = families.map do |fam|
          cards = by_family[fam].map do |item|
            href = small? ? "../../#{fig_path(item[:filename])}" : "../figures/#{item[:filename]}"
            <<~HTML.chomp
              <div class="card">
                <a href="#{SVG.esc(href)}"><img src="#{SVG.esc(href)}" alt="#{SVG.esc(item[:title])}" loading="lazy"/></a>
                <div class="meta"><strong>#{SVG.esc(item[:title])}</strong><span>#{SVG.esc(item[:subtitle])}</span></div>
              </div>
            HTML
          end.join("\n          ")
          "<section id=\"fam-#{fam}\"><h2>#{fam} &mdash; #{by_family[fam].length} SVG</h2><div class=\"grid\">\n          #{cards}\n        </div></section>"
        end.join("\n")

        html = <<~HTML
          <!DOCTYPE html>
          <html lang="id">
          <head>
            <meta charset="UTF-8"/>
            <meta name="viewport" content="width=device-width, initial-scale=1.0"/>
            <title>Atlas Genangan Perkotaan Kota Arunika (day010b) — #{@svg_catalog.length} SVG</title>
            <style>
              body { font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", sans-serif; margin: 24px; background: #f8fafc; color: #0f172a; }
              header { border-bottom: 2px solid #cbd5e1; padding-bottom: 14px; margin-bottom: 20px; }
              h1 { margin: 0 0 8px 0; font-size: 22px; }
              .nav { display: flex; flex-wrap: wrap; gap: 8px; margin-top: 10px; }
              .pill { background: #0f172a; color: #f8fafc; padding: 6px 12px; border-radius: 6px; text-decoration: none; font-size: 13px; }
              .pill:hover { background: #2563eb; }
              section { margin-top: 28px; }
              h2 { font-size: 17px; border-left: 4px solid #0284c7; padding-left: 10px; }
              .grid { display: grid; grid-template-columns: repeat(auto-fill, minmax(230px, 1fr)); gap: 12px; }
              .card { background: #ffffff; border: 1px solid #cbd5e1; border-radius: 6px; padding: 8px; }
              .card img { width: 100%; height: auto; display: block; border: 1px solid #e2e8f0; }
              .meta { margin-top: 6px; font-size: 11px; color: #334155; display: flex; flex-direction: column; gap: 2px; }
            </style>
          </head>
          <body>
            <header>
              <h1>Atlas Genangan Perkotaan Kota Arunika (day010b) &mdash; Kota Sintetis</h1>
              <p>Total #{@svg_catalog.length} SVG tervalidasi XML (&le; 30 KB) &middot; 64 tahap (S01&ndash;S64) &middot; 5.120 skenario &middot; Tanpa JS eksternal</p>
              <nav class="nav">#{nav}</nav>
            </header>
            #{secs}
          </body>
          </html>
        HTML
        File.write(path, html)
        path
      end

      def check_gallery_links(gallery_path)
        content = File.read(gallery_path)
        base_dir = File.dirname(gallery_path)
        targets = content.scan(/(?:href|src)="([^"]+)"/).flatten.reject { |t| t.start_with?('#', 'http') }
        broken = targets.uniq.reject { |rel| File.exist?(File.expand_path(rel, base_dir)) }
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
        @files.each { |f| fam_counts[f['family'] || 'other'] += 1 }
        n_pass = @criteria.values.count { |c| c['status'] == 'tercapai' }
        n_part = @criteria.values.count { |c| c['status'] == 'sebagian' }

        payload = {
          'session' => 'day010b',
          'project_path' => 'projects/ruby/day010b_urban_flood_atlas_ruby',
          'scientific_scope' => 'synthetic_city_kota_arunika_no_real_world_claims',
          'scale' => @scale,
          'master_seed' => RNG::MASTER_SEED,
          'workers' => @workers,
          'run_completed_without_errors' => true,
          'machine' => { 'arch' => @arch, 'cores' => @cores, 'ruby_version' => @ruby_ver },
          'code_metrics' => {
            'ruby_effective_lines' => @ruby_lines,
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
            'workers_1_2_4_identical' => @metrics.fetch(:c13_workers_identical, false),
            'two_runs_identical' => @metrics.fetch(:c13_runs_identical, false),
            'worker_hash_1p' => @metrics.fetch(:c13_hash_1p, ''),
            'worker_hash_2p' => @metrics.fetch(:c13_hash_2p, ''),
            'worker_hash_4p' => @metrics.fetch(:c13_hash_4p, '')
          },
          'criteria_summary' => {
            'total' => @criteria.size, 'tercapai' => n_pass,
            'sebagian' => n_part, 'lainnya' => @criteria.size - n_pass - n_part
          },
          'criteria' => @criteria,
          'vacuous_flags' => @vacuous_flags,
          'stages' => @stages
        }
        File.write(path, "#{JSON.pretty_generate(payload)}\n")
        true
      end
    end
  end
end
