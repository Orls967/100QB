# frozen_string_literal: true

require_relative 'rng'
require_relative 'city'
require_relative 'rain'
require_relative 'network'
require_relative 'stats'

module UrbanFloodAtlas
  # Single built-in self-test suite (rake selftest).
  module SelfTest
    module_function

    def run
      failures = 0
      puts '[selftest] Starting UrbanFloodAtlas Ruby self-test suite...'

      # 1. Equal-total rain pairs & zero rain control
      pair_err = 0.0
      4.times do |pid|
        p_a, p_b = Rain::PROFILES.select { |p| p[:pair_id] == pid }
        ta = Rain.stats(p_a[:series])[:total_mm]
        tb = Rain.stats(p_b[:series])[:total_mm]
        pair_err = [(ta - p_a[:target_mm]).abs, (tb - p_b[:target_mm]).abs, (ta - tb).abs, pair_err].max
      end
      zero_res = Network.simulate(topology: Network::TOPOLOGIES[0], rain_mm_hr: Rain::ZERO_SERIES,
                                  imp_frac: 0.75, infil_mm_hr: 14.0, green_alloc: City::GREEN_POLICIES[0][:alloc])
      if pair_err < 1e-9 && zero_res[:rain_m3].zero? && zero_res[:export_m3].zero? && zero_res[:peak_ponding_m3].zero?
        puts format('  [OK] 1. Rain pairs equal-total (max_err=%.2e) & zero-rain control exact 0', pair_err)
      else
        puts "  [FAIL] 1. Rain pair_err=#{pair_err} zero_res=#{zero_res[:export_m3]}"
        failures += 1
      end

      # 2. Manual hand-computed 3-node serial DAG fixture (2 steps, 100% impervious, zero buffer)
      # Each node area=12000 m^2 -> rain 12 mm/h gives 12 m^3/step per node.
      # Edges: 0->1 (cap 8), 1->2 (cap 15), outlet 2 (cap 10).
      # Step 0: node0 receives 12 -> exports 8 to node1, ponds 4. node1 receives 12+8=20 -> exports 15 to node2, ponds 5.
      #         node2 receives 12+15=27 -> exports 10 out, ponds 17.
      # Step 1 (dry): node0 has 4 -> exports 4 to node1, ponds 0. node1 has 5+4=9 -> exports 9 to node2, ponds 0.
      #         node2 has 17+9=26 -> exports 10 out, ponds 16.
      # Expected totals: rain=36, export=20, final_ponding=16 (residual=0).
      fix1 = Network.build_topology(99, 'F1', 'Hand3Serial', [[0, 1, 8.0], [1, 2, 15.0]], { 2 => 10.0 })
      # Adjust build_topology n_nodes=3 via direct hash for small fixture
      fix1[:n_nodes] = 3
      fix1[:topo_order] = [0, 1, 2]
      r_f1 = Network.simulate(topology: fix1, rain_mm_hr: [12.0, 0.0], imp_frac: 1.0, infil_mm_hr: 0.0,
                              green_alloc: [0.0, 0.0, 0.0], areas: [12_000.0] * 3, chan_bufs: [0.0] * 3)
      if (r_f1[:rain_m3] - 36.0).abs < 1e-12 && (r_f1[:export_m3] - 20.0).abs < 1e-12 &&
         (r_f1[:final_ponding_m3] - 16.0).abs < 1e-12 && r_f1[:rel_residual] < 1e-12
        puts '  [OK] 2. Hand-computed 3-node serial DAG fixture matches exact [rain=36, export=20, pond=16]'
      else
        puts "  [FAIL] 2. Hand fixture mismatch: #{r_f1.slice(:rain_m3, :export_m3, :final_ponding_m3, :rel_residual)}"
        failures += 1
      end

      # 3. DAG validation (all 4 topologies acyclic; cycle raises error) & volume conservation
      dag_ok = Network::TOPOLOGIES.all? { |tp| tp[:topo_order].length == 16 }
      cycle_caught = false
      begin
        Network.topological_order(3, [[0, 1, 10], [1, 2, 10], [2, 0, 10]])
      rescue RuntimeError
        cycle_caught = true
      end
      res_t2 = Network.simulate(topology: Network::TOPOLOGIES[2], rain_mm_hr: Rain::PROFILES[5][:series],
                                imp_frac: 0.75, infil_mm_hr: 14.0, green_alloc: City::GREEN_POLICIES[2][:alloc], drainage_idx: 3)
      if dag_ok && cycle_caught && res_t2[:rel_residual] <= 1e-12 && res_t2[:max_edge_util] <= 1.0 + 1e-12
        puts format('  [OK] 3. All 4 DAGs valid, cycle rejected, rel_residual=%.2e, max_util=%.4f', res_t2[:rel_residual], res_t2[:max_edge_util])
      else
        puts "  [FAIL] 3. DAG/conservation failed: dag=#{dag_ok} cyc=#{cycle_caught} res=#{res_t2[:rel_residual]}"
        failures += 1
      end

      # 4. Monotonicity checks on fixtures (rain scale, land cover imp, green capacity) & equity fixtures
      tp = Network::TOPOLOGIES[1]; rp = Rain::PROFILES[4][:series]; ga0 = City::GREEN_POLICIES[0][:alloc]
      m_rain = [0.5, 1.0, 1.5].map { |sc| Network.simulate(topology: tp, rain_mm_hr: rp, imp_frac: 0.75, infil_mm_hr: 14.0, green_alloc: ga0, rain_mult: sc)[:peak_ponding_m3] }
      m_imp = [0.25, 0.50, 0.85].map { |imp| Network.simulate(topology: tp, rain_mm_hr: rp, imp_frac: imp, infil_mm_hr: 14.0, green_alloc: ga0)[:runoff_net_m3] }
      m_grn = [0.0, 0.15, 0.35].map { |gv| Network.simulate(topology: tp, rain_mm_hr: rp, imp_frac: 0.75, infil_mm_hr: 14.0, green_alloc: [gv] * 16)[:runoff_net_m3] }
      eq_u = Stats.jain_equity([100.0, 100.0, 100.0, 100.0])
      eq_s = Stats.jain_equity([400.0, 0.0, 0.0, 0.0])
      mono_ok = (m_rain[0] <= m_rain[1] && m_rain[1] <= m_rain[2]) &&
                (m_imp[0] <= m_imp[1] && m_imp[1] <= m_imp[2]) &&
                (m_grn[0] >= m_grn[1] && m_grn[1] >= m_grn[2]) &&
                (eq_u - 1.0).abs < 1e-12 && (eq_s - 0.25).abs < 1e-12
      if mono_ok
        puts '  [OK] 4. Monotonicity (rain, imperviousness, green) & equity fixtures [1.0, 0.25] exact'
      else
        puts "  [FAIL] 4. Monotonicity/equity failed: rain=#{m_rain} imp=#{m_imp} grn=#{m_grn} eq=#{[eq_u, eq_s]}"
        failures += 1
      end

      # 5. Deterministic SplitMix64 seed stability
      s_a = RNG.derive_seed(49, 7)
      s_b = RNG.derive_seed(49, 7)
      s_c = RNG.derive_seed(49, 8)
      if s_a == s_b && s_a != s_c
        puts format('  [OK] 5. SplitMix64 deterministic seed derivation verified (%016x)', s_a)
      else
        puts '  [FAIL] 5. Seed derivation unstable'
        failures += 1
      end

      puts "[selftest] Finished with #{failures} failure(s)."
      failures.zero?
    end
  end
end
