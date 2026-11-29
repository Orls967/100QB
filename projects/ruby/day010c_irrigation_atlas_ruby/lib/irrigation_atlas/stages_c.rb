# frozen_string_literal: true

require_relative 'valley'
require_relative 'weather'
require_relative 'engine'
require_relative 'stats'

module IrrigationAtlas
  # Group C (S19-S28): Growth Phases, Kc Demand, Soil Depletion, Daily Stress Bounds,
  # ET Ratios, Yield Monotonicity, Manual Fixtures, Phase Deficit Sensitivity, Zero Stress, and Crop Summary.
  module StagesC
    module_function

    def run(ctx)
      s19_crop_phases(ctx); s20_crop_demand(ctx); s21_soil_depletion(ctx); s22_stress_bounds(ctx)
      s23_et_ratios(ctx); s24_yield_monotonicity(ctx); s25_manual_yield_fixtures(ctx)
      s26_phase_sensitivity(ctx); s27_zero_stress_control(ctx); s28_crop_summary(ctx)
    end

    def s19_crop_phases(ctx)
      t0 = Time.now
      rows = []
      (0...Valley::N_DAYS).step(5).each do |d|
        row = [d]
        Valley::CROP_SCHEDULES.each_value { |cs| row << cs[:daily_kc][d] << cs[:daily_ky][d] }
        rows << row
      end
      ctx.write_csv('S19', 'out/s19_crop_phases.csv',
                    %w[day corn_kc corn_ky soy_kc soy_ky tom_kc tom_ky sorg_kc sorg_ky], rows)
      ctx.record_stage('S19', 'crop_phases', Time.now - t0, 1)
    end

    def s20_crop_demand(ctx)
      t0 = Time.now
      rows = []
      Weather::PROFILES.each do |w|
        Valley::CROP_SCHEDULES.each_value do |cs|
          res = Engine.simulate(rain_mm: w[:rain], et0_mm: w[:et0], portfolio_idx: 0, soil: Valley::SOILS[1],
                                policy_idx: 3, quota_m3: 300_000.0, n_fields: 1, crop_override: [cs[:code].downcase == 'corn' ? :corn : cs[:code] == 'Soy' ? :soybean : cs[:code] == 'Tom' ? :tomato : :sorghum])
          rows << [w[:code], cs[:code], res[:mean_et_pot_mm], res[:mean_et_act_mm], res[:et_reliability], res[:mean_yield_idx]]
        end
      end
      ctx.write_csv('S20', 'out/s20_crop_demand.csv',
                    %w[weather_id crop_id et_pot_mm et_act_mm et_reliability yield_idx], rows)
      ctx.record_stage('S20', 'crop_demand', Time.now - t0, 1)
    end

    def s21_soil_depletion(ctx)
      t0 = Time.now
      rows = []
      [0, 2, 3].each do |pi|
        w = Weather::PROFILES[1]
        res = Engine.simulate(rain_mm: w[:rain], et0_mm: w[:et0], portfolio_idx: 1, soil: Valley::SOILS[1],
                              policy_idx: pi, quota_m3: 250_000.0, record_trace: true)
        tr = res[:trace]
        (0...Valley::N_DAYS).step(4).each do |d|
          rows << [Valley::POLICIES[pi][:code], d, tr[:soil_mm][d], tr[:stress][d], tr[:irrig_mm][d], tr[:et_act_mm][d]]
        end
      end
      ctx.write_csv('S21', 'out/s21_soil_depletion.csv',
                    %w[policy_id day mean_soil_mm mean_stress daily_irrig_mm daily_et_act_mm], rows)
      ctx.record_stage('S21', 'soil_depletion', Time.now - t0, 1)
    end

    def s22_stress_bounds(ctx)
      t0 = Time.now
      rows = []
      viol = 0
      [[0, 0.0, 0], [1, 180_000.0, 3], [7, 624_000.0, 4], [5, 0.0, 0]].each do |wi, qv, pi|
        w = Weather::PROFILES[wi]
        res = Engine.simulate(rain_mm: w[:rain], et0_mm: w[:et0], portfolio_idx: 0, soil: Valley::SOILS[0],
                              policy_idx: pi, quota_m3: qv, record_trace: true)
        ks_min = res[:trace][:stress].map { |st| 1.0 - st }.min
        ks_max = res[:trace][:stress].map { |st| 1.0 - st }.max
        y_min = res[:field_yields].min; y_max = res[:field_yields].max
        viol += 1 if ks_min < -1e-9 || ks_max > 1.0 + 1e-9 || y_min < -1e-9 || y_max > 1.0 + 1e-9
        rows << [w[:code], qv, Valley::POLICIES[pi][:code], ks_min, ks_max, y_min, y_max]
      end
      ctx.metrics[:c5_probe_viol] = viol
      ctx.write_csv('S22', 'out/s22_stress_bounds.csv',
                    %w[weather_id quota_m3 policy_id ks_min ks_max min_yield_idx max_yield_idx], rows, skip_vacuous: true)
      ctx.record_stage('S22', 'stress_bounds', Time.now - t0, 1)
    end

    def s23_et_ratios(ctx)
      t0 = Time.now
      rows = []
      Weather::PROFILES.each do |w|
        Valley::PORTFOLIOS.each do |pf|
          res = Engine.simulate(rain_mm: w[:rain], et0_mm: w[:et0], portfolio_idx: pf[:idx], soil: Valley::SOILS[1],
                                policy_idx: 3, quota_m3: 300_000.0)
          rows << [w[:code], pf[:code], res[:mean_et_pot_mm], res[:mean_et_act_mm], res[:et_reliability], res[:mean_yield_idx], res[:jain_yield_equity]]
        end
      end
      ctx.write_csv('S23', 'out/s23_et_ratios.csv',
                    %w[weather_id portfolio_id et_pot_mm et_act_mm et_reliability yield_idx jain_yield], rows)
      ctx.record_stage('S23', 'et_ratios', Time.now - t0, 1)
    end

    def s24_yield_monotonicity(ctx)
      t0 = Time.now
      w = Weather::PROFILES[1]
      mults = [0.0, 0.25, 0.50, 0.75, 1.0, 1.25, 1.50]
      base_sched = Array.new(Valley::N_DAYS) { Array.new(12, 250.0) }
      rows = []
      res_list = mults.map do |sc|
        sched = base_sched.map { |day_arr| day_arr.map { |v| v * sc } }
        r = Engine.simulate(rain_mm: w[:rain], et0_mm: w[:et0], portfolio_idx: 1, soil: Valley::SOILS[1],
                            policy_idx: 1, quota_m3: 1_000_000.0, fixed_gross_schedule: sched)
        rows << [sc, r[:irrig_deliv_m3], r[:s_final_m3], r[:et_act_m3], r[:mean_yield_idx]]
        r
      end
      s_viol = res_list.each_cons(2).count { |a, b| b[:s_final_m3] < a[:s_final_m3] - 1e-9 }
      y_viol = res_list.each_cons(2).count { |a, b| b[:mean_yield_idx] < a[:mean_yield_idx] - 1e-9 }
      ctx.metrics[:c6_mono_violations] = s_viol + y_viol
      ctx.write_csv('S24', 'out/s24_yield_monotonicity.csv',
                    %w[scale_factor irrig_deliv_m3 s_final_m3 et_act_m3 yield_idx], rows)
      ctx.record_stage('S24', 'yield_monotonicity', Time.now - t0, 1)
    end

    def s25_manual_yield_fixtures(ctx)
      t0 = Time.now
      # Analytic single-phase Doorenbos-Kassam check for Corn: ky=[0.30, 0.60, 1.45, 0.25]
      # Full irrigation -> Y = 1.0; extreme drought stress zero water & init=0 -> Y = 0.0
      r_full = Engine.simulate(rain_mm: Weather::WET_OVERIRRIG_RAIN, et0_mm: Weather::MODERATE_ET0,
                               soil: Valley::SOILS[2], policy_idx: 0, quota_m3: 0.0, n_fields: 1, crop_override: [:corn], init_frac_override: 1.0)
      r_dead = Engine.simulate(rain_mm: Weather::ZERO_RAIN, et0_mm: Array.new(120, 8.0),
                               soil: Valley::SOILS[0], policy_idx: 0, quota_m3: 0.0, n_fields: 1, crop_override: [:corn], init_frac_override: 0.0)
      rows = [
        ['full_water_corn', r_full[:mean_yield_idx], 1.0, (r_full[:mean_yield_idx] - 1.0).abs],
        ['zero_water_corn', r_dead[:mean_yield_idx], 0.0, r_dead[:mean_yield_idx].abs]
      ]
      ctx.write_csv('S25', 'out/s25_manual_yield_fixtures.csv', %w[fixture obs_y exp_y abs_err], rows, skip_vacuous: true)
      ctx.record_stage('S25', 'manual_yield_fixtures', Time.now - t0, 1)
    end

    def s26_phase_sensitivity(ctx)
      t0 = Time.now
      # Isolate single-phase deficit timing fairly: start at 100% FC, keep non-target phases at 12 mm/d,
      # and suppress rain for half of each phase's duration strictly in its middle on shallow soil (TAW=45 mm).
      rows = []
      ratios = []
      test_soil = { taw_mm: 45.0, init_frac: 1.0, infil_cap_mm: 50.0, p_dep: 0.50 }
      [:corn, :soybean, :tomato, :sorghum].each do |crop|
        sched = Valley::CROP_SCHEDULES[crop]
        ys = (0..3).map do |dry_ph|
          a, b = sched[:phase_bounds][dry_ph]
          dur = b - a + 1
          half = dur / 2
          s_day = a + (dur - half) / 2
          e_day = s_day + half - 1
          rain = Array.new(120) { |d| d.between?(s_day, e_day) ? 0.0 : 12.0 }
          Engine.simulate(rain_mm: rain, et0_mm: Array.new(120, 6.0), soil: test_soil,
                          policy_idx: 0, quota_m3: 0.0, n_fields: 1, crop_override: [crop],
                          init_frac_override: 1.0)[:mean_yield_idx]
        end
        loss_p0 = 1.0 - ys[0]
        loss_p2 = 1.0 - ys[2]
        rat = loss_p0 > 1e-6 ? (loss_p2 / loss_p0) : (loss_p2 > 0.05 ? 10.0 : 1.0)
        ratios << rat
        4.times { |pid| rows << [crop.to_s, pid, Valley::PHASE_NAMES[pid], ys[pid], 1.0 - ys[pid], rat] }
      end
      ctx.metrics[:c6_min_p2_over_p0_loss] = ratios.min
      ctx.write_csv('S26', 'out/s26_phase_sensitivity.csv',
                    %w[crop_id phase_id phase_name yield_idx yield_loss critical_over_initial_ratio], rows)
      ctx.record_stage('S26', 'phase_sensitivity', Time.now - t0, 1)
    end

    def s27_zero_stress_control(ctx)
      t0 = Time.now
      rows = []
      max_err = 0.0
      Valley::PORTFOLIOS.each do |pf|
        r = Engine.simulate(rain_mm: Weather::WET_OVERIRRIG_RAIN, et0_mm: Weather::MODERATE_ET0,
                            portfolio_idx: pf[:idx], soil: Valley::SOILS[2], policy_idx: 3,
                            quota_m3: 624_000.0, init_frac_override: 1.0)
        e = [(r[:mean_yield_idx] - 1.0).abs, r[:mean_stress_days]].max
        max_err = e if e > max_err
        rows << [pf[:code], r[:mean_yield_idx], r[:mean_stress_days], r[:et_reliability], e]
      end
      ctx.metrics[:c7_zero_stress_err] = max_err
      ctx.write_csv('S27', 'out/s27_zero_stress_control.csv',
                    %w[portfolio_id yield_idx stress_days et_reliability abs_err], rows, skip_vacuous: true)
      ctx.record_stage('S27', 'zero_stress_control', Time.now - t0, 1)
    end

    def s28_crop_summary(ctx)
      t0 = Time.now
      rows = []
      [:corn, :soybean, :tomato, :sorghum].each do |crop|
        w_dry = Weather::PROFILES[1]; w_wet = Weather::PROFILES[6]
        rd = Engine.simulate(rain_mm: w_dry[:rain], et0_mm: w_dry[:et0], soil: Valley::SOILS[1], policy_idx: 3, quota_m3: 240_000.0, n_fields: 1, crop_override: [crop])
        rw = Engine.simulate(rain_mm: w_wet[:rain], et0_mm: w_wet[:et0], soil: Valley::SOILS[1], policy_idx: 3, quota_m3: 240_000.0, n_fields: 1, crop_override: [crop])
        rows << [crop.to_s, rd[:mean_et_pot_mm], rd[:mean_yield_idx], rw[:mean_yield_idx], rd[:mean_stress_days], rw[:mean_stress_days]]
      end
      ctx.write_csv('S28', 'out/s28_crop_summary.csv',
                    %w[crop_id dry_et_pot_mm dry_yield_idx wet_yield_idx dry_stress_days wet_stress_days], rows)
      ctx.record_stage('S28', 'crop_summary', Time.now - t0, 1)
    end
  end
end
