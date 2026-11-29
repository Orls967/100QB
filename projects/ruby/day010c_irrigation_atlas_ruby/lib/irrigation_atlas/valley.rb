# frozen_string_literal: true

module IrrigationAtlas
  # Synthetic agricultural valley "Lembah Sagara": 12 equal-area fields (10 ha each),
  # 3 feeder canal branches from 1 seasonal reservoir, 4 synthetic crops with phase-specific
  # Kc and yield sensitivity (ky), 4 synthetic soils, 4 quotas, 4 canal disruptions, and 5 policies.
  module Valley
    N_FIELDS = 12
    N_BRANCHES = 3
    N_DAYS = 120
    FIELD_AREA_M2 = 100_000.0  # 10 ha/field -> 1 mm = 100 m^3/field; 12 fields -> 1 mm = 1,200 m^3
    MM_TO_M3 = 100.0           # exact conversion factor per field

    BRANCHES = [
      { idx: 0, code: 'B0', name: 'Barat_Hulu', fields: [0, 1, 2, 3], cap_m3_day: 3_200.0, loss_frac: 0.08 },
      { idx: 1, code: 'B1', name: 'Tengah', fields: [4, 5, 6, 7], cap_m3_day: 2_800.0, loss_frac: 0.12 },
      { idx: 2, code: 'B2', name: 'Timur_Ujung', fields: [8, 9, 10, 11], cap_m3_day: 2_400.0, loss_frac: 0.16 }
    ].freeze

    PHASE_NAMES = %w[Initial Vegetative CriticalGrainFill Maturity].freeze

    # Synthetic crop parameters (explicitly non-empirical conceptual parameterization).
    CROPS = {
      corn: {
        idx: 0, code: 'Corn', name: 'Jagung_Sintetis',
        phase_days: [20, 30, 40, 30],
        kc: [0.45, 0.85, 1.20, 0.65],
        ky: [0.30, 0.60, 1.45, 0.25]
      },
      soybean: {
        idx: 1, code: 'Soy', name: 'Kedelai_Sintetis',
        phase_days: [15, 25, 45, 35],
        kc: [0.40, 0.80, 1.15, 0.55],
        ky: [0.25, 0.55, 1.25, 0.30]
      },
      tomato: {
        idx: 2, code: 'Tom', name: 'Tomat_Sintetis',
        phase_days: [20, 30, 45, 25],
        kc: [0.50, 0.90, 1.25, 0.80],
        ky: [0.35, 0.70, 1.35, 0.45]
      },
      sorghum: {
        idx: 3, code: 'Sorg', name: 'Sorgum_Sintetis',
        phase_days: [18, 27, 40, 35],
        kc: [0.40, 0.75, 1.05, 0.50],
        ky: [0.20, 0.45, 0.90, 0.20]
      }
    }.freeze

    # Precompute daily phase [0..3], Kc, and phase ky for every crop across d=0..119.
    def self.build_crop_schedule(crop)
      days = Array.new(N_DAYS)
      kcs = Array.new(N_DAYS)
      kys = Array.new(N_DAYS)
      bounds = []
      cur = 0
      crop[:phase_days].each_with_index do |len, pid|
        bounds << [cur, cur + len - 1]
        len.times do |k|
          d = cur + k
          days[d] = pid
          kcs[d] = crop[:kc][pid]
          kys[d] = crop[:ky][pid]
        end
        cur += len
      end
      crop.merge(daily_phase: days.freeze, daily_kc: kcs.freeze, daily_ky: kys.freeze, phase_bounds: bounds.freeze).freeze
    end

    CROP_SCHEDULES = CROPS.transform_values { |c| build_crop_schedule(c) }.freeze

    # 4 crop portfolios assigning 12 fields across the 3 branches.
    PORTFOLIOS = [
      { idx: 0, code: 'C0', name: 'HighDemand_TomCornSoy',
        crops: (%i[tomato] * 4 + %i[corn] * 4 + %i[soybean] * 4).freeze },
      { idx: 1, code: 'C1', name: 'Balanced_4CropMix',
        crops: (%i[corn soybean tomato sorghum] * 3).freeze },
      { idx: 2, code: 'C2', name: 'DroughtHardened_SorgSoy',
        crops: (%i[sorghum] * 6 + %i[soybean] * 4 + %i[corn] * 2).freeze },
      { idx: 3, code: 'C3', name: 'BranchGraded_CashUpstream',
        crops: (%i[tomato] * 4 + %i[corn] * 4 + %i[sorghum] * 4).freeze }
    ].freeze

    # 4 synthetic root-zone soil classes.
    SOILS = [
      { idx: 0, code: 'S0', name: 'SandyShallow', taw_mm: 70.0, init_frac: 0.55, infil_cap_mm: 55.0, p_dep: 0.45 },
      { idx: 1, code: 'S1', name: 'LoamyMedium', taw_mm: 110.0, init_frac: 0.60, infil_cap_mm: 38.0, p_dep: 0.50 },
      { idx: 2, code: 'S2', name: 'ClayLoamDeep', taw_mm: 150.0, init_frac: 0.65, infil_cap_mm: 26.0, p_dep: 0.55 },
      { idx: 3, code: 'S3', name: 'HeavyCompactClay', taw_mm: 135.0, init_frac: 0.65, infil_cap_mm: 16.0, p_dep: 0.45 }
    ].freeze

    # 4 seasonal reservoir irrigation quotas (m^3 across 120 ha valley).
    QUOTAS = [
      { idx: 0, code: 'Q0', name: 'SevereScarcity_150mm', quota_m3: 180_000.0, valley_mm: 150.0 },
      { idx: 1, code: 'Q1', name: 'ModerateDeficit_250mm', quota_m3: 300_000.0, valley_mm: 250.0 },
      { idx: 2, code: 'Q2', name: 'DesignSupply_370mm', quota_m3: 444_000.0, valley_mm: 370.0 },
      { idx: 3, code: 'Q3', name: 'AmpleSupply_520mm', quota_m3: 624_000.0, valley_mm: 520.0 }
    ].freeze

    # 4 pre-specified canal capacity multiplier states on branches [B0, B1, B2].
    CANAL_CONDITIONS = [
      { idx: 0, code: 'K0', name: 'Normal', cap_mults: [1.0, 1.0, 1.0].freeze },
      { idx: 1, code: 'K1', name: 'WestRestricted_50', cap_mults: [0.50, 1.0, 1.0].freeze },
      { idx: 2, code: 'K2', name: 'EastRestricted_40', cap_mults: [1.0, 1.0, 0.40].freeze },
      { idx: 3, code: 'K3', name: 'SharedBottleneck_65', cap_mults: [0.65, 0.65, 0.65].freeze }
    ].freeze

    # 5 irrigation policies sharing identical seasonal reservoir quota Q (except P0=0 control).
    POLICIES = [
      { idx: 0, code: 'P0', name: 'RainfedControl' },
      { idx: 1, code: 'P1', name: 'CalendarUniform' },
      { idx: 2, code: 'P2', name: 'SoilDepletionThresh' },
      { idx: 3, code: 'P3', name: 'CriticalPhasePriority' },
      { idx: 4, code: 'P4', name: 'ProportionalDemand' }
    ].freeze

    module_function

    def field_branch(field_id)
      field_id / 4
    end
  end
end
