# frozen_string_literal: true

require 'csv'
require 'zlib'

module BocpdChangePoint
  module Grid
    module_function

    # Run full grid experiment (90 delay cells + 15 in-control cells) and return structured results
    def run_all(workers: 4, base_seed: 20_261_203, r_grid: 1000, r_sentinel: 5000, r_cal: 600)
      # 1. Calibrate CUSUM exact h_c via Brook-Evans and BOCPD tau via CRN
      cusum_hcs = {}
      Detectors::ARL0_TARGETS.each do |arl0|
        cusum_hcs[arl0] = Arl.calibrate_cusum_threshold(arl0.to_f, k: 0.5, n_quad: 32, tol: 1e-8)
      end

      cal_bg = Mc.calibrate_bocpd_thresholds(
        kind: :bocpd_gaussian, target_arl0s: Detectors::ARL0_TARGETS,
        r_cal: r_cal, workers: workers, base_seed: base_seed
      )
      cal_bs = Mc.calibrate_bocpd_thresholds(
        kind: :bocpd_student_t, target_arl0s: Detectors::ARL0_TARGETS,
        r_cal: r_cal, workers: workers, base_seed: base_seed
      )

      calibration = {}
      Detectors::ARL0_TARGETS.each do |arl0|
        calibration[arl0] = {
          cusum_hc: cusum_hcs[arl0],
          bocpd_g_tau: cal_bg[arl0][:tau],
          bocpd_g_cal_arl0: cal_bg[arl0][:cal_arl0],
          bocpd_g_cal_se: cal_bg[arl0][:cal_se],
          bocpd_s_tau: cal_bs[arl0][:tau],
          bocpd_s_cal_arl0: cal_bs[arl0][:cal_arl0],
          bocpd_s_cal_se: cal_bs[arl0][:cal_se]
        }
      end

      # 2. In-control & misspecification false-alarm inflation (3 ARL0 x 5 noise = 15 cells)
      in_control_rows = []
      cell_idx = 0
      Detectors::ARL0_TARGETS.each do |arl0|
        thr = calibration[arl0]
        Detectors::NOISE_SPECS.each do |noise|
          cell_idx += 1
          is_sentinel = (arl0 == 500 && %i[gaussian_iid student_t_nu3].include?(noise))
          reps = is_sentinel ? r_sentinel : r_grid
          res = Mc.eval_in_control(
            noise_spec: noise, arl0_target: arl0, thresholds: thr,
            r_reps: reps, workers: workers, base_seed: base_seed, cell_index: cell_idx
          )
          in_control_rows << {
            cell_index: cell_idx,
            arl0_target: arl0,
            noise_spec: noise,
            reps: reps,
            sentinel: is_sentinel,
            res: res
          }
        end
      end

      # 3. Delay frontier grid (3 ARL0 x 6 jump_types x 5 noise_specs = 90 cells)
      delay_rows = []
      Detectors::ARL0_TARGETS.each do |arl0|
        thr = calibration[arl0]
        Detectors::JUMP_TYPES.each do |jump|
          Detectors::NOISE_SPECS.each do |noise|
            cell_idx += 1
            is_sentinel = (arl0 == 500 && jump == :mixed_unknown && %i[gaussian_iid student_t_nu3].include?(noise))
            reps = is_sentinel ? r_sentinel : r_grid
            res = Mc.eval_delay_cell(
              noise_spec: noise, jump_type: jump, thresholds: thr,
              r_reps: reps, workers: workers, base_seed: base_seed, cell_index: cell_idx
            )
            # Determine winner (shortest delay)
            means = {
              cusum: res[:cusum][:delay],
              bocpd_gaussian: res[:bocpd_gaussian][:delay],
              bocpd_student_t: res[:bocpd_student_t][:delay]
            }
            winner = means.min_by { |_k, v| v }.first
            delay_rows << {
              cell_index: cell_idx,
              arl0_target: arl0,
              jump_type: jump,
              noise_spec: noise,
              reps: reps,
              sentinel: is_sentinel,
              winner: winner,
              cusum: res[:cusum].reject { |k, _| k == :raw },
              bocpd_gaussian: res[:bocpd_gaussian].reject { |k, _| k == :raw },
              bocpd_student_t: res[:bocpd_student_t].reject { |k, _| k == :raw },
              crn_bg_minus_cusum: res[:crn_bg_minus_cusum],
              crn_bs_minus_bg: res[:crn_bs_minus_bg]
            }
          end
        end
      end

      # 4. Placebo negative control (time reversal on gaussian_iid at ARL0=500)
      placebo = Mc.eval_placebo_reversal(
        tau_g: calibration[500][:bocpd_g_tau],
        r_reps: r_grid,
        workers: workers,
        base_seed: base_seed
      )

      {
        calibration: calibration,
        in_control_rows: in_control_rows,
        delay_rows: delay_rows,
        placebo: placebo
      }
    end

    def write_combined_csv(out_dir, grid_res)
      csv_path = File.join(out_dir, 'grid_results.csv')
      CSV.open(csv_path, 'wb') do |csv|
        csv << %w[
          kind cell_index arl0_target jump_type noise_spec reps sentinel winner
          cusum_val cusum_se bg_val bg_se bs_val bs_se
          crn_bg_cusum_diff crn_bg_cusum_se crn_bg_cusum_t
        ]
        grid_res[:in_control_rows].each do |row|
          r = row[:res]
          csv << [
            'in_control_far', row[:cell_index], row[:arl0_target], 'none', row[:noise_spec],
            row[:reps], row[:sentinel], 'na',
            r[:cusum][:far], r[:cusum][:far_se],
            r[:bocpd_gaussian][:far], r[:bocpd_gaussian][:far_se],
            r[:bocpd_student_t][:far], r[:bocpd_student_t][:far_se],
            0.0, 0.0, 0.0
          ]
        end
        grid_res[:delay_rows].each do |row|
          crn = row[:crn_bg_minus_cusum]
          csv << [
            'delay', row[:cell_index], row[:arl0_target], row[:jump_type], row[:noise_spec],
            row[:reps], row[:sentinel], row[:winner],
            row[:cusum][:delay], row[:cusum][:se],
            row[:bocpd_gaussian][:delay], row[:bocpd_gaussian][:se],
            row[:bocpd_student_t][:delay], row[:bocpd_student_t][:se],
            crn[:mean], crn[:se], crn[:t]
          ]
        end
      end
      csv_path
    end
  end
end
