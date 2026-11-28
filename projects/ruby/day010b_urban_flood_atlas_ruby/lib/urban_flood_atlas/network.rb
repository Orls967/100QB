# frozen_string_literal: true

require_relative 'city'
require_relative 'stats'

module UrbanFloodAtlas
  # 4 directed acyclic urban drainage topologies (16 nodes, 4 outlets) and
  # volume-conserving capacity-constrained topological routing engine.
  module Network
    module_function

    def topological_order(n_nodes, edges)
      indeg = Array.new(n_nodes, 0)
      adj = Array.new(n_nodes) { [] }
      edges.each do |u, v, _cap|
        adj[u] << v
        indeg[v] += 1
      end
      queue = (0...n_nodes).select { |i| indeg[i].zero? }
      order = []
      qh = 0
      while qh < queue.length
        u = queue[qh]
        qh += 1
        order << u
        adj[u].each do |v|
          indeg[v] -= 1
          queue << v if indeg[v].zero?
        end
      end
      raise "Cycle detected in drainage graph (#{order.length}/#{n_nodes} sorted)" unless order.length == n_nodes

      order
    end

    def build_topology(idx, code, name, edges, outlet_caps)
      order = topological_order(City::N_NODES, edges)
      adj = Array.new(City::N_NODES) { [] }
      edges.each { |u, v, cap| adj[u] << [v, cap.to_f] }
      {
        idx: idx,
        code: code,
        name: name,
        n_nodes: City::N_NODES,
        edges: edges.map { |u, v, c| [u, v, c.to_f] }.freeze,
        adj: adj.freeze,
        outlet_caps: outlet_caps.freeze,
        topo_order: order.freeze
      }
    end

    def build_topologies
      # T0: 4 independent north-south columns (outlets 12,13,14,15)
      e0 = [
        [0, 4, 110], [4, 8, 190], [8, 12, 260],
        [1, 5, 110], [5, 9, 190], [9, 13, 260],
        [2, 6, 110], [6, 10, 190], [10, 14, 260],
        [3, 7, 110], [7, 11, 190], [11, 15, 260]
      ]
      o0 = { 12 => 300.0, 13 => 300.0, 14 => 300.0, 15 => 300.0 }

      # T1: Dendritic sub-trees with cross-district tributaries into 4 outlets
      e1 = [
        [0, 4, 110], [1, 5, 110], [4, 8, 180], [4, 9, 90], [5, 9, 160],
        [2, 6, 110], [3, 7, 110], [6, 10, 170], [7, 11, 170], [5, 10, 85],
        [8, 12, 240], [9, 13, 280], [10, 14, 280], [11, 15, 240], [11, 14, 85]
      ]
      o1 = { 12 => 260.0, 13 => 340.0, 14 => 340.0, 15 => 260.0 }

      # T2: Converging central mainstems (heavy burden on nodes 9,10,13,14)
      e2 = [
        [0, 5, 115], [1, 5, 115], [2, 6, 115], [3, 6, 115],
        [4, 9, 130], [5, 9, 250], [6, 10, 250], [7, 10, 130],
        [8, 12, 160], [9, 13, 340], [9, 12, 110], [10, 14, 340], [10, 15, 110], [11, 15, 160]
      ]
      o2 = { 12 => 240.0, 13 => 380.0, 14 => 380.0, 15 => 240.0 }

      # T3: Crosslinked multi-path mesh with lateral bypass links (all u < v)
      e3 = [
        [0, 1, 70], [0, 4, 110], [1, 5, 120], [2, 3, 70], [2, 6, 120], [3, 7, 110],
        [4, 5, 85], [4, 8, 180], [5, 6, 85], [5, 9, 195], [6, 10, 195], [7, 11, 180],
        [8, 9, 95], [8, 12, 240], [9, 13, 270], [10, 11, 95], [10, 14, 270], [11, 15, 240]
      ]
      o3 = { 12 => 280.0, 13 => 320.0, 14 => 320.0, 15 => 280.0 }

      [
        build_topology(0, 'T0', 'Parallel_Columns', e0, o0),
        build_topology(1, 'T1', 'Dendritic_Trees', e1, o1),
        build_topology(2, 'T2', 'Converging_Mainstem', e2, o2),
        build_topology(3, 'T3', 'Crosslinked_Mesh', e3, o3)
      ].freeze
    end

    TOPOLOGIES = build_topologies

    # Core discrete volume-balanced simulation over a generic DAG topology.
    def simulate(topology:, rain_mm_hr:, imp_frac:, infil_mm_hr:, green_alloc:,
                 drainage_idx: 0, areas: nil, chan_bufs: nil, rain_mult: 1.0,
                 infil_mult: 1.0, edge_override: nil, outlet_override: nil, record_trace: false)
      n = topology[:n_nodes]
      order = topology[:topo_order]
      adj = topology[:adj]
      out_caps_base = topology[:outlet_caps]
      n_steps = rain_mm_hr.length

      area_arr = areas || Array.new(n, City::SUB_AREA_M2)
      buf_arr = chan_bufs || Array.new(n, City::CHAN_BUF_M3)

      # Precompute effective capacities and infiltration bounds per node
      out_eff = Array.new(n) do |i|
        base = out_caps_base.fetch(i, 0.0)
        mult = outlet_override ? outlet_override.call(i) : City.outlet_multiplier(drainage_idx, i)
        base * mult
      end
      adj_eff = Array.new(n) do |u|
        adj[u].map do |v, cap|
          mult = edge_override ? edge_override.call(u, v) : City.edge_multiplier(drainage_idx, u, v)
          [v, cap * mult]
        end
      end
      edge_sum = adj_eff.map { |list| list.sum { |_, c| c } }
      tot_cap = Array.new(n) { |i| out_eff[i] + edge_sum[i] }

      f_soil_step = Array.new(n) { |i| (1.0 - imp_frac) * area_arr[i] * (infil_mm_hr * infil_mult) / 12_000.0 }
      f_green_step = Array.new(n) { |i| green_alloc[i] * area_arr[i] * City::GREEN_INFIL_MM_HR / 12_000.0 }
      c_green = Array.new(n) { |i| green_alloc[i] * area_arr[i] * City::GREEN_CAP_DEPTH_M }

      s_node = Array.new(n, 0.0)
      s_green = Array.new(n, 0.0)
      rain_in_tot = 0.0
      infil_tot = 0.0
      export_tot = 0.0
      runoff_net_tot = 0.0
      max_edge_util = 0.0

      node_peak_depth_mm = Array.new(n, 0.0)
      node_zone_steps = Array.new(n, 0)
      pond_vol_series = Array.new(n_steps, 0.0)
      export_series = record_trace ? Array.new(n_steps, 0.0) : nil
      rain_series_m3 = record_trace ? Array.new(n_steps, 0.0) : nil
      infil_series_m3 = record_trace ? Array.new(n_steps, 0.0) : nil
      peak_outlet_step_m3 = 0.0

      t = 0
      while t < n_steps
        step_inflow = Array.new(n, 0.0)
        step_export = 0.0
        step_ponding = 0.0
        step_rain = 0.0
        step_infil = 0.0
        r_mm_hr = rain_mm_hr[t] * rain_mult

        oi = 0
        while oi < n
          i = order[oi]
          g_drain = s_green[i]
          g_cap_d = City::GREEN_DRAIN_FRAC * f_green_step[i]
          g_drain = g_cap_d if g_cap_d < g_drain
          s_green[i] -= g_drain
          infil_tot += g_drain
          step_infil += g_drain

          v_rain = area_arr[i] * r_mm_hr / 12_000.0
          rain_in_tot += v_rain
          step_rain += v_rain

          v_perm = (1.0 - imp_frac) * v_rain
          v_soil_inf = v_perm < f_soil_step[i] ? v_perm : f_soil_step[i]
          raw_runoff = v_rain - v_soil_inf

          v_g_inf = raw_runoff < f_green_step[i] ? raw_runoff : f_green_step[i]
          rem = raw_runoff - v_g_inf
          g_space = c_green[i] - s_green[i]
          g_space = 0.0 if g_space < 0.0
          v_g_cap = rem < g_space ? rem : g_space
          s_green[i] += v_g_cap
          net_runoff = rem - v_g_cap
          runoff_net_tot += net_runoff
          infil_tot += v_soil_inf + v_g_inf
          step_infil += v_soil_inf + v_g_inf

          w_avail = s_node[i] + net_runoff + step_inflow[i]
          c_tot = tot_cap[i]
          q_tot = c_tot > 0.0 ? (w_avail < c_tot ? w_avail : c_tot) : 0.0
          s_node[i] = w_avail - q_tot

          if c_tot > 0.0 && q_tot > 0.0
            q_out = q_tot * (out_eff[i] / c_tot)
            export_tot += q_out
            step_export += q_out
            adj_eff[i].each do |v, ecap|
              q_edge = q_tot * (ecap / c_tot)
              step_inflow[v] += q_edge
              if ecap > 1e-12
                util = q_edge / ecap
                max_edge_util = util if util > max_edge_util
              elsif q_edge > 1e-12
                max_edge_util = Float::INFINITY
              end
            end
          end

          s_pond = s_node[i] - buf_arr[i]
          s_pond = 0.0 if s_pond < 0.0
          depth_mm = (s_pond / area_arr[i]) * 1000.0
          node_peak_depth_mm[i] = depth_mm if depth_mm > node_peak_depth_mm[i]
          node_zone_steps[i] += 1 if depth_mm > City::FLOOD_THRESH_MM
          step_ponding += s_pond
          oi += 1
        end

        pond_vol_series[t] = step_ponding
        peak_outlet_step_m3 = step_export if step_export > peak_outlet_step_m3
        if record_trace
          export_series[t] = step_export
          rain_series_m3[t] = step_rain
          infil_series_m3[t] = step_infil
        end
        t += 1
      end

      final_green = s_green.sum(0.0)
      final_node = s_node.sum(0.0)
      final_storage = final_green + final_node
      final_ponding = (0...n).sum(0.0) { |i| [s_node[i] - buf_arr[i], 0.0].max }
      residual = rain_in_tot - (infil_tot + export_tot + final_storage)
      rel_res = residual.abs / [rain_in_tot, 1.0].max

      peak_pond = pond_vol_series.max || 0.0
      peak_step = pond_vol_series.index(peak_pond) || 0
      rec_step = n_steps
      if peak_pond > 1e-9
        thresh = 0.05 * peak_pond
        ((peak_step + 1)...n_steps).each do |tt|
          if pond_vol_series[tt] <= thresh
            rec_step = tt
            break
          end
        end
      else
        rec_step = 0
      end

      # District metrics & equity proxy (only meaningful for 16-node city, safe fallback otherwise)
      dist_depths = if n == 16
                      City::DISTRICTS.map { |d| Stats.mean(d[:nodes].map { |nid| node_peak_depth_mm[nid] }) }
                    else
                      node_peak_depth_mm
                    end
      max_d = node_peak_depth_mm.max || 0.0
      worst_node = node_peak_depth_mm.index(max_d) || 0
      flooded_area = (0...n).sum(0.0) { |i| node_peak_depth_mm[i] > City::FLOOD_THRESH_MM ? area_arr[i] : 0.0 }
      zone_hours = node_zone_steps.sum * City::DT_HOURS

      {
        rain_m3: rain_in_tot,
        infil_capture_m3: infil_tot + final_green,
        infil_only_m3: infil_tot,
        runoff_net_m3: runoff_net_tot,
        export_m3: export_tot,
        final_storage_m3: final_storage,
        final_ponding_m3: final_ponding,
        peak_ponding_m3: peak_pond,
        peak_outlet_m3_s: peak_outlet_step_m3 / City::DT_SEC,
        mean_peak_depth_mm: Stats.mean(node_peak_depth_mm),
        max_depth_mm: max_d,
        worst_node: worst_node,
        flooded_area_m2: flooded_area,
        zone_hours: zone_hours,
        recession_hours: rec_step * City::DT_HOURS,
        district_peak_depths: dist_depths,
        jain_equity: Stats.jain_equity(dist_depths),
        district_gini: Stats.district_gini(dist_depths),
        node_peak_depths: node_peak_depth_mm,
        abs_residual_m3: residual.abs,
        rel_residual: rel_res,
        max_edge_util: max_edge_util,
        trace: record_trace ? {
          rain_m3: rain_series_m3, infil_m3: infil_series_m3,
          export_m3: export_series, ponding_m3: pond_vol_series
        } : nil
      }
    end
  end
end
