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
      e0 = [
        [0, 4, 110], [4, 8, 190], [8, 12, 260],
        [1, 5, 110], [5, 9, 190], [9, 13, 260],
        [2, 6, 110], [6, 10, 190], [10, 14, 260],
        [3, 7, 110], [7, 11, 190], [11, 15, 260]
      ]
      o0 = { 12 => 300.0, 13 => 300.0, 14 => 300.0, 15 => 300.0 }

      e1 = [
        [0, 4, 110], [1, 5, 110], [4, 8, 180], [4, 9, 90], [5, 9, 160],
        [2, 6, 110], [3, 7, 110], [6, 10, 170], [7, 11, 170], [5, 10, 85],
        [8, 12, 240], [9, 13, 280], [10, 14, 280], [11, 15, 240], [11, 14, 85]
      ]
      o1 = { 12 => 260.0, 13 => 340.0, 14 => 340.0, 15 => 260.0 }

      e2 = [
        [0, 5, 115], [1, 5, 115], [2, 6, 115], [3, 6, 115],
        [4, 9, 130], [5, 9, 250], [6, 10, 250], [7, 10, 130],
        [8, 12, 160], [9, 13, 340], [9, 12, 110], [10, 14, 340], [10, 15, 110], [11, 15, 160]
      ]
      o2 = { 12 => 240.0, 13 => 380.0, 14 => 380.0, 15 => 240.0 }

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

    # Precompute flat routing tables and topological step descriptors once per topology/disruption.
    # Preserves identical IEEE-754 operation order (out_eff / tot_cap and ecap / tot_cap).
    def precompute_routing(topology:, drainage_idx: 0, edge_override: nil, outlet_override: nil,
                           edge_vec: nil, outlet_map: nil)
      n = topology[:n_nodes]
      adj = topology[:adj]
      out_caps_base = topology[:outlet_caps]
      order = topology[:topo_order]

      out_eff = Array.new(n) do |i|
        base = out_caps_base.fetch(i, 0.0)
        mult = if outlet_map
                 outlet_map.fetch(i, 1.0)
               elsif outlet_override
                 outlet_override.call(i)
               else
                 City.outlet_multiplier(drainage_idx, i)
               end
        base * mult
      end

      adj_eff = if edge_vec
                  Array.new(n) { [] }.tap do |arr|
                    topology[:edges].each_with_index do |(u, v, cap), idx|
                      arr[u] << [v, cap * edge_vec[idx]]
                    end
                  end
                else
                  Array.new(n) do |u|
                    adj[u].map do |v, cap|
                      mult = edge_override ? edge_override.call(u, v) : City.edge_multiplier(drainage_idx, u, v)
                      [v, cap * mult]
                    end
                  end
                end

      edge_sum = adj_eff.map { |list| list.sum { |_, c| c } }
      tot_cap = Array.new(n) { |i| out_eff[i] + edge_sum[i] }
      out_rat = Array.new(n) { |i| tot_cap[i] > 0.0 ? (out_eff[i] / tot_cap[i]) : 0.0 }
      edge_v = Array.new(n) { |i| adj_eff[i].map { |v, _| v } }
      edge_cap = Array.new(n) { |i| adj_eff[i].map { |_, c| c } }
      edge_rat = Array.new(n) do |i|
        ct = tot_cap[i]
        adj_eff[i].map { |_, c| ct > 0.0 ? (c / ct) : 0.0 }
      end

      # Topological order flattened descriptors for fast uniform 16-node execution (degree <= 2 unrolled).
      topo_nodes = order.map do |i|
        ct = tot_cap[i]
        or_i = out_rat[i]
        ev = edge_v[i]; ec = edge_cap[i]; er = edge_rat[i]
        case ev.length
        when 0 then [i, ct, or_i, 0]
        when 1 then [i, ct, or_i, 1, ev[0], ec[0], er[0]]
        when 2 then [i, ct, or_i, 2, ev[0], ec[0], er[0], ev[1], ec[1], er[1]]
        else [i, ct, or_i, ev.length, ev, ec, er]
        end
      end

      {
        n: n,
        order: order,
        tot_cap: tot_cap,
        out_rat: out_rat,
        edge_v: edge_v,
        edge_cap: edge_cap,
        edge_rat: edge_rat,
        topo_nodes: topo_nodes
      }
    end

    STATIC_ROUTING_CACHE = Array.new(4) do |tid|
      tp = TOPOLOGIES[tid]
      Array.new(8) { |did| precompute_routing(topology: tp, drainage_idx: did) }.freeze
    end.freeze

    # Core discrete volume-balanced simulation over a generic DAG topology.
    def simulate(topology:, rain_mm_hr:, imp_frac:, infil_mm_hr:, green_alloc:,
                 drainage_idx: 0, areas: nil, chan_bufs: nil, rain_mult: 1.0,
                 infil_mult: 1.0, edge_override: nil, outlet_override: nil, record_trace: false,
                 precomp: nil)
      rt = precomp || if edge_override.nil? && outlet_override.nil? && topology[:idx] < 4 && drainage_idx < 8
                        STATIC_ROUTING_CACHE[topology[:idx]][drainage_idx]
                      else
                        precompute_routing(topology: topology, drainage_idx: drainage_idx,
                                           edge_override: edge_override, outlet_override: outlet_override)
                      end

      n = rt[:n]
      return simulate_fast16(rt, rain_mm_hr, imp_frac, infil_mm_hr, green_alloc, rain_mult, infil_mult) if n == 16 && areas.nil? && chan_bufs.nil? && !record_trace

      simulate_general(rt, rain_mm_hr, imp_frac, infil_mm_hr, green_alloc, areas, chan_bufs, rain_mult, infil_mult, record_trace)
    end

    # Fast uniform-catchment 16-node path (no inner trace arrays, degree<=2 inline, dry-step branch).
    def simulate_fast16(rt, rain_mm_hr, imp_frac, infil_mm_hr, green_alloc, rain_mult, infil_mult)
      tnodes = rt[:topo_nodes]
      n_steps = rain_mm_hr.length
      perm_frac = 1.0 - imp_frac
      f_soil_c = perm_frac * City::SUB_AREA_M2 * (infil_mm_hr * infil_mult) / 12_000.0
      has_green = green_alloc.any?(&:positive?)
      if has_green
        f_green_arr = green_alloc.map { |g| g * City::SUB_AREA_M2 * City::GREEN_INFIL_MM_HR / 12_000.0 }
        g_cap_d_arr = f_green_arr.map { |fg| City::GREEN_DRAIN_FRAC * fg }
        c_green_arr = green_alloc.map { |g| g * City::SUB_AREA_M2 * City::GREEN_CAP_DEPTH_M }
      end

      s_node = Array.new(16, 0.0)
      s_green = Array.new(16, 0.0)
      step_inflow = Array.new(16, 0.0)
      node_peak_depth_mm = Array.new(16, 0.0)
      node_zone_steps = Array.new(16, 0)
      pond_vol_series = Array.new(n_steps, 0.0)
      rain_in_tot = 0.0; infil_tot = 0.0; export_tot = 0.0; runoff_net_tot = 0.0
      max_edge_util = 0.0; peak_outlet_step_m3 = 0.0
      active = false

      t = 0
      while t < n_steps
        r_mm_hr = rain_mm_hr[t] * rain_mult
        has_rain = (r_mm_hr != 0.0)
        if !has_rain && !active
          t += 1
          next unless t < n_steps
          # Once empty during dry tail (all remaining rain steps are 0), we can break immediately if post-rain.
          break if t >= City::RAIN_STEPS
          next
        end

        if has_rain
          v_rain = City::SUB_AREA_M2 * r_mm_hr / 12_000.0
          v_perm = perm_frac * v_rain
          v_soil_inf = v_perm < f_soil_c ? v_perm : f_soil_c
          raw_runoff = v_rain - v_soil_inf
        end

        step_export = 0.0; step_ponding = 0.0; rem_tot = 0.0; oi = 0
        while oi < 16
          nd = tnodes[oi]
          i = nd[0]
          inflow_i = step_inflow[i]; step_inflow[i] = 0.0

          if has_rain
            rain_in_tot += v_rain
            if has_green
              sg_i = s_green[i]
              g_cap_d = g_cap_d_arr[i]
              g_drain = g_cap_d < sg_i ? g_cap_d : sg_i
              sg_i -= g_drain
              infil_tot += g_drain
              f_green_i = f_green_arr[i]
              v_g_inf = raw_runoff < f_green_i ? raw_runoff : f_green_i
              rem = raw_runoff - v_g_inf
              g_space = c_green_arr[i] - sg_i
              g_space = 0.0 if g_space < 0.0
              v_g_cap = rem < g_space ? rem : g_space
              sg_i += v_g_cap
              s_green[i] = sg_i
              net_runoff = rem - v_g_cap
              runoff_net_tot += net_runoff
              infil_tot += v_soil_inf + v_g_inf
              rem_tot += sg_i
            else
              net_runoff = raw_runoff
              runoff_net_tot += net_runoff
              infil_tot += v_soil_inf
            end
            w_avail = s_node[i] + net_runoff + inflow_i
          else
            if has_green
              sg_i = s_green[i]
              if sg_i > 0.0
                g_cap_d = g_cap_d_arr[i]
                g_drain = g_cap_d < sg_i ? g_cap_d : sg_i
                sg_i -= g_drain
                s_green[i] = sg_i
                infil_tot += g_drain
                rem_tot += sg_i
              end
            end
            w_avail = s_node[i] + inflow_i
          end

          if w_avail > 0.0
            c_tot = nd[1]
            if c_tot > 0.0
              q_tot = w_avail < c_tot ? w_avail : c_tot
              sn_i = w_avail - q_tot
              s_node[i] = sn_i
              rem_tot += sn_i
              q_out = q_tot * nd[2]
              export_tot += q_out
              step_export += q_out
              deg = nd[3]
              if deg == 1
                ec0 = nd[5]; q_e0 = q_tot * nd[6]; step_inflow[nd[4]] += q_e0
                if ec0 > 1e-12
                  u = q_e0 / ec0; max_edge_util = u if u > max_edge_util
                elsif q_e0 > 1e-12
                  max_edge_util = Float::INFINITY
                end
              elsif deg == 2
                ec0 = nd[5]; q_e0 = q_tot * nd[6]; step_inflow[nd[4]] += q_e0
                if ec0 > 1e-12
                  u = q_e0 / ec0; max_edge_util = u if u > max_edge_util
                elsif q_e0 > 1e-12
                  max_edge_util = Float::INFINITY
                end
                ec1 = nd[8]; q_e1 = q_tot * nd[9]; step_inflow[nd[7]] += q_e1
                if ec1 > 1e-12
                  u = q_e1 / ec1; max_edge_util = u if u > max_edge_util
                elsif q_e1 > 1e-12
                  max_edge_util = Float::INFINITY
                end
              elsif deg > 2
                ev_i = nd[4]; ec_i = nd[5]; er_i = nd[6]; k = 0
                while k < deg
                  ecap = ec_i[k]; q_edge = q_tot * er_i[k]; step_inflow[ev_i[k]] += q_edge
                  if ecap > 1e-12
                    u = q_edge / ecap; max_edge_util = u if u > max_edge_util
                  elsif q_edge > 1e-12
                    max_edge_util = Float::INFINITY
                  end
                  k += 1
                end
              end
            else
              sn_i = w_avail; s_node[i] = sn_i; rem_tot += sn_i
            end
            s_pond = sn_i - City::CHAN_BUF_M3
            if s_pond > 0.0
              depth_mm = (s_pond / City::SUB_AREA_M2) * 1000.0
              node_peak_depth_mm[i] = depth_mm if depth_mm > node_peak_depth_mm[i]
              node_zone_steps[i] += 1 if depth_mm > City::FLOOD_THRESH_MM
              step_ponding += s_pond
            end
          else
            s_node[i] = 0.0
          end
          oi += 1
        end
        pond_vol_series[t] = step_ponding
        peak_outlet_step_m3 = step_export if step_export > peak_outlet_step_m3
        active = rem_tot > 0.0
        t += 1
      end

      finalize_metrics(16, s_node, s_green, nil, nil, rain_in_tot, infil_tot, export_tot, runoff_net_tot,
                       max_edge_util, node_peak_depth_mm, node_zone_steps, pond_vol_series, peak_outlet_step_m3,
                       nil, nil, nil)
    end

    def simulate_general(rt, rain_mm_hr, imp_frac, infil_mm_hr, green_alloc, areas, chan_bufs, rain_mult, infil_mult, record_trace)
      n = rt[:n]
      order = rt[:order]
      tot_cap = rt[:tot_cap]
      out_rat = rt[:out_rat]
      edge_v = rt[:edge_v]
      edge_cap = rt[:edge_cap]
      edge_rat = rt[:edge_rat]
      n_steps = rain_mm_hr.length

      area_arr = areas || Array.new(n, City::SUB_AREA_M2)
      buf_arr = chan_bufs || Array.new(n, City::CHAN_BUF_M3)
      perm_frac = 1.0 - imp_frac
      infil_eff_rate = infil_mm_hr * infil_mult
      f_soil_step = Array.new(n) { |i| perm_frac * area_arr[i] * infil_eff_rate / 12_000.0 }
      f_green_step = Array.new(n) { |i| green_alloc[i] * area_arr[i] * City::GREEN_INFIL_MM_HR / 12_000.0 }
      g_cap_d_arr = Array.new(n) { |i| City::GREEN_DRAIN_FRAC * f_green_step[i] }
      c_green = Array.new(n) { |i| green_alloc[i] * area_arr[i] * City::GREEN_CAP_DEPTH_M }

      s_node = Array.new(n, 0.0)
      s_green = Array.new(n, 0.0)
      step_inflow = Array.new(n, 0.0)
      rain_in_tot = 0.0; infil_tot = 0.0; export_tot = 0.0; runoff_net_tot = 0.0; max_edge_util = 0.0
      node_peak_depth_mm = Array.new(n, 0.0)
      node_zone_steps = Array.new(n, 0)
      pond_vol_series = Array.new(n_steps, 0.0)
      export_series = record_trace ? Array.new(n_steps, 0.0) : nil
      rain_series_m3 = record_trace ? Array.new(n_steps, 0.0) : nil
      infil_series_m3 = record_trace ? Array.new(n_steps, 0.0) : nil
      peak_outlet_step_m3 = 0.0

      t = 0
      while t < n_steps
        step_export = 0.0; step_ponding = 0.0; step_rain = 0.0; step_infil = 0.0
        r_mm_hr = rain_mm_hr[t] * rain_mult
        oi = 0
        while oi < n
          i = order[oi]
          inflow_i = step_inflow[i]; step_inflow[i] = 0.0
          sg_i = s_green[i]
          g_cap_d = g_cap_d_arr[i]
          g_drain = g_cap_d < sg_i ? g_cap_d : sg_i
          sg_i -= g_drain
          infil_tot += g_drain; step_infil += g_drain

          area_i = area_arr[i]
          v_rain = area_i * r_mm_hr / 12_000.0
          rain_in_tot += v_rain; step_rain += v_rain
          v_perm = perm_frac * v_rain
          f_soil_i = f_soil_step[i]
          v_soil_inf = v_perm < f_soil_i ? v_perm : f_soil_i
          raw_runoff = v_rain - v_soil_inf

          f_green_i = f_green_step[i]
          v_g_inf = raw_runoff < f_green_i ? raw_runoff : f_green_i
          rem = raw_runoff - v_g_inf
          g_space = c_green[i] - sg_i
          g_space = 0.0 if g_space < 0.0
          v_g_cap = rem < g_space ? rem : g_space
          s_green[i] = sg_i + v_g_cap
          net_runoff = rem - v_g_cap
          runoff_net_tot += net_runoff
          infil_delta = v_soil_inf + v_g_inf
          infil_tot += infil_delta; step_infil += infil_delta

          w_avail = s_node[i] + net_runoff + inflow_i
          c_tot = tot_cap[i]
          if c_tot > 0.0
            q_tot = w_avail < c_tot ? w_avail : c_tot
            sn_i = w_avail - q_tot; s_node[i] = sn_i
            if q_tot > 0.0
              q_out = q_tot * out_rat[i]
              export_tot += q_out; step_export += q_out
              ev_i = edge_v[i]; ec_i = edge_cap[i]; er_i = edge_rat[i]; m_len = ev_i.length; k = 0
              while k < m_len
                ecap = ec_i[k]; q_edge = q_tot * er_i[k]; step_inflow[ev_i[k]] += q_edge
                if ecap > 1e-12
                  u = q_edge / ecap; max_edge_util = u if u > max_edge_util
                elsif q_edge > 1e-12
                  max_edge_util = Float::INFINITY
                end
                k += 1
              end
            end
          else
            sn_i = w_avail; s_node[i] = sn_i
          end

          s_pond = sn_i - buf_arr[i]
          s_pond = 0.0 if s_pond < 0.0
          depth_mm = (s_pond / area_i) * 1000.0
          node_peak_depth_mm[i] = depth_mm if depth_mm > node_peak_depth_mm[i]
          node_zone_steps[i] += 1 if depth_mm > City::FLOOD_THRESH_MM
          step_ponding += s_pond
          oi += 1
        end
        pond_vol_series[t] = step_ponding
        peak_outlet_step_m3 = step_export if step_export > peak_outlet_step_m3
        if record_trace
          export_series[t] = step_export; rain_series_m3[t] = step_rain; infil_series_m3[t] = step_infil
        end
        t += 1
      end

      finalize_metrics(n, s_node, s_green, area_arr, buf_arr, rain_in_tot, infil_tot, export_tot, runoff_net_tot,
                       max_edge_util, node_peak_depth_mm, node_zone_steps, pond_vol_series, peak_outlet_step_m3,
                       export_series, rain_series_m3, infil_series_m3)
    end

    def finalize_metrics(n, s_node, s_green, area_arr, buf_arr, rain_in_tot, infil_tot, export_tot, runoff_net_tot,
                         max_edge_util, node_peak_depth_mm, node_zone_steps, pond_vol_series, peak_outlet_step_m3,
                         export_series, rain_series_m3, infil_series_m3)
      final_green = s_green.sum(0.0)
      final_node = s_node.sum(0.0)
      final_storage = final_green + final_node
      final_ponding = 0.0
      i = 0
      while i < n
        buf_i = buf_arr ? buf_arr[i] : City::CHAN_BUF_M3
        d = s_node[i] - buf_i
        final_ponding += d if d > 0.0
        i += 1
      end
      residual = rain_in_tot - (infil_tot + export_tot + final_storage)
      rel_res = residual.abs / [rain_in_tot, 1.0].max

      n_steps = pond_vol_series.length
      peak_pond = pond_vol_series.max || 0.0
      peak_step = pond_vol_series.index(peak_pond) || 0
      rec_step = n_steps
      if peak_pond > 1e-9
        thresh = 0.05 * peak_pond
        tt = peak_step + 1
        while tt < n_steps
          if pond_vol_series[tt] <= thresh
            rec_step = tt
            break
          end
          tt += 1
        end
      else
        rec_step = 0
      end

      dist_depths = if n == 16
                      City::DISTRICTS.map { |d| Stats.mean(d[:nodes].map { |nid| node_peak_depth_mm[nid] }) }
                    else
                      node_peak_depth_mm
                    end
      max_d = node_peak_depth_mm.max || 0.0
      worst_node = node_peak_depth_mm.index(max_d) || 0
      flooded_area = 0.0
      i = 0
      while i < n
        area_i = area_arr ? area_arr[i] : City::SUB_AREA_M2
        flooded_area += area_i if node_peak_depth_mm[i] > City::FLOOD_THRESH_MM
        i += 1
      end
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
        trace: export_series ? {
          rain_m3: rain_series_m3, infil_m3: infil_series_m3,
          export_m3: export_series, ponding_m3: pond_vol_series
        } : nil
      }
    end
  end
end
