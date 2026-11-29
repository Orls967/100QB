# frozen_string_literal: true

require_relative 'valley'

module IrrigationAtlas
  # 8 synthetic 120-day seasonal weather profiles (4 equal-total rainfall pairs: 240, 360, 480, 600 mm)
  # plus coupled daily reference evapotranspiration ET0 (mm/day), plus zero-rain and over-wet controls.
  module Weather
    module_function

    def normalize_rain(weights, target_total_mm)
      s = weights.sum(0.0)
      scale = s > 0.0 ? (target_total_mm / s) : 0.0
      weights.map { |w| w * scale }.freeze
    end

    def build_profiles
      n = Valley::N_DAYS
      d_arr = (0...n).to_a

      # Pair A (240 mm total): Balanced dry vs severe Critical-Phase P2 drought
      w0_r = normalize_rain(d_arr.map { |d| ((d % 10) == 2 || (d % 10) == 6) ? 1.0 : 0.0 }, 240.0)
      w1_r = normalize_rain(d_arr.map { |d| (d < 46 && (d % 6) == 2) || (d >= 94 && (d % 6) == 1) ? 1.0 : 0.0 }, 240.0)
      w0_et = d_arr.map { |d| 4.2 + 1.4 * Math.sin(Math::PI * d / 119.0) }.freeze
      w1_et = d_arr.map { |d| (d.between?(48, 92) ? 5.8 : 4.2) + 0.6 * Math.sin(Math::PI * d / 119.0) }.freeze

      # Pair B (360 mm total): Steady season vs Early Monsoon Surplus + Critical/Late Drought
      w2_r = normalize_rain(d_arr.map { |d| ((d % 7) == 1 || (d % 7) == 4) ? 1.0 : 0.0 }, 360.0)
      w3_r = normalize_rain(d_arr.map { |d| d < 48 ? (1.8 * Math.exp(-((d - 22.0) / 14.0)**2)) : ((d % 18) == 0 ? 0.15 : 0.0) }, 360.0)
      w2_et = d_arr.map { |d| 4.4 + 1.3 * Math.sin(Math::PI * d / 119.0) }.freeze
      w3_et = d_arr.map { |d| 4.6 + 1.6 * Math.sin(Math::PI * d / 119.0) }.freeze

      # Pair C (480 mm total): Frequent gentle events vs Intense Storm Bursts (exceeding soil infil) + dry gaps
      w4_r = normalize_rain(d_arr.map { |d| (d % 5) == 1 ? 1.0 : 0.0 }, 480.0)
      storm_days = [12, 28, 42, 74, 86, 102]
      w5_r = normalize_rain(d_arr.map { |d| storm_days.include?(d) ? 12.0 : ((d == 58) ? 2.0 : 0.0) }, 480.0)
      w4_et = d_arr.map { |d| 4.1 + 1.2 * Math.sin(Math::PI * d / 119.0) }.freeze
      w5_et = d_arr.map { |d| 4.5 + 1.5 * Math.sin(Math::PI * d / 119.0) }.freeze

      # Pair D (600 mm total): Wet-Cool well-distributed vs Heatwave Critical Spike + Misaligned Rain
      w6_r = normalize_rain(d_arr.map { |d| (d % 4) == 0 ? (0.8 + 0.4 * Math.sin(Math::PI * d / 119.0)) : 0.0 }, 600.0)
      w7_r = normalize_rain(d_arr.map { |d| (d < 42 && (d % 3) == 0) ? 1.4 : ((d >= 95 && (d % 3) == 0) ? 1.0 : 0.0) }, 600.0)
      w6_et = d_arr.map { |d| 3.6 + 0.9 * Math.sin(Math::PI * d / 119.0) }.freeze
      w7_et = d_arr.map { |d| 5.0 + (d.between?(50, 89) ? 1.8 : 0.0) + 0.5 * Math.sin(Math::PI * d / 119.0) }.freeze

      [
        { idx: 0, code: 'W0', name: 'DryBalanced_240', pair_id: 0, target_mm: 240.0, rain: w0_r, et0: w0_et },
        { idx: 1, code: 'W1', name: 'DryCritGap_240', pair_id: 0, target_mm: 240.0, rain: w1_r, et0: w1_et },
        { idx: 2, code: 'W2', name: 'SteadyMod_360', pair_id: 1, target_mm: 360.0, rain: w2_r, et0: w2_et },
        { idx: 3, code: 'W3', name: 'EarlySurplusCritDry_360', pair_id: 1, target_mm: 360.0, rain: w3_r, et0: w3_et },
        { idx: 4, code: 'W4', name: 'GentleFreq_480', pair_id: 2, target_mm: 480.0, rain: w4_r, et0: w4_et },
        { idx: 5, code: 'W5', name: 'StormBurstGaps_480', pair_id: 2, target_mm: 480.0, rain: w5_r, et0: w5_et },
        { idx: 6, code: 'W6', name: 'WetCoolSpread_600', pair_id: 3, target_mm: 600.0, rain: w6_r, et0: w6_et },
        { idx: 7, code: 'W7', name: 'HeatwaveCritDry_600', pair_id: 3, target_mm: 600.0, rain: w7_r, et0: w7_et }
      ].freeze
    end

    PROFILES = build_profiles
    ZERO_RAIN = Array.new(Valley::N_DAYS, 0.0).freeze
    MODERATE_ET0 = Array.new(Valley::N_DAYS, 4.5).freeze
    WET_OVERIRRIG_RAIN = Array.new(Valley::N_DAYS, 12.0).freeze

    def stats(profile)
      r = profile[:rain]
      e = profile[:et0]
      p2_rain = (50..89).sum(0.0) { |d| r[d] }
      p2_et0 = (50..89).sum(0.0) { |d| e[d] }
      {
        total_rain_mm: r.sum(0.0),
        total_rain_m3: r.sum(0.0) * Valley::N_FIELDS * Valley::MM_TO_M3,
        max_daily_rain_mm: r.max || 0.0,
        rain_days: r.count { |v| v > 1e-9 },
        total_et0_mm: e.sum(0.0),
        p2_rain_mm: p2_rain,
        p2_et0_mm: p2_et0
      }
    end
  end
end
