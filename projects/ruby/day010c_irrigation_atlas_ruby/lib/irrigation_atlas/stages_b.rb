# frozen_string_literal: true

require_relative 'valley'
require_relative 'weather'
require_relative 'engine'
require_relative 'stats'

module IrrigationAtlas
  # Group B (S09-S18): Synthetic Weather Profiles, Equal-Total Rain Pairs, Reference ET0,
  # Soil Classes, Storage Dynamics, Infiltration/Runoff Split, Zero Control, and Bounds.
  module StagesB
    module_function

    def run(ctx)
      s09_weather_profiles(ctx); s10_rain_pairs(ctx); s11_reference_et0(ctx)
      s12_soil_classes(ctx); s13_soil_dynamics(ctx); s14_infiltration_split(ctx)
      s15_effective_rain(ctx); s16_zero_water_control(ctx); s17_bounds_audit(ctx); s18_seasonal_weather(ctx)
    end

    def s09_weather_profiles(ctx)
      t0 = Time.now
      rows = Weather::PROFILES.map do |w|
        st = Weather.stats(w)
        [w[:code], w[:name], w[:pair_id], w[:target_mm], st[:total_rain_mm], st[:total_rain_m3],
         st[:max_daily_rain_mm], st[:rain_days], st[:total_et0_mm], st[:p2_rain_mm], st[:p2_et0_mm]]
      end
      ctx.write_csv('S09', 'out/s09_weather_profiles.csv',
                    %w[weather_id name pair_id target_mm rain_mm rain_raw_m3 max_daily_mm rain_days total_et0_mm p2_rain_mm p2_et0_mm], rows)
      ctx.record_stage('S09', 'weather_profiles', Time.now - t0, 1)
    end

    def s10_rain_pairs(ctx)
      t0 = Time.now
      max_diff = 0.0
      rows = (0...4).map do |pid|
        wa, wb = Weather::PROFILES.select { |w| w[:pair_id] == pid }
        sa = Weather.stats(wa); sb = Weather.stats(wb)
        diff = (sa[:total_rain_m3] - sb[:total_rain_m3]).abs
        max_diff = diff if diff > max_diff
        [pid, wa[:code], wb[:code], wa[:target_mm], sa[:total_rain_m3], sb[:total_rain_m3], diff, sa[:p2_rain_mm], sb[:p2_rain_mm]]
      end
      ctx.metrics[:c4_pair_max_diff_m3] = max_diff
      ctx.write_csv('S10', 'out/s10_rain_pairs.csv',
                    %w[pair_id w_a w_b target_mm vol_a_m3 vol_b_m3 abs_diff_m3 p2_rain_a p2_rain_b], rows)
      ctx.record_stage('S10', 'rain_pairs', Time.now - t0, 1)
    end

    def s11_reference_et0(ctx)
      t0 = Time.now
      rows = []
      Weather::PROFILES.each do |w|
        p_sums = [[0, 19], [20, 49], [50, 89], [90, 119]].map { |a, b| (a..b).sum(0.0) { |d| w[:et0][d] } }
        rows << [w[:code], w[:et0].min, w[:et0].max, *p_sums, w[:et0].sum(0.0)]
      end
      ctx.write_csv('S11', 'out/s11_et0_summary.csv',
                    %w[weather_id min_et0 max_et0 p0_et0 p1_et0 p2_et0 p3_et0 total_et0], rows)
      ctx.record_stage('S11', 'reference_et0', Time.now - t0, 1)
    end

    def s12_soil_classes(ctx)
      t0 = Time.now
      rows = Valley::SOILS.map do |s|
        [s[:code], s[:name], s[:taw_mm], s[:init_frac], s[:init_frac] * s[:taw_mm], s[:infil_cap_mm], s[:p_dep], (1.0 - s[:p_dep]) * s[:taw_mm]]
      end
      ctx.write_csv('S12', 'out/s12_soil_classes.csv',
                    %w[soil_id name taw_mm init_frac init_mm infil_cap_mm p_dep raw_lim_mm], rows, skip_vacuous: true)
      ctx.record_stage('S12', 'soil_classes', Time.now - t0, 1)
    end

    def s13_soil_dynamics(ctx)
      t0 = Time.now
      rows = []
      [0, 5].each do |wi|
        w = Weather::PROFILES[wi]
        Valley::SOILS.each do |s|
          res = Engine.simulate(rain_mm: w[:rain], et0_mm: w[:et0], portfolio_idx: 1, soil: s, policy_idx: 0, quota_m3: 0.0)
          rows << [w[:code], s[:code], res[:s_init_m3], res[:rain_eff_m3], res[:surf_runoff_m3], res[:deep_perc_m3],
                   res[:et_act_m3], res[:s_final_m3], res[:mean_yield_idx], res[:max_rel_residual]]
        end
      end
      ctx.write_csv('S13', 'out/s13_soil_dynamics.csv',
                    %w[weather_id soil_id s_init_m3 rain_eff_m3 surf_runoff_m3 deep_perc_m3 et_act_m3 s_final_m3 yield_idx max_rel_residual], rows)
      ctx.record_stage('S13', 'soil_dynamics', Time.now - t0, 1)
    end

    def s14_infiltration_split(ctx)
      t0 = Time.now
      rows = []
      [Weather::PROFILES[4], Weather::PROFILES[5]].each do |w|
        Valley::SOILS.each do |s|
          res = Engine.simulate(rain_mm: w[:rain], et0_mm: w[:et0], portfolio_idx: 1, soil: s, policy_idx: 2, quota_m3: 300_000.0)
          frac_eff = res[:rain_raw_m3].positive? ? (res[:rain_eff_m3] / res[:rain_raw_m3]) : 1.0
          rows << [w[:code], s[:code], s[:infil_cap_mm], res[:rain_raw_m3], res[:rain_eff_m3], res[:surf_runoff_m3], frac_eff]
        end
      end
      ctx.write_csv('S14', 'out/s14_infiltration_split.csv',
                    %w[weather_id soil_id infil_cap_mm rain_raw_m3 rain_eff_m3 surf_runoff_m3 eff_ratio], rows)
      ctx.record_stage('S14', 'infiltration_split', Time.now - t0, 1)
    end

    def s15_effective_rain(ctx)
      t0 = Time.now
      rows = []
      Weather::PROFILES.each do |w|
        Valley::SOILS.each do |s|
          res = Engine.simulate(rain_mm: w[:rain], et0_mm: w[:et0], portfolio_idx: 1, soil: s, policy_idx: 4, quota_m3: 300_000.0)
          rows << [w[:code], s[:code], res[:rain_raw_m3], res[:rain_eff_m3], res[:irrig_deliv_m3], res[:et_act_m3], res[:deep_perc_m3], res[:mean_yield_idx]]
        end
      end
      ctx.write_csv('S15', 'out/s15_effective_rain.csv',
                    %w[weather_id soil_id rain_raw_m3 rain_eff_m3 irrig_deliv_m3 et_act_m3 deep_perc_m3 yield_idx], rows)
      ctx.record_stage('S15', 'effective_rain', Time.now - t0, 1)
    end

    def s16_zero_water_control(ctx)
      t0 = Time.now
      rows = []
      max_err = 0.0
      Valley::SOILS.each do |s|
        # Sub-test A: empty soil init=0, rain=0, quota=0 -> every component exact 0
        r0 = Engine.simulate(rain_mm: Weather::ZERO_RAIN, et0_mm: Weather::MODERATE_ET0,
                             portfolio_idx: 1, soil: s, policy_idx: 0, quota_m3: 0.0, init_frac_override: 0.0)
        created0 = (r0[:s_final_m3] + r0[:et_act_m3] + r0[:deep_perc_m3]) - (r0[:s_init_m3] + r0[:rain_eff_m3] + r0[:irrig_deliv_m3])
        err0 = [r0[:rain_raw_m3], r0[:rain_eff_m3], r0[:withdrawal_m3], r0[:s_final_m3], r0[:et_act_m3], created0.abs].max
        max_err = err0 if err0 > max_err
        rows << [s[:code], 'init_0', r0[:s_init_m3], r0[:rain_eff_m3], r0[:irrig_deliv_m3], r0[:et_act_m3], r0[:s_final_m3], created0.abs]

        # Sub-test B: positive init storage, rain=0, quota=0 -> no input water created
        r1 = Engine.simulate(rain_mm: Weather::ZERO_RAIN, et0_mm: Weather::MODERATE_ET0,
                             portfolio_idx: 1, soil: s, policy_idx: 0, quota_m3: 0.0)
        created1 = (r1[:s_final_m3] + r1[:et_act_m3] + r1[:deep_perc_m3]) - (r1[:s_init_m3] + r1[:rain_eff_m3] + r1[:irrig_deliv_m3])
        rel1 = created1.abs / [r1[:s_init_m3], 1.0].max
        err1 = [r1[:rain_eff_m3].abs, r1[:irrig_deliv_m3].abs, rel1].max
        max_err = err1 if err1 > max_err
        rows << [s[:code], 'init_pos', r1[:s_init_m3], r1[:rain_eff_m3], r1[:irrig_deliv_m3], r1[:et_act_m3], r1[:s_final_m3], rel1]
      end
      ctx.metrics[:c2_zero_water_max_err] = max_err
      ctx.write_csv('S16', 'out/s16_zero_control.csv',
                    %w[soil_id mode s_init_m3 rain_eff_m3 irrig_deliv_m3 et_act_m3 s_final_m3 water_created_err],
                    rows, skip_vacuous: true)
      ctx.record_stage('S16', 'zero_water_control', Time.now - t0, 1)
    end

    def s17_bounds_audit(ctx)
      t0 = Time.now
      rows = Weather::PROFILES.map do |w|
        [w[:code], w[:rain].min, w[:rain].max, w[:et0].min, w[:et0].max]
      end
      ctx.write_csv('S17', 'out/s17_bounds_audit.csv', %w[weather_id min_rain max_rain min_et0 max_et0], rows, skip_vacuous: true)
      ctx.record_stage('S17', 'bounds_audit', Time.now - t0, 1)
    end

    def s18_seasonal_weather(ctx)
      t0 = Time.now
      rows = (0...Valley::N_DAYS).step(5).map do |d|
        [d, *Weather::PROFILES.map { |w| w[:rain][d] }, *Weather::PROFILES.map { |w| w[:et0][d] }]
      end
      hdr = ['day'] + Weather::PROFILES.map { |w| "#{w[:code]}_rain" } + Weather::PROFILES.map { |w| "#{w[:code]}_et0" }
      ctx.write_csv('S18', 'out/s18_seasonal_weather.csv', hdr, rows)
      ctx.record_stage('S18', 'seasonal_weather', Time.now - t0, 1)
    end
  end
end
