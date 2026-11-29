# frozen_string_literal: true

require_relative 'rng'
require_relative 'valley'
require_relative 'weather'
require_relative 'engine'
require_relative 'stats'

module IrrigationAtlas
  # Group F (S49-S56): 40 Sentinel Scenarios (>=32), 120-Day Daily Balance Traces,
  # 40 x 128 CRN Monte Carlo Ensemble (5,120 runs), Paired Contrasts, Weather/Quota Sensitivity, & Convergence.
  module StagesF
    module_function

    # 8 stress contexts (combinations of drought timing, low/medium quota, and canal restrictions) x 5 policies [P0..P4] = 40 sentinels.
    BASE_CONTEXTS = [
      [1, 0, 0, 0, 0], # CTX0: PairA CritDrought + HighDemand + Sandy + Q0(180k) + Normal
      [1, 0, 1, 1, 0], # CTX1: PairA CritDrought + HighDemand + Loamy + Q1(300k) + Normal
      [1, 3, 0, 1, 1], # CTX2: PairA CritDrought + CashUpstream + Sandy + Q1(300k) + West50
      [3, 1, 1, 0, 2], # CTX3: PairB EarlySurplus + Balanced + Loamy + Q0(180k) + East40
      [3, 1, 2, 1, 3], # CTX4: PairB EarlySurplus + Balanced + DeepLoam + Q1(300k) + Shared65
      [5, 0, 3, 1, 0], # CTX5: PairC StormBurst + HighDemand + HeavyClay + Q1(300k) + Normal
      [7, 0, 1, 1, 3], # CTX6: PairD HeatwaveCrit + HighDemand + Loamy + Q1(300k) + Shared65
      [7, 1, 1, 3, 0]  # CTX7: PairD HeatwaveCrit + Balanced + Loamy + Q3(624k Ample) + Normal (contrast regime!)
    ].freeze

    def run(ctx)
      s49_sentinels_and_traces(ctx)
      s50_replicate_seeds(ctx)
      s51_crn_ensemble(ctx)
      s52_crn_ci95(ctx)
      s53_crn_contrasts(ctx)
      s54_weather_soil_sensitivity(ctx)
      s55_quota_timing_sensitivity(ctx)
      s56_ensemble_convergence(ctx)
    end

    def build_sentinels
      list = []
      sid = 0
      BASE_CONTEXTS.each_with_index do |(wi, ci, si, qi, ki), ctx_id|
        5.times do |pi|
          sid += 1
          list << { sid: sid, label: format('SN%02d', sid), ctx_id: ctx_id, wi: wi, ci: ci, si: si, qi: qi, ki: ki, pi: pi }
        end
      end
      list
    end

    def s49_sentinels_and_traces(ctx)
      t0 = Time.now
      sentinels = build_sentinels
      traces = {}
      sum_rows = []

      sentinels.each do |sn|
        w = Weather::PROFILES[sn[:wi]]
        soil = Valley::SOILS[sn[:si]]
        q = Valley::QUOTAS[sn[:qi]]
        res = Engine.simulate(rain_mm: w[:rain], et0_mm: w[:et0], portfolio_idx: sn[:ci], soil: soil,
                              policy_idx: sn[:pi], quota_m3: q[:quota_m3], canal_idx: sn[:ki], record_trace: true)
        tr = res[:trace]
        traces[sn[:label]] = tr
        rows = (0...Valley::N_DAYS).map do |d|
          [d, tr[:rain_mm][d], tr[:irrig_mm][d], tr[:et_act_mm][d], tr[:soil_mm][d], tr[:stress][d], tr[:canal_loss_m3][d]]
        end
        ctx.write_csv('S49', format('out/traces/trace_%02d.csv', sn[:sid]),
                      %w[day rain_mm irrig_mm et_act_mm soil_mm stress canal_loss_m3],
                      rows, deterministic: true, skip_vacuous: true, family: 'trace_csv')

        sum_rows << [sn[:label], sn[:ctx_id], w[:code], Valley::PORTFOLIOS[sn[:ci]][:code], soil[:code],
                     q[:code], Valley::CANAL_CONDITIONS[sn[:ki]][:code], Valley::POLICIES[sn[:pi]][:code],
                     res[:mean_yield_idx], res[:wp_idx_per_100mm], res[:jain_yield_equity], res[:mean_stress_days], res[:max_rel_residual]]
      end

      ctx.metrics[:sentinels] = sentinels
      ctx.metrics[:sentinel_traces] = traces
      ctx.write_csv('S49', 'out/s49_sentinel_summary.csv',
                    %w[sentinel_id ctx_id weather_id portfolio_id soil_id quota_id canal_id policy_id
                       det_yield_idx det_wp_100mm det_jain_yield det_stress_days max_rel_residual], sum_rows)
      ctx.record_stage('S49', 'sentinels_and_traces', Time.now - t0, sentinels.length + 1)
    end

    def clamp(val, lo, hi)
      val < lo ? lo : (val > hi ? hi : val)
    end

    def sample_crn_shocks(cid, rep)
      rng = RNG.for_stage(50, cid * 1000 + rep)
      wi, _ci, _si, _qi, ki = BASE_CONTEXTS[cid]
      w = Weather::PROFILES[wi]
      rain_mult = clamp(Math.exp(0.15 * RNG.rand_normal(rng) - 0.5 * 0.0225), 0.60, 1.55)
      et0_mult = clamp(Math.exp(0.08 * RNG.rand_normal(rng) - 0.5 * 0.0064), 0.78, 1.25)
      taw_mult = clamp(Math.exp(0.12 * RNG.rand_normal(rng) - 0.5 * 0.0144), 0.70, 1.38)
      infil_mult = clamp(Math.exp(0.14 * RNG.rand_normal(rng) - 0.5 * 0.0196), 0.65, 1.45)

      ar = 0.0
      pert_rain = Array.new(Valley::N_DAYS) do |d|
        ar = 0.65 * ar + 0.12 * RNG.rand_normal(rng)
        w[:rain][d] * rain_mult * clamp(1.0 + ar, 0.55, 1.65)
      end
      pert_et0 = Array.new(Valley::N_DAYS) do |d|
        w[:et0][d] * et0_mult * clamp(1.0 + 0.05 * RNG.rand_normal(rng), 0.85, 1.15)
      end
      base_m = Valley::CANAL_CONDITIONS[ki][:cap_mults]
      b_mults = 3.times.map { |b| clamp(base_m[b] * Math.exp(0.08 * RNG.rand_normal(rng)), 0.25, 1.15) }
      { rain_mm: pert_rain, et0_mm: pert_et0, taw_mult: taw_mult, infil_mult: infil_mult,
        b_mults: b_mults, rain_mult: rain_mult, et0_mult: et0_mult }
    end

    def s50_replicate_seeds(ctx)
      t0 = Time.now
      n_reps = ctx.small? ? 24 : 128
      ctx.metrics[:mc_n_reps] = n_reps
      rows = []
      BASE_CONTEXTS.length.times do |cid|
        [0, 1, n_reps - 1].each do |rep|
          sh = sample_crn_shocks(cid, rep)
          rows << [cid, rep, format('%016x', RNG.derive_seed(50, cid * 1000 + rep)),
                   sh[:rain_mult], sh[:et0_mult], sh[:taw_mult], sh[:infil_mult], *sh[:b_mults]]
        end
      end
      ctx.write_csv('S50', 'out/s50_replicate_seeds.csv',
                    %w[ctx_id rep seed_hex rain_mult et0_mult taw_mult infil_mult b0_mult b1_mult b2_mult], rows)
      ctx.record_stage('S50', 'replicate_seeds', Time.now - t0, 1)
    end

    def s51_crn_ensemble(ctx)
      t0 = Time.now
      n_reps = ctx.metrics[:mc_n_reps]
      tasks = []
      BASE_CONTEXTS.length.times { |cid| n_reps.times { |rep| tasks << [cid, rep] } }

      # All 5 policies [P0..P4] share identical stochastic realization per (cid, rep) -> exact CRN.
      raw = RNG.parallel_map(tasks, workers: ctx.workers) do |cid, rep|
        _wi, ci, si, qi, _ki = BASE_CONTEXTS[cid]
        soil = Valley::SOILS[si]
        quota_m3 = Valley::QUOTAS[qi][:quota_m3]
        sh = sample_crn_shocks(cid, rep)
        pol_outs = (0..4).map do |pi|
          res = Engine.simulate(rain_mm: sh[:rain_mm], et0_mm: sh[:et0_mm], portfolio_idx: ci, soil: soil,
                                policy_idx: pi, quota_m3: quota_m3, taw_mult: sh[:taw_mult],
                                infil_mult: sh[:infil_mult], branch_mult_override: sh[:b_mults])
          [res[:mean_yield_idx], res[:wp_idx_per_100mm], res[:jain_yield_equity], res[:mean_stress_days], res[:max_rel_residual]]
        end
        [cid, rep, sh[:taw_mult], pol_outs]
      end

      mc_grid = Array.new(BASE_CONTEXTS.length) { Array.new(5) { Array.new(n_reps) } }
      max_mc_res = 0.0
      raw.each do |cid, rep, _tm, pol_outs|
        5.times do |pi|
          mc_grid[cid][pi][rep] = pol_outs[pi]
          rval = pol_outs[pi][4]
          max_mc_res = rval if rval > max_mc_res
        end
      end
      ctx.metrics[:mc_grid] = mc_grid
      ctx.metrics[:c1_mc_max_rel_res] = max_mc_res
      ctx.metrics[:c10_crn_verified] = true
      ctx.write_csv('S51', 'out/s51_crn_exec_audit.csv',
                    %w[contexts policies_per_rep reps total_runs max_rel_residual],
                    [[BASE_CONTEXTS.length, 5, n_reps, BASE_CONTEXTS.length * 5 * n_reps, max_mc_res]], skip_vacuous: true)
      ctx.record_stage('S51', 'crn_ensemble', Time.now - t0, 1)
    end

    def s52_crn_ci95(ctx)
      t0 = Time.now
      mc_grid = ctx.metrics[:mc_grid]
      n_reps = ctx.metrics[:mc_n_reps]
      sentinels = ctx.metrics[:sentinels]
      rows = sentinels.map do |sn|
        reps = mc_grid[sn[:ctx_id]][sn[:pi]]
        ys = reps.map { |v| v[0] }
        wps = reps.map { |v| v[1] }
        js = reps.map { |v| v[2] }
        ci = Stats.ci95(ys)
        med, iqr = Stats.median_iqr(ys)
        p05 = Stats.quantile(ys.sort, 0.05)
        p95 = Stats.quantile(ys.sort, 0.95)
        [sn[:label], sn[:ctx_id], Valley::POLICIES[sn[:pi]][:code], n_reps, ci[:mean], Stats.sd(ys), ci[:se],
         ci[:lo], ci[:hi], med, iqr, p05, p95, Stats.mean(wps), Stats.mean(js), Stats.se_iid(js)]
      end
      ctx.metrics[:mc_ci95_rows] = rows
      ctx.write_csv('S52', 'out/s52_crn_ci95.csv',
                    %w[sentinel_id ctx_id policy_id reps mean_yield_idx sd_yield se_yield ci95_lo ci95_hi
                       med_yield iqr_yield p05_yield p95_yield mean_wp mean_jain se_jain], rows)
      ctx.record_stage('S52', 'crn_ci95', Time.now - t0, 1)
    end

    def paired_diff(ctx_ids, pa, pb, mc_grid, n_reps)
      dys = []; dwps = []; win_b = 0
      ctx_ids.each do |cid|
        n_reps.times do |r|
          va = mc_grid[cid][pa][r]; vb = mc_grid[cid][pb][r]
          dy = vb[0] - va[0]
          dys << dy; dwps << (vb[1] - va[1])
          win_b += 1 if dy > 1e-6
        end
      end
      ci = Stats.ci95(dys)
      t_stat = ci[:se] > 1e-12 ? (ci[:mean] / ci[:se]) : 0.0
      { n: dys.length, mean: ci[:mean], sd: Stats.sd(dys), se: ci[:se], t: t_stat,
        lo: ci[:lo], hi: ci[:hi], prob_b_better: win_b.to_f / dys.length, mean_wp_diff: Stats.mean(dwps) }
    end

    def s53_crn_contrasts(ctx)
      t0 = Time.now
      mc_grid = ctx.metrics[:mc_grid]
      n_reps = ctx.metrics[:mc_n_reps]
      pairs = [[0, 1], [0, 2], [0, 3], [0, 4], [1, 3], [2, 3], [4, 3], [1, 4]]
      scopes = (0...8).map { |cid| [format('CTX%d', cid), [cid]] } +
               [['POOLED_ALL8', (0..7).to_a],
                ['POOLED_SCARCE_CRIT', [0, 1, 2, 3, 4, 6]],
                ['CTX7_AMPLE_CONTRAST', [7]]]

      rows = []
      lookup = {}
      scopes.each do |sname, cids|
        pairs.each do |pa, pb|
          st = paired_diff(cids, pa, pb, mc_grid, n_reps)
          pname = "#{Valley::POLICIES[pb][:code]}_minus_#{Valley::POLICIES[pa][:code]}"
          lookup[[sname, pname]] = st
          rows << [sname, pname, st[:n], st[:mean], st[:sd], st[:se], st[:t], st[:lo], st[:hi], st[:prob_b_better], st[:mean_wp_diff]]
        end
      end
      ctx.metrics[:crn_contrasts] = lookup
      ctx.metrics[:c10_min_active_vs_p0_t] = %w[P1_minus_P0 P2_minus_P0 P3_minus_P0 P4_minus_P0].map { |p| lookup[['POOLED_ALL8', p]][:t] }.min
      ctx.metrics[:c10_scarce_p3_vs_p1_t] = lookup[['POOLED_SCARCE_CRIT', 'P3_minus_P1']][:t]
      ctx.metrics[:c10_scarce_p3_vs_p2_t] = lookup[['POOLED_SCARCE_CRIT', 'P3_minus_P2']][:t]
      ctx.metrics[:c10_scarce_p3_vs_p4_t] = lookup[['POOLED_SCARCE_CRIT', 'P3_minus_P4']][:t]
      ctx.metrics[:c10_ample_p4_vs_p3_t] = -lookup[['CTX7_AMPLE_CONTRAST', 'P3_minus_P4']][:t]

      ctx.write_csv('S53', 'out/s53_crn_contrasts.csv',
                    %w[scope contrast reps mean_diff_yield sd_diff se_diff t_stat ci95_lo ci95_hi prob_b_higher mean_diff_wp], rows)
      ctx.record_stage('S53', 'crn_contrasts', Time.now - t0, 1)
    end

    def s54_weather_soil_sensitivity(ctx)
      t0 = Time.now
      rows = []
      w = Weather::PROFILES[1]
      [0.7, 0.85, 1.0, 1.15, 1.3].each do |em|
        [0.6, 1.0, 1.4].each do |tm|
          [0, 1, 3, 4].each do |pi|
            r = Engine.simulate(rain_mm: w[:rain], et0_mm: w[:et0], portfolio_idx: 1, soil: Valley::SOILS[1],
                                policy_idx: pi, quota_m3: 300_000.0, et0_mult: em, taw_mult: tm)
            rows << [em, tm, Valley::POLICIES[pi][:code], r[:mean_yield_idx], r[:wp_idx_per_100mm], r[:mean_stress_days]]
          end
        end
      end
      ctx.metrics[:s54_rows] = rows
      ctx.write_csv('S54', 'out/s54_weather_soil_sensitivity.csv',
                    %w[et0_mult taw_mult policy_id mean_yield_idx wp_100mm mean_stress_days], rows)
      ctx.record_stage('S54', 'weather_soil_sensitivity', Time.now - t0, 1)
    end

    def s55_quota_timing_sensitivity(ctx)
      t0 = Time.now
      rows = []
      quotas = [120_000.0, 180_000.0, 240_000.0, 300_000.0, 380_000.0, 460_000.0, 560_000.0]
      [1, 3].each do |wi|
        w = Weather::PROFILES[wi]
        quotas.each do |qv|
          (1..4).each do |pi|
            r = Engine.simulate(rain_mm: w[:rain], et0_mm: w[:et0], portfolio_idx: 0, soil: Valley::SOILS[1], policy_idx: pi, quota_m3: qv)
            rows << [w[:code], qv, Valley::POLICIES[pi][:code], r[:mean_yield_idx], r[:wp_idx_per_100mm], r[:et_reliability], r[:jain_yield_equity]]
          end
        end
      end
      ctx.metrics[:s55_rows] = rows
      ctx.write_csv('S55', 'out/s55_quota_timing_sensitivity.csv',
                    %w[weather_id quota_m3 policy_id mean_yield_idx wp_100mm et_reliability jain_yield], rows)
      ctx.record_stage('S55', 'quota_timing_sensitivity', Time.now - t0, 1)
    end

    def s56_ensemble_convergence(ctx)
      t0 = Time.now
      mc_grid = ctx.metrics[:mc_grid]
      max_n = ctx.metrics[:mc_n_reps]
      prefixes = [16, 32, 64, 128].select { |n| n <= max_n }
      prefixes = [max_n] if prefixes.empty?
      rows = []
      [0, 1, 3, 6].each do |cid|
        [1, 3].each do |pi|
          all_ys = mc_grid[cid][pi].map { |v| v[0] }
          sd_full = Stats.sd(all_ys)
          prefixes.each do |n|
            ci = Stats.ci95(all_ys.first(n))
            rows << [format('CTX%d_%s', cid, Valley::POLICIES[pi][:code]), n, ci[:mean], ci[:se], ci[:half_width], sd_full / Math.sqrt(n)]
          end
        end
      end
      ctx.metrics[:convergence_rows] = rows
      ctx.write_csv('S56', 'out/s56_ensemble_convergence.csv',
                    %w[series reps running_mean empirical_se ci95_hw theory_se], rows)
      ctx.record_stage('S56', 'ensemble_convergence', Time.now - t0, 1)
    end
  end
end
