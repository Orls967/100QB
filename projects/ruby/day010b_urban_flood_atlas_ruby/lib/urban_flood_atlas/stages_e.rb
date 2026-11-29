# frozen_string_literal: true

require_relative 'rng'
require_relative 'city'
require_relative 'rain'
require_relative 'network'
require_relative 'stats'

module UrbanFloodAtlas
  # Group E (S39-S48): Equal-Budget Green Policies, Land Covers, Drainage Disruptions,
  # 5,120-Scenario Parallel Execution (Process.fork), Scenario CSVs, Policy Rankings, and Rain-Shape Contrasts.
  module StagesE
    module_function

    SCENARIO_HEADERS = %w[
      scenario_id topo_id rain_id cover_id drainage_id policy_id
      rain_m3 infil_capture_m3 export_m3 final_storage_m3 peak_ponding_m3
      max_depth_mm mean_peak_depth_mm zone_hours recession_hours
      jain_equity district_gini rel_residual max_edge_util
    ].freeze

    def run(ctx)
      s39_green_allocations(ctx)
      s40_budget_parity(ctx)
      s41_cover_scenarios(ctx)
      s42_drainage_conditions(ctx)
      s43_factorial_design(ctx)
      s44_factorial_parallel_run(ctx)
      s45_scenario_csv_writer(ctx)
      s46_grid_aggregates(ctx)
      s47_policy_ranking_and_disparity(ctx)
      s48_rain_shape_effects(ctx)
    end

    def s39_green_allocations(ctx)
      t0 = Time.now
      rows = []
      City::GREEN_POLICIES.each do |gp|
        gp[:alloc].each_with_index do |g, i|
          cap_m3 = g * City::SUB_AREA_M2 * City::GREEN_CAP_DEPTH_M
          infil_m3 = g * City::SUB_AREA_M2 * City::GREEN_INFIL_MM_HR * 0.001 * City::DT_HOURS
          rows << [gp[:code], gp[:name], i, City::DISTRICTS[City.district_of(i)][:name], g, cap_m3, infil_m3]
        end
      end
      ctx.write_csv('S39', 'out/s39_green_allocations.csv',
                    %w[policy_id name node district green_alloc cap_vol_m3 max_infil_m3_step], rows)
      ctx.record_stage('S39', 'green_allocations', Time.now - t0, 1)
    end

    def s40_budget_parity(ctx)
      t0 = Time.now
      rows = []
      max_budget_err = 0.0
      max_node_alloc = 0.0
      City::GREEN_POLICIES.each do |gp|
        a = gp[:alloc]
        obs_sum = a.sum(0.0)
        b_err = (obs_sum - gp[:budget]).abs
        max_budget_err = b_err if b_err > max_budget_err
        mx = a.max
        max_node_alloc = mx if mx > max_node_alloc
        d_sums = City::DISTRICTS.map { |d| d[:nodes].sum(0.0) { |i| a[i] } }
        rows << [gp[:code], gp[:name], gp[:budget], obs_sum, b_err, a.min, mx, Stats.sd(a), *d_sums, mx <= 0.45 + 1e-12 ? 1 : 0]
      end
      ctx.metrics[:c10_max_budget_err] = max_budget_err
      ctx.metrics[:c10_max_node_alloc] = max_node_alloc
      ctx.write_csv('S40', 'out/s40_budget_parity.csv',
                    %w[policy_id name budget_target observed_budget budget_err min_alloc max_alloc sd_alloc
                       nw_sum ne_sum sw_sum se_sum within_cap_ok], rows)
      ctx.record_stage('S40', 'budget_parity', Time.now - t0, 1)
    end

    def s41_cover_scenarios(ctx)
      t0 = Time.now
      rows = []
      City::LAND_COVERS.each do |lc|
        City::GREEN_POLICIES.each do |gp|
          res = Network.simulate(topology: Network::TOPOLOGIES[1], rain_mm_hr: Rain::PROFILES[4][:series],
                                 imp_frac: lc[:imp_frac], infil_mm_hr: lc[:infil_mm_hr], green_alloc: gp[:alloc])
          rows << [lc[:code], gp[:code], lc[:imp_frac], lc[:infil_mm_hr], res[:runoff_net_m3],
                   res[:infil_capture_m3], res[:peak_ponding_m3], res[:max_depth_mm], res[:jain_equity]]
        end
      end
      ctx.write_csv('S41', 'out/s41_cover_scenarios.csv',
                    %w[cover_id policy_id imp_frac infil_mm_hr runoff_net_m3 infil_capture_m3 peak_ponding_m3 max_depth_mm jain_equity], rows)
      ctx.record_stage('S41', 'cover_scenarios', Time.now - t0, 1)
    end

    def s42_drainage_conditions(ctx)
      t0 = Time.now
      rows = []
      Network::TOPOLOGIES.each do |tp|
        City::DRAINAGE_CONDITIONS.each do |dc|
          d_idx = dc[:idx]
          e_mults = tp[:edges].map { |u, v, _| City.edge_multiplier(d_idx, u, v) }
          o_mults = tp[:outlet_caps].keys.map { |oid| City.outlet_multiplier(d_idx, oid) }
          res = Network.simulate(topology: tp, rain_mm_hr: Rain::PROFILES[5][:series], imp_frac: 0.75,
                                 infil_mm_hr: 14.0, green_alloc: City::GREEN_POLICIES[1][:alloc], drainage_idx: d_idx)
          rows << [tp[:code], dc[:code], e_mults.count(&:positive?), o_mults.count(&:positive?),
                   Stats.mean(e_mults), Stats.mean(o_mults), res[:peak_ponding_m3], res[:export_m3],
                   res[:max_depth_mm], res[:jain_equity]]
        end
      end
      ctx.write_csv('S42', 'out/s42_drainage_conditions.csv',
                    %w[topo_id drainage_id active_edges active_outlets mean_edge_mult mean_outlet_mult
                       peak_ponding_m3 export_m3 max_depth_mm jain_equity], rows)
      ctx.record_stage('S42', 'drainage_conditions', Time.now - t0, 1)
    end

    def s43_factorial_design(ctx)
      t0 = Time.now
      t_ids = ctx.small? ? [1, 2] : (0..3).to_a
      r_ids = ctx.small? ? [0, 1, 4, 5] : (0..7).to_a
      c_ids = ctx.small? ? [0, 2] : (0..3).to_a
      d_ids = ctx.small? ? [0, 3, 5, 6] : (0..7).to_a
      g_ids = (0..4).to_a

      jobs = []
      sc_num = 0
      t_ids.each do |tid|
        r_ids.each do |rid|
          c_ids.each do |cid|
            d_ids.each do |did|
              g_ids.each do |gid|
                sc_num += 1
                jobs << [sc_num, tid, rid, cid, did, gid]
              end
            end
          end
        end
      end
      ctx.metrics[:factorial_jobs] = jobs
      ctx.write_csv('S43', 'out/s43_factorial_design.csv',
                    %w[factor full_levels active_levels description],
                    [
                      ['topologies', 4, t_ids.length, 'T0_Parallel..T3_Mesh'],
                      ['rain_profiles', 8, r_ids.length, 'R0..R7_4_equal_total_pairs'],
                      ['land_covers', 4, c_ids.length, 'L0..L3_25pct_to_90pct_imp'],
                      ['drainage_conditions', 8, d_ids.length, 'D0..D7_normal_to_compound'],
                      ['green_policies', 5, g_ids.length, 'G0_None_plus_4_equal_budget'],
                      ['total_scenarios', 5120, jobs.length, ctx.small? ? 'small_subset' : 'full_factorial_grid']
                    ], skip_vacuous: true)
      ctx.record_stage('S43', 'factorial_design', Time.now - t0, 1)
    end

    def s44_factorial_parallel_run(ctx)
      t0 = Time.now
      jobs = ctx.metrics[:factorial_jobs]
      results = RNG.parallel_map(jobs, workers: ctx.workers) do |job|
        sc_num, tid, rid, cid, did, gid = job
        tp = Network::TOPOLOGIES[tid]
        rp = Rain::PROFILES[rid]
        lc = City::LAND_COVERS[cid]
        gp = City::GREEN_POLICIES[gid]
        dc = City::DRAINAGE_CONDITIONS[did]
        res = Network.simulate(topology: tp, rain_mm_hr: rp[:series], imp_frac: lc[:imp_frac],
                               infil_mm_hr: lc[:infil_mm_hr], green_alloc: gp[:alloc], drainage_idx: did)
        {
          sc_num: sc_num, tid: tid, rid: rid, cid: cid, did: did, gid: gid,
          csv_row: [
            format('sc_%04d', sc_num), tp[:code], rp[:code], lc[:code], dc[:code], gp[:code],
            res[:rain_m3], res[:infil_capture_m3], res[:export_m3], res[:final_storage_m3],
            res[:peak_ponding_m3], res[:max_depth_mm], res[:mean_peak_depth_mm],
            res[:zone_hours], res[:recession_hours], res[:jain_equity], res[:district_gini],
            res[:rel_residual], res[:max_edge_util]
          ],
          dist_depths: res[:district_peak_depths],
          node_depths: res[:node_peak_depths]
        }
      end

      ctx.metrics[:factorial_results] = results
      ctx.metrics[:c1_factorial_max_rel_res] = results.map { |r| r[:csv_row][17] }.max
      ctx.metrics[:c8_factorial_max_util] = results.map { |r| r[:csv_row][18] }.max
      jains = results.map { |r| r[:csv_row][15] }
      ginis = results.map { |r| r[:csv_row][16] }
      ctx.metrics[:c11_factorial_min_jain] = jains.min
      ctx.metrics[:c11_factorial_max_jain] = jains.max
      ctx.metrics[:c11_factorial_min_gini] = ginis.min
      ctx.metrics[:c11_factorial_max_gini] = ginis.max

      el = Time.now - t0
      ctx.write_csv('S44', 'out/s44_parallel_exec.csv',
                    %w[workers scenarios_count elapsed_sec throughput_runs_per_s max_rel_residual max_edge_util],
                    [[ctx.workers, results.length, el, results.length / [el, 1e-6].max,
                      ctx.metrics[:c1_factorial_max_rel_res], ctx.metrics[:c8_factorial_max_util]]],
                    deterministic: false, skip_vacuous: true)
      ctx.record_stage('S44', 'factorial_parallel_run', el, 1)
    end

    def s45_scenario_csv_writer(ctx)
      t0 = Time.now
      results = ctx.metrics[:factorial_results]
      results.each do |rec|
        rel = format('out/scenarios/sc_%04d.csv', rec[:sc_num])
        ctx.write_csv('S45', rel, SCENARIO_HEADERS, [rec[:csv_row]], deterministic: true, skip_vacuous: true, family: 'scenario_csv')
      end
      ctx.write_csv('S45', 'out/s45_scenarios_manifest.csv',
                    %w[first_file last_file scenarios_written],
                    [[format('out/scenarios/sc_%04d.csv', results.first[:sc_num]),
                      format('out/scenarios/sc_%04d.csv', results.last[:sc_num]),
                      results.length]], skip_vacuous: true)
      ctx.record_stage('S45', 'scenario_csv_writer', Time.now - t0, results.length + 1)
    end

    def aggregate_group_row(group_type, group_val, subset)
      ponds = subset.map { |r| r[:csv_row][10] }
      med_p, iqr_p = Stats.median_iqr(ponds)
      depths = subset.map { |r| r[:csv_row][11] }
      zones = subset.map { |r| r[:csv_row][13] }
      jains = subset.map { |r| r[:csv_row][15] }
      infils = subset.map { |r| r[:csv_row][7] }
      exports = subset.map { |r| r[:csv_row][8] }
      [group_type, group_val, subset.length, Stats.mean(ponds), med_p, iqr_p,
       Stats.mean(depths), Stats.mean(zones), Stats.mean(jains), Stats.mean(infils), Stats.mean(exports)]
    end

    def s46_grid_aggregates(ctx)
      t0 = Time.now
      results = ctx.metrics[:factorial_results]
      ctx.write_csv('S46', 'out/large_s46_all_5120.csv', SCENARIO_HEADERS, results.map { |r| r[:csv_row] },
                    deterministic: false, skip_vacuous: false, family: 'large_master_csv')

      rows = [aggregate_group_row('overall', 'ALL', results)]
      [
        ['topology', :tid, ->(k) { Network::TOPOLOGIES[k][:code] }],
        ['rain_profile', :rid, ->(k) { Rain::PROFILES[k][:code] }],
        ['land_cover', :cid, ->(k) { City::LAND_COVERS[k][:code] }],
        ['drainage', :did, ->(k) { City::DRAINAGE_CONDITIONS[k][:code] }],
        ['policy', :gid, ->(k) { City::GREEN_POLICIES[k][:code] }]
      ].each do |gtype, key, namer|
        results.group_by { |r| r[key] }.sort_by(&:first).each do |k, sub|
          rows << aggregate_group_row(gtype, namer.call(k), sub)
        end
      end

      ctx.write_csv('S46', 'out/s46_grid_aggregates.csv',
                    %w[group_type group_value scenario_count mean_peak_pond_m3 median_peak_pond_m3 iqr_peak_pond_m3
                       mean_max_depth_mm mean_zone_hours mean_jain_equity mean_infil_capture_m3 mean_export_m3], rows)
      ctx.record_stage('S46', 'grid_aggregates', Time.now - t0, 2)
    end

    def s47_policy_ranking_and_disparity(ctx)
      t0 = Time.now
      results = ctx.metrics[:factorial_results]
      regimes = [
        ['ALL', ->(_r) { true }],
        ['MILD_D0_D2', ->(r) { r[:did] <= 2 }],
        ['BLOCKED_D3_D7', ->(r) { r[:did] >= 3 }],
        ['OUTLET_SHOCK_D5_D7', ->(r) { r[:did] >= 5 }]
      ]

      rank_rows = []
      regime_stats = {}
      regimes.each do |rname, pred|
        sub_reg = results.select(&pred)
        next if sub_reg.empty?

        blocks = sub_reg.group_by { |r| [r[:tid], r[:rid], r[:cid], r[:did]] }.values
        win_cnt = Hash.new(0)
        blocks.each do |blk|
          act = blk.select { |r| r[:gid].positive? }
          min_p = act.map { |r| r[:csv_row][10] }.min
          act.each { |r| win_cnt[r[:gid]] += 1 if (r[:csv_row][10] - min_p).abs <= 1e-6 }
        end

        g0_mean = Stats.mean(sub_reg.select { |r| r[:gid].zero? }.map { |r| r[:csv_row][10] })
        regime_stats[rname] = {}
        (0..4).each do |gid|
          pol_sub = sub_reg.select { |r| r[:gid] == gid }
          next if pol_sub.empty?

          ponds = pol_sub.map { |r| r[:csv_row][10] }
          med_p, iqr_p = Stats.median_iqr(ponds)
          mp = Stats.mean(ponds)
          md = Stats.mean(pol_sub.map { |r| r[:csv_row][11] })
          mz = Stats.mean(pol_sub.map { |r| r[:csv_row][13] })
          mj = Stats.mean(pol_sub.map { |r| r[:csv_row][15] })
          mg = Stats.mean(pol_sub.map { |r| r[:csv_row][16] })
          red_pct = g0_mean.positive? ? 100.0 * (g0_mean - mp) / g0_mean : 0.0
          wrate = gid.zero? || blocks.empty? ? 0.0 : win_cnt[gid].to_f / blocks.length

          regime_stats[rname][gid] = { mean_pond: mp, max_depth: md, zone_hr: mz, jain: mj, red_pct: red_pct, win_rate: wrate }
          rank_rows << [rname, City::GREEN_POLICIES[gid][:code], pol_sub.length, mp, med_p, iqr_p, md, mz, mj, mg, red_pct, wrate]
        end
      end

      pair_rows = []
      full_blocks = results.group_by { |r| [r[:tid], r[:rid], r[:cid], r[:did]] }.values
      (0..4).to_a.combination(2) do |ga, gb|
        diffs = []; j_diffs = []; win_b = 0
        full_blocks.each do |blk|
          ra = blk.find { |r| r[:gid] == ga }; rb = blk.find { |r| r[:gid] == gb }
          next unless ra && rb

          d = rb[:csv_row][10] - ra[:csv_row][10]
          diffs << d
          j_diffs << (rb[:csv_row][15] - ra[:csv_row][15])
          win_b += 1 if d < -1e-6
        end
        next if diffs.empty?

        pair_rows << [City::GREEN_POLICIES[ga][:code], City::GREEN_POLICIES[gb][:code], diffs.length,
                      Stats.mean(diffs), Stats.sd(diffs), Stats.se_iid(diffs), Stats.mean(j_diffs), win_b.to_f / diffs.length]
      end

      # Measure grid blockage shifts (D1..D7 vs matched D0 baseline)
      d0_drops = 0; d0_inc = 0; d0_eq = 0
      results.group_by { |r| [r[:tid], r[:rid], r[:cid], r[:gid]] }.each_value do |grp|
        base = grp.find { |r| r[:did].zero? }
        next unless base

        bp = base[:csv_row][10]
        grp.each do |r|
          next if r[:did].zero?

          dp = r[:csv_row][10] - bp
          if dp < -1.0 then d0_drops += 1
          elsif dp > 1.0 then d0_inc += 1
          else d0_eq += 1
          end
        end
      end

      all_s = regime_stats['ALL']
      act_ponds = [1, 2, 3, 4].map { |g| all_s[g][:mean_pond] }
      ctx.metrics[:c12_g0_mean_pond] = all_s[0][:mean_pond]
      ctx.metrics[:c12_best_active_pond] = act_ponds.min
      ctx.metrics[:c12_worst_active_pond] = act_ponds.max
      ctx.metrics[:c12_active_spread_m3] = act_ponds.max - act_ponds.min
      ctx.metrics[:c12_active_spread_pct] = 100.0 * (act_ponds.max - act_ponds.min) / [act_ponds.max, 1.0].max
      ctx.metrics[:c12_best_vs_g0_red_pct] = 100.0 * (all_s[0][:mean_pond] - act_ponds.min) / [all_s[0][:mean_pond], 1.0].max

      shock_s = regime_stats['OUTLET_SHOCK_D5_D7'] || all_s
      ctx.metrics[:c17_shock_g3_red_vs_g1_pct] = 100.0 * (shock_s[1][:mean_pond] - shock_s[3][:mean_pond]) / [shock_s[1][:mean_pond], 1.0].max
      ctx.metrics[:c17_shock_g2_red_vs_g1_pct] = 100.0 * (shock_s[1][:mean_pond] - shock_s[2][:mean_pond]) / [shock_s[1][:mean_pond], 1.0].max
      ctx.metrics[:c17_shock_g3_vs_g4_pct] = 100.0 * (shock_s[4][:mean_pond] - shock_s[3][:mean_pond]) / [shock_s[4][:mean_pond], 1.0].max
      ctx.metrics[:c9_full_grid_drops] = d0_drops
      ctx.metrics[:c9_full_grid_increases] = d0_inc
      ctx.metrics[:c9_full_grid_equal] = d0_eq
      ctx.metrics[:regime_stats] = regime_stats

      ctx.write_csv('S47', 'out/s47_policy_ranking.csv',
                    %w[regime policy_id scenario_count mean_peak_pond_m3 median_peak_pond_m3 iqr_peak_pond_m3
                       mean_max_depth_mm mean_zone_hours mean_jain_equity mean_district_gini
                       pct_reduction_vs_g0 best_active_win_rate], rank_rows)
      ctx.write_csv('S47', 'out/s47_policy_pairwise_gaps.csv',
                    %w[policy_a policy_b matched_blocks mean_diff_b_minus_a_m3 sd_diff_m3 se_diff_m3 mean_diff_jain frac_b_lower_pond], pair_rows)
      ctx.record_stage('S47', 'policy_ranking_and_disparity', Time.now - t0, 2)
    end

    def s48_rain_shape_effects(ctx)
      t0 = Time.now
      results = ctx.metrics[:factorial_results]
      rows = []
      pair_names = ['PairA_144_Stepped_minus_Uniform', 'PairB_180_Late_minus_Early',
                    'PairC_216_Burst_minus_Bimodal', 'PairD_288_Skew_minus_Triple']
      max_pair_abs_diff = 0.0

      4.times do |pid|
        ra_id = 2 * pid; rb_id = 2 * pid + 1
        blocks = results.select { |r| r[:rid] == ra_id || r[:rid] == rb_id }.group_by { |r| [r[:tid], r[:cid], r[:did], r[:gid]] }.values
        dp = []; dd = []; dz = []; dj = []; b_worse = 0
        blocks.each do |blk|
          ra = blk.find { |r| r[:rid] == ra_id }; rb = blk.find { |r| r[:rid] == rb_id }
          next unless ra && rb

          diff_p = rb[:csv_row][10] - ra[:csv_row][10]
          dp << diff_p
          dd << (rb[:csv_row][11] - ra[:csv_row][11])
          dz << (rb[:csv_row][13] - ra[:csv_row][13])
          dj << (rb[:csv_row][15] - ra[:csv_row][15])
          b_worse += 1 if diff_p > 1e-6
        end
        next if dp.empty?

        mp = Stats.mean(dp)
        max_pair_abs_diff = mp.abs if mp.abs > max_pair_abs_diff
        rows << [pid, pair_names[pid], Rain::PROFILES[ra_id][:target_mm], dp.length,
                 mp, Stats.sd(dp), Stats.mean(dd), Stats.mean(dz), Stats.mean(dj), b_worse.to_f / dp.length]
      end
      ctx.metrics[:c4_shape_effect_max_m3] = max_pair_abs_diff
      ctx.metrics[:rain_shape_rows] = rows
      ctx.write_csv('S48', 'out/s48_rain_shape_effects.csv',
                    %w[pair_id contrast target_mm matched_blocks mean_diff_pond_m3 sd_diff_pond_m3
                       mean_diff_max_depth_mm mean_diff_zone_hours mean_diff_jain frac_b_higher_pond], rows)
      ctx.record_stage('S48', 'rain_shape_effects', Time.now - t0, 1)
    end
  end
end
