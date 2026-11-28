# frozen_string_literal: true

require_relative 'city'

module UrbanFloodAtlas
  # 8 synthetic rainfall profiles (4 equal-total pairs, 144 wet steps + 144 dry recession steps)
  # plus zero-rain negative control. Intensities in mm/h, 5-min steps.
  module Rain
    module_function

    def normalize_wet(weights, target_total_mm)
      raw_sum_mm = weights.sum(0.0) * City::DT_HOURS
      scale = target_total_mm / raw_sum_mm
      wet = weights.map { |w| w * scale }
      wet + Array.new(City::TOTAL_STEPS - wet.length, 0.0)
    end

    def build_profiles
      n_wet = City::RAIN_STEPS
      # Pair A (144 mm): Uniform vs Stepped
      r0 = normalize_wet(Array.new(n_wet, 1.0), 144.0)
      r1 = normalize_wet((0...n_wet).map { |t| [6.0, 12.0, 24.0, 6.0][t / 36] }, 144.0)

      # Pair B (180 mm): Early Peak vs Late Peak (exact time-reversal)
      w2 = (0...n_wet).map { |t| 0.2 + Math.exp(-((t - 24.0) / 22.0)**2) * 3.0 }
      r2 = normalize_wet(w2, 180.0)
      r3 = normalize_wet(w2.reverse, 180.0)

      # Pair C (216 mm): Bimodal vs Sharp Single Burst
      w4 = (0...n_wet).map { |t| 0.1 + 2.2 * Math.exp(-((t - 32.0) / 14.0)**2) + 2.2 * Math.exp(-((t - 104.0) / 14.0)**2) }
      w5 = (0...n_wet).map { |t| 0.05 + 4.4 * Math.exp(-((t - 72.0) / 13.0)**2) }
      r4 = normalize_wet(w4, 216.0)
      r5 = normalize_wet(w5, 216.0)

      # Pair D (288 mm): Triple Peak vs Skewed Extreme
      w6 = (0...n_wet).map { |t| 0.1 + 2.0 * Math.exp(-((t - 24.0) / 11.0)**2) + 2.2 * Math.exp(-((t - 72.0) / 11.0)**2) + 2.0 * Math.exp(-((t - 120.0) / 11.0)**2) }
      w7 = (0...n_wet).map { |t| 0.15 + (t < 84 ? 0.6 : 1.0) * 3.8 * Math.exp(-((t - 96.0) / 19.0)**2) }
      r6 = normalize_wet(w6, 288.0)
      r7 = normalize_wet(w7, 288.0)

      [
        { idx: 0, code: 'R0', name: 'Uniform_144', pair_id: 0, target_mm: 144.0, series: r0 },
        { idx: 1, code: 'R1', name: 'Stepped_144', pair_id: 0, target_mm: 144.0, series: r1 },
        { idx: 2, code: 'R2', name: 'EarlyPeak_180', pair_id: 1, target_mm: 180.0, series: r2 },
        { idx: 3, code: 'R3', name: 'LatePeak_180', pair_id: 1, target_mm: 180.0, series: r3 },
        { idx: 4, code: 'R4', name: 'Bimodal_216', pair_id: 2, target_mm: 216.0, series: r4 },
        { idx: 5, code: 'R5', name: 'SharpBurst_216', pair_id: 2, target_mm: 216.0, series: r5 },
        { idx: 6, code: 'R6', name: 'TriplePeak_288', pair_id: 3, target_mm: 288.0, series: r6 },
        { idx: 7, code: 'R7', name: 'SkewedExtreme_288', pair_id: 3, target_mm: 288.0, series: r7 }
      ].freeze
    end

    PROFILES = build_profiles
    ZERO_SERIES = Array.new(City::TOTAL_STEPS, 0.0).freeze

    def stats(series)
      total_mm = series.sum(0.0) * City::DT_HOURS
      peak_mm_hr = series.max || 0.0
      peak_step = series.index(peak_mm_hr) || 0
      {
        total_mm: total_mm,
        total_vol_city_m3: total_mm * 0.001 * City::N_NODES * City::SUB_AREA_M2,
        peak_mm_hr: peak_mm_hr,
        peak_step: peak_step,
        peak_hour: peak_step * City::DT_HOURS
      }
    end
  end
end
