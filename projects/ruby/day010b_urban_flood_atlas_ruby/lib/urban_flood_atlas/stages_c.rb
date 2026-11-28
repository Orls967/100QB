# frozen_string_literal: true

require_relative 'city'
require_relative 'rain'
require_relative 'network'

module UrbanFloodAtlas
  # Group C (S19-S28): DAG Topologies, Acyclicity Validation, Topological Orders,
  # Capacity Constraints, Node Storage, Outlet Export, Blockage Fixtures, and Hydrographs.
  module StagesC
    module_function

    def run(ctx)
      s19_topologies(ctx); s20_dag_check(ctx); s21_topo_orders(ctx); s22_capacity_check(ctx)
      s23_node_storage(ctx); s24_outlet_export(ctx); s25_blockage_fixtures(ctx)
      s26_final_storage(ctx); s27_small_trace_fixture(ctx); s28_outlet_hydrograph(ctx)
    end

    def s19_topologies(ctx)
      t0 = Time.now
      rows = Network::TOPOLOGIES.map do |tp|
        [tp[:code], tp[:name], tp[:n_nodes], tp[:edges].length, tp[:outlet_caps].length,
         tp[:edges].sum { |_, _, c| c }, tp[:outlet_caps].values.sum]
      end
      ctx.write_csv('S19', 'out/s19_topologies.csv',
                    %w[topo_id name n_nodes n_edges n_outlets sum_edge_cap sum_outlet_cap], rows)
      ctx.record_stage('S19', 'topologies', Time.now - t0, 1)
    end

    def s20_dag_check(ctx)
      t0 = Time.now
      rows = Network::TOPOLOGIES.map do |tp|
        ord = Network.topological_order(tp[:n_nodes], tp[:edges])
        [tp[:code], ord.length, ord.length == tp[:n_nodes] ? 1 : 0]
      end
      cyc = false
      begin
        Network.topological_order(3, [[0, 1, 10], [1, 2, 10], [2, 0, 10]])
      rescue RuntimeError
        cyc = true
      end
      rows << ['CycleTest', 0, cyc ? 1 : 0]
      ctx.write_csv('S20', 'out/s20_dag_check.csv', %w[topo_id visited_nodes is_dag_or_rejected], rows)
      ctx.record_stage('S20', 'dag_check', Time.now - t0, 1)
    end

    def s21_topo_orders(ctx)
      t0 = Time.now
      rows = Network::TOPOLOGIES.map { |tp| [tp[:code], tp[:topo_order].join(';')] }
      ctx.write_csv('S21', 'out/s21_topo_orders.csv', %w[topo_id topo_order], rows)
      ctx.record_stage('S21', 'topo_orders', Time.now - t0, 1)
    end

    def s22_capacity_check(ctx)
      t0 = Time.now
      rows = []
      max_util = 0.0
      Network::TOPOLOGIES.each do |tp|
        [0, 1, 3, 6].each do |d_idx|
          res = Network.simulate(topology: tp, rain_mm_hr: Rain::PROFILES[7][:series],
                                 imp_frac: 0.90, infil_mm_hr: 8.0, green_alloc: City::GREEN_POLICIES[0][:alloc], drainage_idx: d_idx)
          max_util = res[:max_edge_util] if res[:max_edge_util] > max_util
          rows << [tp[:code], City::DRAINAGE_CONDITIONS[d_idx][:code], res[:max_edge_util], res[:export_m3], res[:peak_ponding_m3]]
        end
      end
      ctx.metrics[:c8_max_util_probe] = max_util
      ctx.write_csv('S22', 'out/s22_capacity_check.csv', %w[topo_id drainage_id max_edge_util export_m3 peak_ponding_m3], rows)
      ctx.record_stage('S22', 'capacity_check', Time.now - t0, 1)
    end

    def s23_node_storage(ctx)
      t0 = Time.now
      res = Network.simulate(topology: Network::TOPOLOGIES[2], rain_mm_hr: Rain::PROFILES[5][:series],
                             imp_frac: 0.75, infil_mm_hr: 14.0, green_alloc: City::GREEN_POLICIES[1][:alloc])
      rows = (0..15).map { |i| [i, City.district_of(i), City::CHAN_BUF_M3, res[:node_peak_depths][i]] }
      ctx.write_csv('S23', 'out/s23_node_storage.csv', %w[node district chan_buf_m3 peak_depth_mm], rows)
      ctx.record_stage('S23', 'node_storage', Time.now - t0, 1)
    end

    def s24_outlet_export(ctx)
      t0 = Time.now
      rows = Network::TOPOLOGIES.map do |tp|
        res = Network.simulate(topology: tp, rain_mm_hr: Rain::PROFILES[4][:series],
                               imp_frac: 0.75, infil_mm_hr: 14.0, green_alloc: City::GREEN_POLICIES[0][:alloc])
        [tp[:code], res[:rain_m3], res[:export_m3], res[:peak_outlet_m3_s], res[:final_storage_m3]]
      end
      ctx.write_csv('S24', 'out/s24_outlet_export.csv', %w[topo_id rain_m3 export_m3 peak_outlet_m3_s final_storage_m3], rows)
      ctx.record_stage('S24', 'outlet_export', Time.now - t0, 1)
    end

    def s25_blockage_fixtures(ctx)
      t0 = Time.now
      # Pre-specified monotonicity fixtures: T0 (Parallel_Columns) & T1 (Dendritic_Trees) under R4 + L2 + G0
      # Increasing severity on mid/downstream collector: mult 1.0 -> 0.5 -> 0.25 -> 0.0
      mults = [1.0, 0.50, 0.25, 0.0]
      rows = []
      fixture_viol = 0
      [0, 1].each do |t_idx|
        tp = Network::TOPOLOGIES[t_idx]
        ponds = mults.map do |m|
          res = Network.simulate(topology: tp, rain_mm_hr: Rain::PROFILES[4][:series], imp_frac: 0.75, infil_mm_hr: 14.0,
                                 green_alloc: City::GREEN_POLICIES[0][:alloc],
                                 edge_override: ->(_u, v) { v.between?(8, 11) ? m : 1.0 })
          rows << [tp[:code], 'fixed_downstream_mid', m, res[:peak_ponding_m3], res[:final_ponding_m3], res[:export_m3], 0]
          res[:peak_ponding_m3]
        end
        v_cnt = ponds.each_cons(2).count { |a, b| b < a - 1e-6 }
        fixture_viol += v_cnt
        rows.last[-1] = v_cnt
      end

      # Also probe T3 (Crosslinked_Mesh) when central edge (5->9) is blocked vs normal (Braess/diversion probe)
      t3 = Network::TOPOLOGIES[3]
      t3_ponds = mults.map do |m|
        res = Network.simulate(topology: t3, rain_mm_hr: Rain::PROFILES[4][:series], imp_frac: 0.75, infil_mm_hr: 14.0,
                               green_alloc: City::GREEN_POLICIES[0][:alloc],
                               edge_override: ->(u, v) { (u == 5 && v == 9) ? m : 1.0 })
        rows << [t3[:code], 'braess_probe_5_to_9', m, res[:peak_ponding_m3], res[:final_ponding_m3], res[:export_m3], 0]
        res[:peak_ponding_m3]
      end
      t3_paradox = t3_ponds.each_cons(2).count { |a, b| b < a - 1e-6 }
      ctx.metrics[:c9_fixture_violations] = fixture_viol
      ctx.metrics[:c9_t3_paradox_drops] = t3_paradox
      ctx.write_csv('S25', 'out/s25_blockage_fixtures.csv',
                    %w[topo_id fixture edge_mult peak_ponding_m3 final_ponding_m3 export_m3 drops], rows)
      ctx.record_stage('S25', 'blockage_fixtures', Time.now - t0, 1)
    end

    def s26_final_storage(ctx)
      t0 = Time.now
      rows = [0, 3, 5, 6].map do |d_idx|
        res = Network.simulate(topology: Network::TOPOLOGIES[1], rain_mm_hr: Rain::PROFILES[6][:series],
                               imp_frac: 0.75, infil_mm_hr: 14.0, green_alloc: City::GREEN_POLICIES[1][:alloc], drainage_idx: d_idx)
        [City::DRAINAGE_CONDITIONS[d_idx][:code], res[:rain_m3], res[:infil_capture_m3], res[:export_m3],
         res[:final_storage_m3], res[:final_ponding_m3], res[:rel_residual]]
      end
      ctx.write_csv('S26', 'out/s26_final_storage.csv',
                    %w[drainage_id rain_m3 infil_capture_m3 export_m3 final_storage_m3 final_ponding_m3 rel_residual], rows)
      ctx.record_stage('S26', 'final_storage', Time.now - t0, 1)
    end

    def s27_small_trace_fixture(ctx)
      t0 = Time.now
      f1 = Network.build_topology(91, 'F1', 'Serial3', [[0, 1, 8.0], [1, 2, 15.0]], { 2 => 10.0 })
      f1[:n_nodes] = 3; f1[:topo_order] = [0, 1, 2]
      res = Network.simulate(topology: f1, rain_mm_hr: [12.0, 0.0, 0.0, 0.0], imp_frac: 1.0, infil_mm_hr: 0.0,
                             green_alloc: [0.0] * 3, areas: [12_000.0] * 3, chan_bufs: [0.0] * 3, record_trace: true)
      rows = (0...4).map { |t| [t, res[:trace][:rain_m3][t], res[:trace][:export_m3][t], res[:trace][:ponding_m3][t]] }
      ctx.write_csv('S27', 'out/s27_small_trace_fixture.csv', %w[step rain_m3 export_m3 ponding_m3], rows)
      ctx.record_stage('S27', 'small_trace_fixture', Time.now - t0, 1)
    end

    def s28_outlet_hydrograph(ctx)
      t0 = Time.now
      traces = Network::TOPOLOGIES.map do |tp|
        Network.simulate(topology: tp, rain_mm_hr: Rain::PROFILES[5][:series], imp_frac: 0.75,
                         infil_mm_hr: 14.0, green_alloc: City::GREEN_POLICIES[0][:alloc], record_trace: true)[:trace]
      end
      rows = (0...City::TOTAL_STEPS).step(6).map do |t|
        [t, t * City::DT_HOURS, *traces.map { |tr| tr[:export_m3][t] / City::DT_SEC }]
      end
      ctx.write_csv('S28', 'out/s28_outlet_hydrograph.csv', %w[step hour q_T0_m3s q_T1_m3s q_T2_m3s q_T3_m3s], rows)
      ctx.record_stage('S28', 'outlet_hydrograph', Time.now - t0, 1)
    end
  end
end
