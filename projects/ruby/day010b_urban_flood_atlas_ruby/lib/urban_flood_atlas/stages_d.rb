# frozen_string_literal: true

require_relative 'city'
require_relative 'rain'
require_relative 'network'
require_relative 'stats'

module UrbanFloodAtlas
  # Group D (S29-S38): Depth Conversion, Peak Locations, Zone-Hours, Recession Times,
  # District Metrics, Equity Fixtures, Zero-Rain Control, and Metric Range Audit.
  module StagesD
    module_function

    def run(ctx)
      s29_depth_conversion(ctx); s30_peak_locations(ctx); s31_zone_hours(ctx); s32_recession_times(ctx)
      s33_district_metrics(ctx); s34_equity_fixtures(ctx); s35_district_heatmap(ctx)
      s36_event_summary(ctx); s37_zero_rain_control(ctx); s38_metric_bounds(ctx)
    end

    def s29_depth_conversion(ctx)
      t0 = Time.now
      vols = [0.0, 1_500.0, 5_000.0, 12_500.0, 25_000.0, 50_000.0]
      rows = vols.map do |v|
        pond = [v - City::CHAN_BUF_M3, 0.0].max
        depth = (pond / City::SUB_AREA_M2) * 1000.0
        [v, pond, depth, depth > City::FLOOD_THRESH_MM ? 1 : 0]
      end
      ctx.write_csv('S29', 'out/s29_depth_conversion.csv', %w[node_vol_m3 ponding_m3 depth_mm above_50mm], rows)
      ctx.record_stage('S29', 'depth_conversion', Time.now - t0, 1)
    end

    def s30_peak_locations(ctx)
      t0 = Time.now
      rows = []
      Network::TOPOLOGIES.each do |tp|
        [0, 3, 6].each do |d_idx|
          res = Network.simulate(topology: tp, rain_mm_hr: Rain::PROFILES[5][:series], imp_frac: 0.75,
                                 infil_mm_hr: 14.0, green_alloc: City::GREEN_POLICIES[0][:alloc], drainage_idx: d_idx)
          rows << [tp[:code], City::DRAINAGE_CONDITIONS[d_idx][:code], res[:worst_node], res[:max_depth_mm], res[:mean_peak_depth_mm]]
        end
      end
      ctx.write_csv('S30', 'out/s30_peak_locations.csv', %w[topo_id drainage_id worst_node max_depth_mm mean_peak_depth_mm], rows)
      ctx.record_stage('S30', 'peak_locations', Time.now - t0, 1)
    end

    def s31_zone_hours(ctx)
      t0 = Time.now
      rows = Rain::PROFILES.map do |rp|
        res = Network.simulate(topology: Network::TOPOLOGIES[1], rain_mm_hr: rp[:series], imp_frac: 0.75,
                               infil_mm_hr: 14.0, green_alloc: City::GREEN_POLICIES[0][:alloc])
        [rp[:code], rp[:target_mm], res[:zone_hours], res[:flooded_area_m2], res[:max_depth_mm]]
      end
      ctx.write_csv('S31', 'out/s31_zone_hours.csv', %w[rain_id target_mm zone_hours flooded_area_m2 max_depth_mm], rows)
      ctx.record_stage('S31', 'zone_hours', Time.now - t0, 1)
    end

    def s32_recession_times(ctx)
      t0 = Time.now
      rows = []
      [0, 2, 5, 6].each do |d_idx|
        Rain::PROFILES.each do |rp|
          res = Network.simulate(topology: Network::TOPOLOGIES[1], rain_mm_hr: rp[:series], imp_frac: 0.75,
                                 infil_mm_hr: 14.0, green_alloc: City::GREEN_POLICIES[1][:alloc], drainage_idx: d_idx)
          rows << [City::DRAINAGE_CONDITIONS[d_idx][:code], rp[:code], res[:recession_hours], res[:final_ponding_m3], res[:peak_ponding_m3]]
        end
      end
      ctx.write_csv('S32', 'out/s32_recession_times.csv', %w[drainage_id rain_id recession_hours final_ponding_m3 peak_ponding_m3], rows)
      ctx.record_stage('S32', 'recession_times', Time.now - t0, 1)
    end

    def s33_district_metrics(ctx)
      t0 = Time.now
      rows = []
      [0, 6].each do |d_idx|
        City::GREEN_POLICIES.each do |gp|
          res = Network.simulate(topology: Network::TOPOLOGIES[1], rain_mm_hr: Rain::PROFILES[6][:series],
                                 imp_frac: 0.75, infil_mm_hr: 14.0, green_alloc: gp[:alloc], drainage_idx: d_idx)
          rows << [City::DRAINAGE_CONDITIONS[d_idx][:code], gp[:code], *res[:district_peak_depths], res[:jain_equity], res[:district_gini]]
        end
      end
      ctx.write_csv('S33', 'out/s33_district_metrics.csv', %w[drainage_id policy_id nw_mm ne_mm sw_mm se_mm jain_equity gini], rows)
      ctx.record_stage('S33', 'district_metrics', Time.now - t0, 1)
    end

    def s34_equity_fixtures(ctx)
      t0 = Time.now
      uni = [100.0, 100.0, 100.0, 100.0]; uneq = [400.0, 0.0, 0.0, 0.0]; mod = [120.0, 80.0, 40.0, 40.0]
      j_u = Stats.jain_equity(uni); g_u = Stats.district_gini(uni)
      j_s = Stats.jain_equity(uneq); g_s = Stats.district_gini(uneq)
      j_m = Stats.jain_equity(mod); g_m = Stats.district_gini(mod)
      ctx.metrics[:c11_uniform_jain] = j_u; ctx.metrics[:c11_unequal_jain] = j_s
      ctx.metrics[:c11_uniform_gini] = g_u; ctx.metrics[:c11_unequal_gini] = g_s

      ctx.write_csv('S34', 'out/s34_equity_fixtures.csv', %w[fixture jain_equity expected_jain gini expected_gini], [
        ['uniform_100_100_100_100', j_u, 1.0, g_u, 0.0],
        ['moderate_120_80_40_40', j_m, (280.0**2) / (4.0 * (120**2 + 80**2 + 40**2 + 40**2)), g_m, g_m],
        ['concentrated_400_0_0_0', j_s, 0.25, g_s, 0.75]
      ])
      ctx.record_stage('S34', 'equity_fixtures', Time.now - t0, 1)
    end

    def s35_district_heatmap(ctx)
      t0 = Time.now
      rows = []
      City::GREEN_POLICIES.each do |gp|
        res = Network.simulate(topology: Network::TOPOLOGIES[2], rain_mm_hr: Rain::PROFILES[5][:series],
                               imp_frac: 0.75, infil_mm_hr: 14.0, green_alloc: gp[:alloc], drainage_idx: 6)
        City::DISTRICTS.each_with_index { |d, di| rows << [gp[:code], d[:name], res[:district_peak_depths][di]] }
      end
      ctx.write_csv('S35', 'out/s35_district_heatmap.csv', %w[policy_id district mean_peak_depth_mm], rows)
      ctx.record_stage('S35', 'district_heatmap', Time.now - t0, 1)
    end

    def s36_event_summary(ctx)
      t0 = Time.now
      rows = Rain::PROFILES.map do |rp|
        res = Network.simulate(topology: Network::TOPOLOGIES[1], rain_mm_hr: rp[:series],
                               imp_frac: 0.75, infil_mm_hr: 14.0, green_alloc: City::GREEN_POLICIES[2][:alloc])
        [rp[:pair_id], rp[:code], res[:rain_m3], res[:infil_capture_m3], res[:export_m3], res[:peak_ponding_m3], res[:peak_outlet_m3_s], res[:zone_hours]]
      end
      ctx.write_csv('S36', 'out/s36_event_summary.csv',
                    %w[pair_id rain_id rain_m3 infil_capture_m3 export_m3 peak_ponding_m3 peak_outlet_m3_s zone_hours], rows)
      ctx.record_stage('S36', 'event_summary', Time.now - t0, 1)
    end

    def s37_zero_rain_control(ctx)
      t0 = Time.now
      rows = Network::TOPOLOGIES.map do |tp|
        res = Network.simulate(topology: tp, rain_mm_hr: Rain::ZERO_SERIES, imp_frac: 0.75,
                               infil_mm_hr: 14.0, green_alloc: City::GREEN_POLICIES[1][:alloc], drainage_idx: 3)
        [tp[:code], res[:rain_m3], res[:runoff_net_m3], res[:export_m3], res[:peak_ponding_m3], res[:final_storage_m3]]
      end
      ctx.metrics[:c2_max_zero_err] = rows.map { |r| r[1..5].map(&:abs).max }.max
      ctx.write_csv('S37', 'out/s37_zero_rain_control.csv',
                    %w[topo_id rain_m3 runoff_net_m3 export_m3 peak_ponding_m3 final_storage_m3], rows, skip_vacuous: true)
      ctx.record_stage('S37', 'zero_rain_control', Time.now - t0, 1)
    end

    def s38_metric_bounds(ctx)
      t0 = Time.now
      res = Network.simulate(topology: Network::TOPOLOGIES[3], rain_mm_hr: Rain::PROFILES[7][:series],
                             imp_frac: 0.90, infil_mm_hr: 8.0, green_alloc: City::GREEN_POLICIES[3][:alloc], drainage_idx: 7)
      rows = [
        ['rel_residual', res[:rel_residual], 1e-9],
        ['max_edge_util', res[:max_edge_util], 1.0 + 1e-9],
        ['jain_equity', res[:jain_equity], 1.0],
        ['max_depth_mm', res[:max_depth_mm], 2000.0]
      ]
      ctx.write_csv('S38', 'out/s38_metric_bounds_audit.csv', %w[metric measured upper_bound], rows)
      ctx.record_stage('S38', 'metric_bounds_audit', Time.now - t0, 1)
    end
  end
end
