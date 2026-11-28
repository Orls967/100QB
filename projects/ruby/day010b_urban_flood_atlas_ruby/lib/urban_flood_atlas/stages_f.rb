# frozen_string_literal: true

require_relative 'rng'
require_relative 'city'
require_relative 'rain'
require_relative 'network'
require_relative 'stats'

module UrbanFloodAtlas
  # Group F (S49-S56): 32 Sentinel Scenarios, 288-Step Time-Series Traces,
  # 8,192 CRN Monte Carlo Ensemble Runs, Paired Contrasts, Variance Decomposition,
  # Soil & Rainfall Sensitivity Sweeps, and Sampling Convergence.
  module StagesF
    module_function

    # 8 base physical contexts (4 D0 Normal [0,2,4,6] paired with 4 D6 EastOutletsClosed [1,3,5,7])
    # spanning light-draining (L1+R0/R2) to stressed-saturated (L2+R3/R5) regimes x 4 policies [G0..G3].
    BASE_CONTEXTS = [
      [1, 0, 1, 0], [1, 0, 1, 6], [1, 2, 1, 0], [1, 3, 2, 6],
      [2, 5, 2, 0], [2, 5, 2, 6], [3, 5, 2, 0], [3, 5, 2, 6]
    ].freeze
    SENTINEL_POLICIES = [0, 1, 2, 3].freeze

    def run(ctx)
      s49_sentinel_selection(ctx)
      s50_sentinel_traces(ctx)
      s51_crn_monte_carlo(ctx)
      s52_crn_paired_contrasts(ctx)
      s53_variance_decomposition(ctx)
      s54_soil_infiltration_sweep(ctx)
      s55_rain_intensity_sweep(ctx)
      s56_ensemble_convergence(ctx)
    end

    def build_sentinels
      list = []
      sid = 0
      BASE_CONTEXTS.each_with_index do |(tid, rid, cid, did), ctx_id|
        SENTINEL_POLICIES.each do |gid|
          sid += 1
          list << { sid: sid, label: format('SN%02d', sid), ctx_id: ctx_id, tid: tid, rid: rid, cid: cid, did: did, gid: gid }
        end
      end
      list
    end

    def s49_sentinel_selection(ctx)
      t0 = Time.now
      sentinels = build_sentinels
      rows = sentinels.map do |sn|
        tp = Network::TOPOLOGIES[sn[:tid]]
        rp = Rain::PROFILES[sn[:rid]]
        lc = City::LAND_COVERS[sn[:cid]]
        dc = City::DRAINAGE_CONDITIONS[sn[:did]]
        gp = City::GREEN_POLICIES[sn[:gid]]
        res = Network.simulate(topology: tp, rain_mm_hr: rp[:series], imp_frac: lc[:imp_frac],
                               infil_mm_hr: lc[:infil_mm_hr], green_alloc: gp[:alloc], drainage_idx: sn[:did])
        sn[:det_res] = res
        [sn[:label], sn[:ctx_id], tp[:code], rp[:code], lc[:code], dc[:code], gp[:code],
         res[:peak_ponding_m3], res[:max_depth_mm], res[:jain_equity], res[:rel_residual]]
      end
      ctx.metrics[:sentinels] = sentinels
      ctx.write_csv('S49', 'out/s49_sentinel_scenarios.csv',
                    %w[sentinel_id ctx_id topo_id rain_id cover_id drainage_id policy_id
                       det_peak_pond_m3 det_max_depth_mm det_jain_equity rel_residual], rows)
      ctx.record_stage('S49', 'sentinel_selection', Time.now - t0, 1)
    end

    def s50_sentinel_traces(ctx)
      t0 = Time.now
      sentinels = ctx.metrics[:sentinels]
      traces = {}
      idx_rows = []
      sentinels.each do |sn|
        tp = Network::TOPOLOGIES[sn[:tid]]
        rp = Rain::PROFILES[sn[:rid]]
        lc = City::LAND_COVERS[sn[:cid]]
        gp = City::GREEN_POLICIES[sn[:gid]]
        dc = City::DRAINAGE_CONDITIONS[sn[:did]]
        res = Network.simulate(topology: tp, rain_mm_hr: rp[:series], imp_frac: lc[:imp_frac],
                               infil_mm_hr: lc[:infil_mm_hr], green_alloc: gp[:alloc],
                               drainage_idx: sn[:did], record_trace: true)
        tr = res[:trace]
        traces[sn[:label]] = tr
        rows = (0...City::TOTAL_STEPS).map do |t|
          [t, t * City::DT_HOURS, tr[:rain_m3][t], tr[:infil_m3][t], tr[:export_m3][t], tr[:ponding_m3][t]]
        end
        ctx.write_csv('S50', format('out/traces/trace_%02d.csv', sn[:sid]),
                      %w[step hour rain_m3 infil_m3 export_m3 ponding_m3], rows,
                      deterministic: true, skip_vacuous: true, family: 'trace_csv')
        idx_rows << [sn[:label], tp[:code], rp[:code], dc[:code], gp[:code],
                     res[:peak_ponding_m3], res[:peak_outlet_m3_s], res[:recession_hours], res[:rel_residual]]
      end
      ctx.metrics[:sentinel_traces] = traces
      ctx.write_csv('S50', 'out/s50_trace_index.csv',
                    %w[sentinel_id topo_id rain_id drainage_id policy_id peak_ponding_m3 peak_outlet_m3_s recession_hours rel_residual],
                    idx_rows)
      ctx.record_stage('S50', 'sentinel_traces', Time.now - t0, sentinels.length + 1)
    end

    def clamp(val, lo, hi)
      val < lo ? lo : (val > hi ? hi : val)
    end

    def s51_crn_monte_carlo(ctx)
      t0 = Time.now
      n_reps = ctx.small? ? 24 : 256
      ctx.metrics[:mc_n_reps] = n_reps
      tasks = []
      BASE_CONTEXTS.length.times do |cid|
        n_reps.times { |rep| tasks << [cid, rep] }
      end

      raw_draws = RNG.parallel_map(tasks, workers: ctx.workers) do |cid, rep|
        tid, rid, lcid, did = BASE_CONTEXTS[cid]
        tp = Network::TOPOLOGIES[tid]
        rp = Rain::PROFILES[rid][:series]
        lc = City::LAND_COVERS[lcid]
        rng = RNG.for_stage(51, cid * 1000 + rep)

        # Shared Common Random Numbers perturbation per (context, replicate)
        storm_mult = clamp(Math.exp(0.12 * RNG.rand_normal(rng) - 0.5 * 0.0144), 0.65, 1.50)
        infil_mult = clamp(Math.exp(0.18 * RNG.rand_normal(rng) - 0.5 * 0.0324), 0.55, 1.75)

        ar = 0.0
        pert_rain = Array.new(City::TOTAL_STEPS) do |t|
          if t < City::RAIN_STEPS
            ar = 0.75 * ar + 0.10 * RNG.rand_normal(rng)
            rp[t] * storm_mult * clamp(1.0 + ar, 0.60, 1.60)
          else
            0.0
          end
        end

        e_mults = tp[:edges].map do |u, v, _|
          base_m = City.edge_multiplier(did, u, v)
          base_m <= 0.0 ? 0.0 : base_m * clamp(Math.exp(0.10 * RNG.rand_normal(rng)), 0.70, 1.35)
        end
        o_mults = {}
        tp[:outlet_caps].each_key do |oid|
          base_o = City.outlet_multiplier(did, oid)
          o_mults[oid] = base_o <= 0.0 ? 0.0 : base_o * clamp(Math.exp(0.10 * RNG.rand_normal(rng)), 0.70, 1.35)
        end
        e_hash = {}; tp[:edges].each_with_index { |(u, v, _), idx| e_hash[[u, v]] = e_mults[idx] }
        e_ovr = ->(u, v) { e_hash[[u, v]] || 1.0 }
        o_ovr = ->(oid) { o_mults[oid] || 1.0 }

        pol_outs = SENTINEL_POLICIES.map do |gid|
          res = Network.simulate(topology: tp, rain_mm_hr: pert_rain, imp_frac: lc[:imp_frac],
                                 infil_mm_hr: lc[:infil_mm_hr], green_alloc: City::GREEN_POLICIES[gid][:alloc],
                                 drainage_idx: did, infil_mult: infil_mult, edge_override: e_ovr, outlet_override: o_ovr)
          [res[:peak_ponding_m3], res[:max_depth_mm], res[:jain_equity], res[:recession_hours], res[:rel_residual]]
        end
        [cid, rep, pol_outs]
      end

      # Organize into [ctx_id][pol_idx][rep] => [pond, depth, jain, rec, rel_res]
      mc_grid = Array.new(BASE_CONTEXTS.length) { Array.new(4) { Array.new(n_reps) } }
      max_mc_res = 0.0
      raw_draws.each do |cid, rep, pol_outs|
        4.times do |pi|
          mc_grid[cid][pi][rep] = pol_outs[pi]
          rval = pol_outs[pi][4]
          max_mc_res = rval if rval > max_mc_res
        end
      end
      ctx.metrics[:mc_grid] = mc_grid
      ctx.metrics[:c1_mc_max_rel_res] = max_mc_res

      sentinels = ctx.metrics[:sentinels]
      rows = []
      sentinels.each do |sn|
        pi = SENTINEL_POLICIES.index(sn[:gid])
        reps_arr = mc_grid[sn[:ctx_id]][pi]
        ponds = reps_arr.map { |v| v[0] }
        depths = reps_arr.map { |v| v[1] }
        jains = reps_arr.map { |v| v[2] }
        ci = Stats.ci95(ponds)
        med, iqr = Stats.median_iqr(ponds)
        p95 = Stats.quantile(ponds.sort, 0.95)
        rows << [
          sn[:label], sn[:ctx_id], Network::TOPOLOGIES[sn[:tid]][:code], Rain::PROFILES[sn[:rid]][:code],
          City::DRAINAGE_CONDITIONS[sn[:did]][:code], City::GREEN_POLICIES[sn[:gid]][:code], n_reps,
          ci[:mean], Stats.sd(ponds), ci[:se], ci[:lo], ci[:hi], med, iqr, p95,
          Stats.mean(depths), Stats.mean(jains), Stats.se_iid(jains)
        ]
      end
      ctx.metrics[:mc_summary_rows] = rows
      ctx.write_csv('S51', 'out/s51_mc_replications_summary.csv',
                    %w[sentinel_id ctx_id topo_id rain_id drainage_id policy_id reps
                       mean_peak_pond_m3 sd_pond_m3 se_pond_m3 ci95_lo_m3 ci95_hi_m3
                       median_pond_m3 iqr_pond_m3 p95_pond_m3 mean_max_depth_mm mean_jain_equity se_jain], rows)
      ctx.record_stage('S51', 'crn_monte_carlo', Time.now - t0, 1)
    end

    def paired_stats_for(ctx_indices, pi_a, pi_b, mc_grid, n_reps)
      diffs = []; jdiffs = []; win_b = 0
      ctx_indices.each do |cid|
        n_reps.times do |r|
          va = mc_grid[cid][pi_a][r]
          vb = mc_grid[cid][pi_b][r]
          d = vb[0] - va[0]
          diffs << d
          jdiffs << (vb[2] - va[2])
          win_b += 1 if d < -1e-6
        end
      end
      ci = Stats.ci95(diffs)
      t_stat = ci[:se] > 1e-12 ? (ci[:mean] / ci[:se]) : 0.0
      jci = Stats.ci95(jdiffs)
      jt = jci[:se] > 1e-12 ? (jci[:mean] / jci[:se]) : 0.0
      { n: diffs.length, mean: ci[:mean], sd: Stats.sd(diffs), se: ci[:se], t: t_stat,
        lo: ci[:lo], hi: ci[:hi], prob_b_lower: win_b.to_f / diffs.length, j_mean: jci[:mean], j_t: jt }
    end

    def s52_crn_paired_contrasts(ctx)
      t0 = Time.now
      mc_grid = ctx.metrics[:mc_grid]
      n_reps = ctx.metrics[:mc_n_reps]
      pairs = [[0, 1], [0, 2], [0, 3], [1, 2], [1, 3], [2, 3]]
      scopes = (0...8).map { |cid| [format('CTX%d', cid), [cid]] } +
               [['POOLED_ALL8', (0..7).to_a],
                ['POOLED_D0_NORMAL', [0, 2, 4, 6]],
                ['POOLED_D6_EAST_BLOCKED', [1, 3, 5, 7]]]

      rows = []
      contrast_lookup = {}
      scopes.each do |sname, cids|
        pairs.each do |pa, pb|
          st = paired_stats_for(cids, pa, pb, mc_grid, n_reps)
          pname = "#{City::GREEN_POLICIES[pb][:code]}_minus_#{City::GREEN_POLICIES[pa][:code]}"
          contrast_lookup[[sname, pname]] = st
          rows << [sname, pname, st[:n], st[:mean], st[:sd], st[:se], st[:t], st[:lo], st[:hi],
                   st[:prob_b_lower], st[:j_mean], st[:j_t]]
        end
      end

      ctx.metrics[:crn_contrasts] = contrast_lookup
      ctx.metrics[:c16_active_vs_g0_min_abs_t] = %w[G1_minus_G0 G2_minus_G0 G3_minus_G0].map { |p| contrast_lookup[['POOLED_ALL8', p]][:t].abs }.min
      ctx.metrics[:c16_pooled_g2_vs_g1_t] = contrast_lookup[['POOLED_ALL8', 'G2_minus_G1']][:t]
      ctx.metrics[:c16_pooled_g3_vs_g1_t] = contrast_lookup[['POOLED_ALL8', 'G3_minus_G1']][:t]
      ctx.metrics[:c17_d6_g3_vs_g1_t] = contrast_lookup[['POOLED_D6_EAST_BLOCKED', 'G3_minus_G1']][:t]
      ctx.metrics[:c17_d6_g2_vs_g1_t] = contrast_lookup[['POOLED_D6_EAST_BLOCKED', 'G2_minus_G1']][:t]
      ctx.metrics[:c17_d6_g3_vs_g1_diff_m3] = contrast_lookup[['POOLED_D6_EAST_BLOCKED', 'G3_minus_G1']][:mean]

      ctx.write_csv('S52', 'out/s52_crn_paired_contrasts.csv',
                    %w[scope contrast reps mean_diff_m3 sd_diff_m3 se_diff_m3 t_stat
                       ci95_lo_m3 ci95_hi_m3 prob_b_lower_pond mean_diff_jain jain_t_stat], rows)
      ctx.record_stage('S52', 'crn_paired_contrasts', Time.now - t0, 1)
    end

    def s53_variance_decomposition(ctx)
      t0 = Time.now
      mc_rows = ctx.metrics[:mc_summary_rows]
      within_sds = mc_rows.map { |r| r[8] }
      mc_hws = mc_rows.map { |r| 1.96 * r[9] }
      fac_ponds = ctx.metrics[:factorial_results].map { |r| r[:csv_row][10] }
      fac_med, fac_iqr = Stats.median_iqr(fac_ponds)
      fac_sd = Stats.sd(fac_ponds)

      mean_within_sd = Stats.mean(within_sds)
      mean_ci_hw = Stats.mean(mc_hws)
      rows = [
        ['mc_sampling_ci95_halfwidth', mean_ci_hw, fac_iqr, mean_ci_hw / [fac_iqr, 1.0].max],
        ['mc_within_scenario_sd', mean_within_sd, fac_sd, mean_within_sd / [fac_sd, 1.0].max],
        ['cross_scenario_factorial_sd', fac_sd, fac_med, fac_sd / [fac_med, 1.0].max],
        ['cross_scenario_factorial_iqr', fac_iqr, fac_med, fac_iqr / [fac_med, 1.0].max]
      ]
      ctx.metrics[:var_decomp_rows] = rows
      ctx.write_csv('S53', 'out/s53_variance_decomposition.csv',
                    %w[component value_m3 reference_spread_m3 ratio_to_ref], rows, skip_vacuous: true)
      ctx.record_stage('S53', 'variance_decomposition', Time.now - t0, 1)
    end

    def s54_soil_infiltration_sweep(ctx)
      t0 = Time.now
      mults = [0.25, 0.50, 0.75, 1.0, 1.25, 1.50, 2.0]
      rows = []
      City::LAND_COVERS.each do |lc|
        [0, 1, 3].each do |gid|
          gp = City::GREEN_POLICIES[gid]
          mults.each do |im|
            res = Network.simulate(topology: Network::TOPOLOGIES[1], rain_mm_hr: Rain::PROFILES[4][:series],
                                   imp_frac: lc[:imp_frac], infil_mm_hr: lc[:infil_mm_hr],
                                   green_alloc: gp[:alloc], infil_mult: im)
            rows << [lc[:code], gp[:code], im, res[:infil_capture_m3], res[:runoff_net_m3],
                     res[:peak_ponding_m3], res[:max_depth_mm]]
          end
        end
      end
      ctx.metrics[:soil_sweep_rows] = rows
      ctx.write_csv('S54', 'out/s54_soil_sensitivity.csv',
                    %w[cover_id policy_id infil_mult infil_capture_m3 runoff_net_m3 peak_ponding_m3 max_depth_mm], rows)
      ctx.record_stage('S54', 'soil_infiltration_sweep', Time.now - t0, 1)
    end

    def s55_rain_intensity_sweep(ctx)
      t0 = Time.now
      mults = [0.25, 0.50, 0.75, 1.0, 1.25, 1.50, 2.0, 2.50]
      rows = []
      Network::TOPOLOGIES.each do |tp|
        [0, 3].each do |gid|
          gp = City::GREEN_POLICIES[gid]
          mults.each do |rm|
            res = Network.simulate(topology: tp, rain_mm_hr: Rain::PROFILES[4][:series],
                                   imp_frac: 0.75, infil_mm_hr: 14.0, green_alloc: gp[:alloc], rain_mult: rm)
            rows << [tp[:code], gp[:code], rm, res[:rain_m3], res[:peak_ponding_m3], res[:max_depth_mm], res[:zone_hours]]
          end
        end
      end
      ctx.metrics[:rain_sweep_rows] = rows
      ctx.write_csv('S55', 'out/s55_rain_sensitivity.csv',
                    %w[topo_id policy_id rain_mult rain_m3 peak_ponding_m3 max_depth_mm zone_hours], rows)
      ctx.record_stage('S55', 'rain_intensity_sweep', Time.now - t0, 1)
    end

    def s56_ensemble_convergence(ctx)
      t0 = Time.now
      mc_grid = ctx.metrics[:mc_grid]
      max_n = ctx.metrics[:mc_n_reps]
      prefixes = [16, 32, 64, 128, 256].select { |k| k <= max_n }
      prefixes = [max_n] if prefixes.empty?

      rows = []
      [0, 1, 4, 5].each do |cid|
        [0, 3].each do |pi|
          ponds_all = mc_grid[cid][pi].map { |v| v[0] }
          sd_full = Stats.sd(ponds_all)
          prefixes.each do |n|
            sub = ponds_all.first(n)
            ci = Stats.ci95(sub)
            rows << [format('CTX%d_%s', cid, City::GREEN_POLICIES[SENTINEL_POLICIES[pi]][:code]), n,
                     ci[:mean], ci[:se], ci[:half_width], sd_full / Math.sqrt(n)]
          end
        end
      end
      ctx.metrics[:convergence_rows] = rows
      ctx.write_csv('S56', 'out/s56_mc_convergence.csv',
                    %w[series reps running_mean_m3 empirical_se_m3 ci95_hw_m3 theory_se_m3], rows)
      ctx.record_stage('S56', 'ensemble_convergence', Time.now - t0, 1)
    end
  end
end
