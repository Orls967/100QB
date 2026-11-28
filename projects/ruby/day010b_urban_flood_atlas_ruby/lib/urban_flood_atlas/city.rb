# frozen_string_literal: true

require_relative 'rng'

module UrbanFloodAtlas
  # Synthetic Kota Arunika specification: 16 equal-area sub-catchments (4x4 grid, 4 districts),
  # 4 land covers, 5 equal-budget green policies, 8 drainage conditions, and unit constants.
  module City
    N_NODES = 16
    SUB_AREA_M2 = 250_000.0
    DT_MIN = 5.0
    DT_SEC = 300.0
    DT_HOURS = 1.0 / 12.0
    RAIN_STEPS = 144
    TOTAL_STEPS = 288
    FLOOD_THRESH_MM = 50.0
    CHAN_BUF_M3 = 1_500.0
    GREEN_BUDGET = 3.20
    GREEN_CAP_DEPTH_M = 0.030
    GREEN_INFIL_MM_HR = 24.0
    GREEN_DRAIN_FRAC = 0.25

    DISTRICTS = [
      { id: 0, name: 'NW', nodes: [0, 1, 4, 5] },
      { id: 1, name: 'NE', nodes: [2, 3, 6, 7] },
      { id: 2, name: 'SW', nodes: [8, 9, 12, 13] },
      { id: 3, name: 'SE', nodes: [10, 11, 14, 15] }
    ].freeze

    LAND_COVERS = [
      { idx: 0, code: 'L0', name: 'SemiNatural', imp_frac: 0.25, infil_mm_hr: 36.0 },
      { idx: 1, code: 'L1', name: 'Suburban', imp_frac: 0.50, infil_mm_hr: 24.0 },
      { idx: 2, code: 'L2', name: 'DenseUrban', imp_frac: 0.75, infil_mm_hr: 14.0 },
      { idx: 3, code: 'L3', name: 'HyperImpervious', imp_frac: 0.90, infil_mm_hr: 8.0 }
    ].freeze

    DRAINAGE_CONDITIONS = [
      { idx: 0, code: 'D0', name: 'Normal' },
      { idx: 1, code: 'D1', name: 'MidPartial50' },
      { idx: 2, code: 'D2', name: 'DownstreamPartial50' },
      { idx: 3, code: 'D3', name: 'TrunkFullBlock' },
      { idx: 4, code: 'D4', name: 'UpstreamFullBlock' },
      { idx: 5, code: 'D5', name: 'OutletDegraded50' },
      { idx: 6, code: 'D6', name: 'EastOutletsClosed' },
      { idx: 7, code: 'D7', name: 'CompoundShock' }
    ].freeze

    module_function

    def district_of(node_id)
      r = node_id / 4
      c = node_id % 4
      (r >= 2 ? 2 : 0) + (c >= 2 ? 1 : 0)
    end

    def build_random_green_alloc
      rng = RNG.for_stage(39, 4)
      raw = Array.new(N_NODES) { 0.05 + rng.rand }
      sum = raw.sum
      alloc = raw.map { |w| w * (GREEN_BUDGET / sum) }
      # Cap individual sub-catchment green share at 0.45 while preserving exact sum GREEN_BUDGET
      loop do
        over = 0.0
        under_idx = []
        alloc.each_with_index do |v, i|
          if v > 0.45
            over += v - 0.45
            alloc[i] = 0.45
          elsif v < 0.45 - 1e-12
            under_idx << i
          end
        end
        break if over <= 1e-15 || under_idx.empty?

        add = over / under_idx.length
        under_idx.each { |i| alloc[i] += add }
      end
      alloc
    end

    GREEN_POLICIES = [
      { idx: 0, code: 'G0', name: 'None', budget: 0.0, alloc: Array.new(16, 0.0).freeze },
      { idx: 1, code: 'G1', name: 'Uniform', budget: GREEN_BUDGET, alloc: Array.new(16, 0.20).freeze },
      { idx: 2, code: 'G2', name: 'UpstreamPriority', budget: GREEN_BUDGET,
        alloc: ([0.35] * 4 + [0.25] * 4 + [0.12] * 4 + [0.08] * 4).freeze },
      { idx: 3, code: 'G3', name: 'BlockageVulnPriority', budget: GREEN_BUDGET,
        alloc: [0.05, 0.05, 0.05, 0.05,
                0.15, 0.30, 0.30, 0.15,
                0.30, 0.30, 0.30, 0.30,
                0.15, 0.30, 0.30, 0.15].freeze },
      { idx: 4, code: 'G4', name: 'DeterministicRandom', budget: GREEN_BUDGET,
        alloc: build_random_green_alloc.freeze }
    ].freeze

    def edge_multiplier(d_idx, u, v)
      case d_idx
      when 0 then 1.0
      when 1 then v.between?(8, 11) ? 0.50 : 1.0
      when 2 then v.between?(12, 15) ? 0.50 : 1.0
      when 3 then (u >= 4 && (v == 9 || v == 10)) ? 0.0 : 1.0
      when 4 then (u <= 3 && v.between?(4, 7)) ? 0.0 : 1.0
      when 5, 6 then 1.0
      when 7 then v.between?(8, 11) ? 0.50 : 1.0
      else 1.0
      end
    end

    def outlet_multiplier(d_idx, node_id)
      case d_idx
      when 5 then 0.50
      when 6 then (node_id == 14 || node_id == 15) ? 0.0 : 1.0
      when 7
        return 0.25 if node_id == 14
        return 0.50 if node_id == 13

        1.0
      else 1.0
      end
    end
  end
end
