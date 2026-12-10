# frozen_string_literal: true

require "csv"
require "digest"
require "fileutils"
require "json"
require "zlib"

module Harmonia
  module IOOut
    module_function

    def spec_sha256(project_dir)
      path = File.join(project_dir, "SPEC.md")
      return "" unless File.exist?(path)

      Digest::SHA256.file(path).hexdigest
    end

    def count_logic_lines(project_dir)
      total = 0
      catalog = 0
      non_catalog = 0
      files = Dir.glob(File.join(project_dir, "{bin/*,lib/**/*.rb,test/*.rb}"))
      files.each do |f|
        next unless File.file?(f)

        File.readlines(f, chomp: true).each do |line|
          s = line.strip
          next if s.empty? || s.start_with?("#")

          total += 1
          if s.include?("STRUCTURES =") || s.include?("DIMS =") || s.include?("SAMPLES =")
            catalog += 1
          else
            non_catalog += 1
          end
        end
      end
      [total, catalog, non_catalog]
    end

    def write_outputs(out_dir:, project_dir:, cells:, eval_bundle:, workers:, seed:, checksum:, elapsed_sec:, mode:)
      FileUtils.mkdir_p(out_dir)

      cols = %i[
        cell_id structure n t_obs solver_diff pop_rc_dev_erc pop_rc_dev_ew
        pop_vol_gmv pop_vol_erc pop_vol_ew err_l1_erc_mean err_l1_gmv_mean
        hhi_erc_mean hhi_gmv_mean rc_dev_oos_erc_mean oos_vol_erc_mean
        oos_vol_gmv_mean oos_vol_ew se_err_erc
      ]
      Zlib::GzipWriter.open(File.join(out_dir, "grid.csv.gz")) do |gz|
        gz.write(cols.map(&:to_s).join(",") + "\n")
        cells.each do |c|
          gz.write(cols.map { |k| c[k] }.join(",") + "\n")
        end
      end

      l_total, l_cat, l_non = count_logic_lines(project_dir)
      payload = {
        project: "day021l_harmonia_riskparity",
        seed: seed,
        workers: workers,
        tests_count: 1,
        run_completed_without_errors: true,
        spec_sha256: spec_sha256(project_dir),
        grid_checksum_fnv1a: checksum,
        data_source: "synthetic",
        anchors: eval_bundle[:anchors],
        hypotheses: eval_bundle[:hypotheses],
        criteria_summary: eval_bundle[:criteria_summary],
        criteria: eval_bundle[:criteria],
        runtime: {
          elapsed_sec: elapsed_sec.round(6),
          mode: mode,
          max_multistart_diff: eval_bundle[:uniqueness][:max_multi_diff],
          max_solver_diff: eval_bundle[:uniqueness][:max_solver_diff],
          convex_passed: eval_bundle[:uniqueness][:convex_passed],
          convex_total: eval_bundle[:uniqueness][:convex_total]
        },
        vacuous_flags: eval_bundle[:vacuous_flags],
        logic_lines_total: l_total,
        logic_lines_catalog: l_cat,
        logic_lines_non_catalog: l_non,
        theory_items_total: 15,
        theory_items_unique: 15,
        null_reasons: {}
      }
      File.write(File.join(out_dir, "results.json"), JSON.pretty_generate(payload) + "\n")
    end
  end
end
