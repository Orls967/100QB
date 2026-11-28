# frozen_string_literal: true

require_relative 'city'
require_relative 'rain'
require_relative 'network'
require_relative 'stats'

module UrbanFloodAtlas
  # Group B (S09-S18): Synthetic Rainfall Profiles, Equal-Total Pairs,
  # Volume Conversion, Infiltration, Land Cover, Runoff, Green Capture, and Bounds Audit.
  module StagesB
    module_function

    def run(ctx)
      s09_rain_profiles(ctx); s10_rain_pairs(ctx); s11_volume_units(ctx)
      s12_infiltration(ctx); s13_land_cover(ctx); s14_runoff_matrix(ctx)
      s15_green_capture(ctx); s16_subcatchment_balance(ctx); s17_hyetograph_stats(ctx); s18_rain_bounds(ctx)
    end

    def s09_rain_profiles(ctx)
      t0 = Time.now
      rows = Rain::PROFILES.map do |p|
        st = Rain.stats(p[:series])
        [p[:code], p[:name], p[:pair_id], p[:target_mm], st[:total_mm], st[:total_vol_city_m3],
         st[:peak_mm_hr], st[:peak_step], st[:peak_hour]]
      end
      ctx.write_csv('S09', 'out/s09_rain_profiles.csv',
                    %w[rain_id name pair_id target_mm total_mm total_vol_city_m3 peak_mm_hr peak_step peak_hour], rows)
      ctx.record_stage('S09', 'rain_profiles', Time.now - t0, 1)
    end

    def s10_rain_pairs(ctx)
      t0 = Time.now
      max_diff_m3 = 0.0
      rows = (0..3).map do |pid|
        pa, pb = Rain::PROFILES.select { |p| p[:pair_id] == pid }
        sa = Rain.stats(pa[:series]); sb = Rain.stats(pb[:series])
        diff_m3 = (sa[:total_vol_city_m3] - sb[:total_vol_city_m3]).abs
        max_diff_m3 = diff_m3 if diff_m3 > max_diff_m3
        [pid, pa[:code], pb[:code], pa[:target_mm], sa[:total_vol_city_m3], sb[:total_vol_city_m3],
         diff_m3, sa[:peak_mm_hr], sb[:peak_mm_hr], sa[:peak_hour], sb[:peak_hour]]
      end
      ctx.metrics[:c4_pair_max_diff_m3] = max_diff_m3
      ctx.write_csv('S10', 'out/s10_rain_pairs.csv',
                    %w[pair_id rain_a rain_b target_mm vol_a_m3 vol_b_m3 abs_diff_m3 peak_a_mm_hr peak_b_mm_hr peak_hr_a peak_hr_b], rows)
      ctx.record_stage('S10', 'rain_pairs', Time.now - t0, 1)
    end

    def s11_volume_units(ctx)
      t0 = Time.now
      rows = Rain::PROFILES.map do |p|
        sub_m3 = Rain.stats(p[:series])[:total_mm] * 0.001 * City::SUB_AREA_M2
        [p[:code], p[:target_mm], City::SUB_AREA_M2, sub_m3, sub_m3 * 16.0]
      end
      ctx.write_csv('S11', 'out/s11_volume_units.csv', %w[rain_id total_mm sub_area_m2 sub_vol_m3 city_vol_m3], rows)
      ctx.record_stage('S11', 'volume_units', Time.now - t0, 1)
    end

    def s12_infiltration(ctx)
      t0 = Time.now
      rows = City::LAND_COVERS.map do |lc|
        res = Network.simulate(topology: Network::TOPOLOGIES[0], rain_mm_hr: Rain::PROFILES[4][:series],
                               imp_frac: lc[:imp_frac], infil_mm_hr: lc[:infil_mm_hr], green_alloc: City::GREEN_POLICIES[0][:alloc])
        [lc[:code], lc[:imp_frac], lc[:infil_mm_hr], res[:rain_m3], res[:infil_only_m3], res[:runoff_net_m3], res[:rel_residual]]
      end
      ctx.write_csv('S12', 'out/s12_infiltration.csv',
                    %w[cover_id imp_frac infil_mm_hr rain_m3 infil_only_m3 runoff_net_m3 rel_residual], rows)
      ctx.record_stage('S12', 'infiltration', Time.now - t0, 1)
    end

    def s13_land_cover(ctx)
      t0 = Time.now
      rows = []
      Rain::PROFILES.first(4).each do |rp|
        City::LAND_COVERS.each do |lc|
          res = Network.simulate(topology: Network::TOPOLOGIES[0], rain_mm_hr: rp[:series],
                                 imp_frac: lc[:imp_frac], infil_mm_hr: lc[:infil_mm_hr], green_alloc: City::GREEN_POLICIES[0][:alloc])
          rows << [rp[:code], lc[:code], lc[:imp_frac], res[:runoff_net_m3], res[:infil_capture_m3], res[:peak_outlet_m3_s]]
        end
      end
      ctx.write_csv('S13', 'out/s13_land_cover.csv',
                    %w[rain_id cover_id imp_frac runoff_net_m3 infil_capture_m3 peak_outlet_m3_s], rows)
      ctx.record_stage('S13', 'land_cover', Time.now - t0, 1)
    end

    def s14_runoff_matrix(ctx)
      t0 = Time.now
      rows = []
      Rain::PROFILES.each do |rp|
        City::LAND_COVERS.each do |lc|
          res = Network.simulate(topology: Network::TOPOLOGIES[1], rain_mm_hr: rp[:series],
                                 imp_frac: lc[:imp_frac], infil_mm_hr: lc[:infil_mm_hr], green_alloc: City::GREEN_POLICIES[1][:alloc])
          rows << [rp[:code], lc[:code], res[:rain_m3], res[:runoff_net_m3], res[:peak_ponding_m3], res[:rel_residual]]
        end
      end
      ctx.write_csv('S14', 'out/s14_runoff_matrix.csv',
                    %w[rain_id cover_id rain_m3 runoff_net_m3 peak_ponding_m3 rel_residual], rows)
      ctx.record_stage('S14', 'runoff_matrix', Time.now - t0, 1)
    end

    def s15_green_capture(ctx)
      t0 = Time.now
      rows = City::GREEN_POLICIES.map do |gp|
        res = Network.simulate(topology: Network::TOPOLOGIES[1], rain_mm_hr: Rain::PROFILES[4][:series],
                               imp_frac: 0.75, infil_mm_hr: 14.0, green_alloc: gp[:alloc])
        [gp[:code], gp[:name], gp[:budget], res[:infil_capture_m3], res[:runoff_net_m3], res[:peak_ponding_m3]]
      end
      ctx.write_csv('S15', 'out/s15_green_capture.csv',
                    %w[policy_id name budget infil_capture_m3 runoff_net_m3 peak_ponding_m3], rows)
      ctx.record_stage('S15', 'green_capture', Time.now - t0, 1)
    end

    def s16_subcatchment_balance(ctx)
      t0 = Time.now
      # Isolate each subcatchment individually (zero inter-node edges) to verify local volume balance
      iso = Network.build_topology(99, 'ISO', 'Isolated16', [], (0..15).to_h { |i| [i, 120.0] })
      gp = City::GREEN_POLICIES[2][:alloc]
      res = Network.simulate(topology: iso, rain_mm_hr: Rain::PROFILES[5][:series], imp_frac: 0.75, infil_mm_hr: 14.0, green_alloc: gp)
      rows = (0..15).map { |i| [i, City.district_of(i), gp[i], res[:node_peak_depths][i], res[:rain_m3] / 16.0] }
      ctx.write_csv('S16', 'out/s16_subcatchment_balance.csv',
                    %w[node district green_alloc peak_depth_mm node_rain_m3], rows)
      ctx.record_stage('S16', 'subcatchment_balance', Time.now - t0, 1)
    end

    def s17_hyetograph_stats(ctx)
      t0 = Time.now
      rows = []
      (0...City::TOTAL_STEPS).step(12).each do |t|
        rows << [t, t * City::DT_HOURS, *Rain::PROFILES.map { |p| p[:series][t] }]
      end
      ctx.write_csv('S17', 'out/s17_hyetographs_summary.csv',
                    ['step', 'hour', *Rain::PROFILES.map { |p| p[:code] }], rows)
      ctx.record_stage('S17', 'hyetograph_stats', Time.now - t0, 1)
    end

    def s18_rain_bounds(ctx)
      t0 = Time.now
      rows = Rain::PROFILES.map do |p|
        [p[:code], p[:series].min, p[:series].max, p[:series].drop(City::RAIN_STEPS).max]
      end
      ctx.write_csv('S18', 'out/s18_rain_bounds_audit.csv', %w[rain_id min_mm_hr max_mm_hr dry_tail_max], rows)
      ctx.record_stage('S18', 'rain_bounds_audit', Time.now - t0, 1)
    end
  end
end
