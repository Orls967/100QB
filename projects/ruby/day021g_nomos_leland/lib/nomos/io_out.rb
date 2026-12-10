# frozen_string_literal: true

require "csv"
require "digest"
require "fileutils"
require "json"
require "zlib"

module Nomos
  module IoOut
    module_function

    def fmt_det(v)
      return "NaN" if v.is_a?(Float) && v.nan?

      val = v == 0.0 ? 0.0 : v.to_f
      format("%.12g", val)
    end

    def compute_grid_checksum(rows)
      h = 14_695_981_039_346_656_037
      prime = 1_099_511_628_211
      mask = 0xFFFFFFFFFFFFFFFF

      rows.each do |r|
        line = [
          r[:id],
          fmt_det(r[:k_rt]),
          r[:n_steps],
          fmt_det(r[:leland_number]),
          r[:strategy],
          fmt_det(r[:mean_int]),
          fmt_det(r[:se_int]),
          fmt_det(r[:mean_full]),
          fmt_det(r[:tc_pv_mean]),
          fmt_det(r[:sd_int]),
          fmt_det(r[:p5_int]),
          fmt_det(r[:cvar5_int])
        ].join("|") + "\n"

        line.each_byte do |b|
          h ^= b
          h = (h * prime) & mask
        end
      end
      format("0x%016x", h)
    end

    def file_sha256(path)
      return "" unless File.exist?(path)

      Digest::SHA256.file(path).hexdigest
    end

    def count_logic_lines(project_dir)
      total = 0
      catalog = 0
      Dir.glob(File.join(project_dir, "{bin,lib,test}", "**", "*")).sort.each do |path|
        next if File.directory?(path)
        next unless path.end_with?(".rb") || File.basename(path) == "nomos"

        in_const_array = false
        File.readlines(path, chomp: true).each do |raw|
          s = raw.strip
          next if s.empty? || s.start_with?("#")

          total += 1
          if s.match?(/^[A-Z][A-Z0-9_]*\s*=/)
            catalog += 1
            in_const_array = (s.include?("[") && !s.include?("]")) || (s.include?("{") && !s.include?("}"))
          elsif in_const_array
            catalog += 1
            in_const_array = false if s.include?("]") || s.include?("}")
          end
        end
      end
      [total, catalog, total - catalog]
    end

    def count_theory_items(doc_path)
      return [0, 0] unless File.exist?(doc_path)

      in_sec9 = false
      total = 0
      seen = {}
      File.readlines(doc_path, chomp: true).each do |raw|
        s = raw.strip
        if s.start_with?("## 9.")
          in_sec9 = true
          next
        end
        break if in_sec9 && s.start_with?("## 10.")
        next unless in_sec9

        m = s.match(/^\d+\.\s+\*\*([^*]+)\*\*/)
        if m
          total += 1
          seen[m[1].strip.downcase] = true
        end
      end
      [total, seen.size]
    end

    def write_outputs(out_dir, report, grid_rows)
      FileUtils.mkdir_p(out_dir)
      File.write(File.join(out_dir, "results.json"), "#{JSON.pretty_generate(report)}\n")

      csv_str = CSV.generate do |csv|
        unless grid_rows.empty?
          keys = grid_rows.first.keys
          csv << keys.map(&:to_s)
          grid_rows.each do |r|
            csv << keys.map { |k| r[k].is_a?(Float) ? fmt_det(r[k]) : r[k] }
          end
        end
      end

      gz_path = File.join(out_dir, "grid.csv.gz")
      File.open(gz_path, "wb") do |f|
        gz = Zlib::GzipWriter.new(f, Zlib::BEST_COMPRESSION)
        gz.mtime = 0
        gz.write(csv_str)
        gz.close
      end
    end
  end
end
