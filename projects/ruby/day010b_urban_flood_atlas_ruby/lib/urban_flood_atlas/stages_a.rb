# frozen_string_literal: true

require_relative 'rng'
require_relative 'city'
require_relative 'rain'
require_relative 'network'
require_relative 'stats'

module UrbanFloodAtlas
  # Group A (S01-S08): Configuration, Derived Seeds, City Spec, DAG Edges,
  # Format Schema, 3 Hand-Solved Manual Fixtures, Monotonicity Fixtures, Selftest Summary.
  module StagesA
    module_function

    def run(ctx)
      s01_config_units(ctx); s02_seed_streams(ctx); s03_city_grid(ctx); s04_dag_edges(ctx)
      s05_format_schema(ctx); s06_manual_fixtures(ctx); s07_monotonicity_fixtures(ctx); s08_selftest_summary(ctx)
    end

    def s01_config_units(ctx)
      t0 = Time.now
      rows = [
        ['subcatchment_area_m2', City::SUB_AREA_M2, 'm2'],
        ['dt_minutes', City::DT_MIN, 'min'],
        ['rain_steps', City::RAIN_STEPS, 'steps'],
        ['total_steps', City::TOTAL_STEPS, 'steps'],
        ['flood_thresh_mm', City::FLOOD_THRESH_MM, 'mm'],
        ['channel_buffer_m3', City::CHAN_BUF_M3, 'm3'],
        ['green_budget', City::GREEN_BUDGET, 'unit_area_fraction'],
        ['green_cap_depth_m', City::GREEN_CAP_DEPTH_M, 'm'],
        ['green_infil_mm_hr', City::GREEN_INFIL_MM_HR, 'mm/h']
      ]
      ctx.write_csv('S01', 'out/s01_config_units.csv', %w[parameter value unit], rows, skip_vacuous: true)
      ctx.record_stage('S01', 'config_units', Time.now - t0, 1)
    end

    def s02_seed_streams(ctx)
      t0 = Time.now
      rows = (0...16).map do |tid|
        rng = RNG.for_stage(2, tid)
        draws = Array.new(200) { rng.rand }
        [tid, format('%016x', RNG.derive_seed(2, tid)), Stats.mean(draws), Stats.sd(draws)]
      end
      ctx.write_csv('S02', 'out/s02_seed_streams.csv', %w[task_id seed_hex sample_mean sample_sd], rows)
      ctx.record_stage('S02', 'seed_streams', Time.now - t0, 1)
    end

    def s03_city_grid(ctx)
      t0 = Time.now
      rows = (0...City::N_NODES).map do |i|
        d = City.district_of(i)
        [i, i / 4, i % 4, d, City::DISTRICTS[d][:name], City::SUB_AREA_M2, City::CHAN_BUF_M3]
      end
      ctx.write_csv('S03', 'out/s03_city_grid.csv', %w[node row col district district_name area_m2 chan_buf_m3], rows)
      ctx.record_stage('S03', 'city_grid', Time.now - t0, 1)
    end

    def s04_dag_edges(ctx)
      t0 = Time.now
      rows = []
      Network::TOPOLOGIES.each do |tp|
        tp[:edges].each { |u, v, cap| rows << [tp[:code], tp[:name], u, v, cap] }
      end
      ctx.write_csv('S04', 'out/s04_dag_edges.csv', %w[topo_id topo_name u v cap_m3_per_step], rows)
      ctx.record_stage('S04', 'dag_edges', Time.now - t0, 1)
    end

    def s05_format_schema(ctx)
      t0 = Time.now
      rows = [
        ['scenario_csv', 14, 'one_row_per_scenario_id_sorted'],
        ['sentinel_trace_csv', 5, '288_steps_x_5_cols'],
        ['svg_figure', 1, 'rexml_validated_le_30kb'],
        ['results_json', 1, 'pretty_json_criteria_and_hashes']
      ]
      ctx.write_csv('S05', 'out/s05_format_schema.csv', %w[artifact col_count convention], rows, skip_vacuous: true)
      ctx.record_stage('S05', 'format_schema', Time.now - t0, 1)
    end

    def make_small_topo(idx, code, name, n_nodes, edges, outlet_caps)
      tp = Network.build_topology(idx, code, name, edges, outlet_caps)
      tp[:n_nodes] = n_nodes
      tp[:topo_order] = Network.topological_order(n_nodes, edges)
      tp
    end

    def s06_manual_fixtures(ctx)
      t0 = Time.now
      # Fixture F1: 3-node serial (0->1 cap 8, 1->2 cap 15, out2 cap 10; 2 steps: 12, 0 mm/h)
      # Hand solution: rain=36, export=20, final_ponding=16.
      f1 = make_small_topo(91, 'F1', 'Serial3', 3, [[0, 1, 8.0], [1, 2, 15.0]], { 2 => 10.0 })
      r1 = Network.simulate(topology: f1, rain_mm_hr: [12.0, 0.0], imp_frac: 1.0, infil_mm_hr: 0.0,
                            green_alloc: [0.0] * 3, areas: [12_000.0] * 3, chan_bufs: [0.0] * 3)

      # Fixture F2: 4-node Y-merge (0->2 cap 6, 1->2 cap 6, 2->3 cap 10, out3 cap 9; 1 step: 12 mm/h)
      # Each node gets 12 m3. N0->N2=6 (pond 6), N1->N2=6 (pond 6), N2 avail=12+12=24 -> N3=10 (pond 14), N3 avail=22 -> out=9 (pond 13).
      # Hand solution: rain=48, export=9, final_ponding=39.
      f2 = make_small_topo(92, 'F2', 'YMerge4', 4, [[0, 2, 6.0], [1, 2, 6.0], [2, 3, 10.0]], { 3 => 9.0 })
      r2 = Network.simulate(topology: f2, rain_mm_hr: [12.0], imp_frac: 1.0, infil_mm_hr: 0.0,
                            green_alloc: [0.0] * 4, areas: [12_000.0] * 4, chan_bufs: [0.0] * 4)

      # Fixture F3: 4-node split with 1 blocked branch (0->1 cap 10, 0->2 cap 10 blocked=0, 1->3 cap 8, 2->3 cap 8, out3 cap 12; 1 step 12 mm/h)
      # N0->N1=10 (N0 pond 2), N1 avail=22 -> N3=8 (pond 14), N2 avail=12 -> N3=8 (pond 4), N3 avail=12+16=28 -> out=12 (pond 16).
      # Hand solution: rain=48, export=12, final_ponding=36.
      f3 = make_small_topo(93, 'F3', 'SplitBlocked4', 4, [[0, 1, 10.0], [0, 2, 10.0], [1, 3, 8.0], [2, 3, 8.0]], { 3 => 12.0 })
      r3 = Network.simulate(topology: f3, rain_mm_hr: [12.0], imp_frac: 1.0, infil_mm_hr: 0.0,
                            green_alloc: [0.0] * 4, areas: [12_000.0] * 4, chan_bufs: [0.0] * 4,
                            edge_override: ->(u, v) { (u == 0 && v == 2) ? 0.0 : 1.0 })

      specs = [['F1_Serial3', r1, 36.0, 20.0, 16.0], ['F2_YMerge4', r2, 48.0, 9.0, 39.0], ['F3_SplitBlocked4', r3, 48.0, 12.0, 36.0]]
      max_err = 0.0
      rows = specs.map do |nm, res, er, ee, ep|
        err = [(res[:rain_m3] - er).abs, (res[:export_m3] - ee).abs, (res[:final_ponding_m3] - ep).abs, res[:abs_residual_m3]].max
        max_err = err if err > max_err
        [nm, res[:rain_m3], er, res[:export_m3], ee, res[:final_ponding_m3], ep, err]
      end
      ctx.metrics[:c3_fixtures_count] = specs.length
      ctx.metrics[:c3_max_err] = max_err
      ctx.write_csv('S06', 'out/s06_manual_fixtures.csv',
                    %w[fixture obs_rain exp_rain obs_export exp_export obs_pond exp_pond max_abs_err], rows)
      ctx.record_stage('S06', 'manual_fixtures', Time.now - t0, 1)
    end

    def s07_monotonicity_fixtures(ctx)
      t0 = Time.now
      tp = Network::TOPOLOGIES[1]; rp = Rain::PROFILES[4][:series]; ga0 = City::GREEN_POLICIES[0][:alloc]
      rows = []

      # Rain intensity scaling (c5)
      r_scales = [0.5, 1.0, 1.5, 2.0]
      r_outs = r_scales.map { |sc| Network.simulate(topology: tp, rain_mm_hr: rp, imp_frac: 0.75, infil_mm_hr: 14.0, green_alloc: ga0, rain_mult: sc) }
      r_viol = r_outs.each_cons(2).count { |a, b| b[:runoff_net_m3] < a[:runoff_net_m3] - 1e-9 || b[:peak_ponding_m3] < a[:peak_ponding_m3] - 1e-9 }
      r_ratio = r_outs.last[:runoff_net_m3] / [r_outs.first[:runoff_net_m3], 1e-9].max
      r_scales.each_with_index { |sc, i| rows << ['rain_scale', sc, r_outs[i][:runoff_net_m3], r_outs[i][:peak_ponding_m3], r_viol] }

      # Land cover imperviousness (c6)
      imps = [0.25, 0.50, 0.75, 0.90]
      i_outs = imps.map { |imp| Network.simulate(topology: tp, rain_mm_hr: rp, imp_frac: imp, infil_mm_hr: 20.0, green_alloc: ga0) }
      i_viol = i_outs.each_cons(2).count { |a, b| b[:runoff_net_m3] < a[:runoff_net_m3] - 1e-9 }
      imps.each_with_index { |imp, i| rows << ['imperviousness', imp, i_outs[i][:runoff_net_m3], i_outs[i][:peak_ponding_m3], i_viol] }

      # Green capacity (c7)
      gs = [0.0, 0.15, 0.30, 0.45]
      g_outs = gs.map { |g| Network.simulate(topology: tp, rain_mm_hr: rp, imp_frac: 0.75, infil_mm_hr: 14.0, green_alloc: [g] * 16) }
      g_viol = g_outs.each_cons(2).count { |a, b| b[:runoff_net_m3] > a[:runoff_net_m3] + 1e-9 }
      gs.each_with_index { |g, i| rows << ['green_fraction', g, g_outs[i][:runoff_net_m3], g_outs[i][:peak_ponding_m3], g_viol] }

      ctx.metrics[:c5_violations] = r_viol; ctx.metrics[:c5_ratio] = r_ratio
      ctx.metrics[:c6_violations] = i_viol; ctx.metrics[:c7_violations] = g_viol
      ctx.write_csv('S07', 'out/s07_monotonicity_fixtures.csv', %w[sweep param runoff_net_m3 peak_ponding_m3 violations], rows)
      ctx.record_stage('S07', 'monotonicity_fixtures', Time.now - t0, 1)
    end

    def s08_selftest_summary(ctx)
      t0 = Time.now
      ctx.write_csv('S08', 'out/s08_selftest_summary.csv', %w[check passed],
                    [['selftest_exit_0', ctx.selftest_ok ? 1 : 0],
                     ['manual_fixtures_max_err', ctx.metrics[:c3_max_err]]], skip_vacuous: true)
      ctx.record_stage('S08', 'selftest_summary', Time.now - t0, 1)
    end
  end
end
