# frozen_string_literal: true

require_relative 'rng'
require_relative 'valley'
require_relative 'weather'
require_relative 'engine'
require_relative 'stats'

module IrrigationAtlas
  # Group E (S39-S48): Policies, Equal Seasonal Budget Audit, 10,240-Scenario Parallel Execution,
  # Per-Scenario CSVs, Regime Rankings, Water Productivity, Equity, and Critical-Phase Timing Contrast.
  module StagesE
    module_function

    SCENARIO_HEADERS = %w[
      scenario_id weather_id portfolio_id soil_id canal_id policy_id quota_id
      rain_eff_m3 withdrawal_m3 canal_loss_m3 irrig_deliv_m3 et_act_m3
      mean_yield_idx wp_idx_100mm jain_yield max_rel_residual
    ].freeze

    FULL_IDX_HEADERS = (SCENARIO_HEADERS + %w[surf_runoff_m3 deep_perc_m3 et_reliability mean_stress_days max_branch_util gini_yield]).freeze

    def run(ctx)
      s39_policy_definitions(ctx)
      s40_budget_parity(ctx)
      s41_generate_jobs(ctx)
      s42_factorial_parallel_run(ctx)
      s43_write_scenario_csvs(ctx)
      s44_regime_aggregates(ctx)
      s45_policy_ranking(ctx)
      s46_water_productivity(ctx)
      s47_spatial_equity(ctx)
      s48_critical_phase_timing(ctx)
    end

    def s39_policy_definitions(ctx)
      t0 = Time.now
      w = Weather::PROFILES[1]
      rows = Valley::POLICIES.map do |p|
        r = Engine.simulate(rain_mm: w[:rain], et0_mm: w[:et0], portfolio_idx: 1, soil: Valley::SOILS[1],
                            policy_idx: p[:idx], quota_m3: Valley::QUOTAS[1][:quota_m3])
        [p[:code], p[:name], p[:idx].zero? ? 0.0 : Valley::QUOTAS[1][:quota_m3],
         r[:withdrawal_m3], r[:irrig_deliv_m3], r[:mean_yield_idx], r[:wp_idx_per_100mm], r[:jain_yield_equity]]
      end
      ctx.write_csv('S39', 'out/s39_policies.csv',
                    %w[policy_id name budget_m3 withdrawal_m3 irrig_deliv_m3 yield_idx wp_idx_100mm jain_yield], rows)
      ctx.record_stage('S39', 'policy_definitions', Time.now - t0, 1)
    end

    def s40_budget_parity(ctx)
      t0 = Time.now
      rows = []
      max_excess = 0.0
      Valley::QUOTAS.each do |q|
        Valley::POLICIES.each do |p|
          r = Engine.simulate(rain_mm: Weather::PROFILES[1][:rain], et0_mm: Weather::PROFILES[1][:et0],
                              portfolio_idx: 0, soil: Valley::SOILS[0], policy_idx: p[:idx], quota_m3: q[:quota_m3])
          budget = p[:idx].zero? ? 0.0 : q[:quota_m3]
          ex = [r[:withdrawal_m3] - budget, 0.0].max
          max_excess = ex if ex > max_excess
          rows << [q[:code], p[:code], budget, r[:withdrawal_m3], ex, r[:quota_used_frac], ex <= 1e-9 ? 1 : 0]
        end
      end
      ctx.metrics[:c8_max_budget_excess_m3] = max_excess
      ctx.write_csv('S40', 'out/s40_budget_parity.csv',
                    %w[quota_id policy_id budget_m3 withdrawal_m3 excess_m3 quota_used_frac within_budget_ok],
                    rows, skip_vacuous: true)
      ctx.record_stage('S40', 'budget_parity', Time.now - t0, 1)
    end

    def s41_generate_jobs(ctx)
      t0 = Time.now
      w_ids = ctx.small? ? [0, 1, 2, 3] : (0..7).to_a
      c_ids = ctx.small? ? [0, 2] : (0..3).to_a
      s_ids = ctx.small? ? [0, 2] : (0..3).to_a
      q_ids = ctx.small? ? [0, 3] : (0..3).to_a
      k_ids = ctx.small? ? [0, 3] : (0..3).to_a
      p_ids = (0..4).to_a

      jobs = []
      sc_num = 0
      w_ids.each do |wi|
        c_ids.each do |ci|
          s_ids.each do |si|
            q_ids.each do |qi|
              k_ids.each do |ki|
                p_ids.each do |pi|
                  sc_num += 1
                  jobs << [sc_num, wi, ci, si, qi, ki, pi]
                end
              end
            end
          end
        end
      end
      ctx.metrics[:factorial_jobs] = jobs
      ctx.write_csv('S41', 'out/s41_factorial_design.csv',
                    %w[factor full_levels active_levels description],
                    [
                      ['weather_profiles', 8, w_ids.length, 'W0..W7_4_equal_total_pairs'],
                      ['crop_portfolios', 4, c_ids.length, 'C0..C3_12_fields_on_3_branches'],
                      ['soil_classes', 4, s_ids.length, 'S0..S3_taw_infil_classes'],
                      ['reservoir_quotas', 4, q_ids.length, 'Q0..Q3_180k_to_624k_m3'],
                      ['canal_conditions', 4, k_ids.length, 'K0..K3_branch_disruptions'],
                      ['irrigation_policies', 5, p_ids.length, 'P0_rainfed_plus_P1..P4_equal_budget'],
                      ['total_scenarios', 10_240, jobs.length, ctx.small? ? 'small_subset' : 'full_10240_grid']
                    ], skip_vacuous: true)
      ctx.record_stage('S41', 'generate_jobs', Time.now - t0, 1)
    end

    def s42_factorial_parallel_run(ctx)
      t0 = Time.now
      jobs = ctx.metrics[:factorial_jobs]
      # Group jobs by 5-policy context where possible and return compact arrays to minimize Marshal IPC overhead
      raw_results = RNG.parallel_map(jobs, workers: ctx.workers) do |job|
        sc_num, wi, ci, si, qi, ki, pi = job
        w = Weather::PROFILES[wi]
        pf = Valley::PORTFOLIOS[ci]
        soil = Valley::SOILS[si]
        q = Valley::QUOTAS[qi]
        kc = Valley::CANAL_CONDITIONS[ki]
        pol = Valley::POLICIES[pi]
        res = Engine.simulate_fast12(w[:rain], w[:et0], ci, soil, pi, q[:quota_m3], ki, 1.0, 1.0, 1.0, 1.0, nil)
        [
          sc_num, wi, ci, si, qi, ki, pi,
          [
            format('sc_%05d', sc_num), w[:code], pf[:code], soil[:code], kc[:code], pol[:code], q[:code],
            res[:rain_eff_m3], res[:withdrawal_m3], res[:canal_loss_m3], res[:irrig_deliv_m3], res[:et_act_m3],
            res[:mean_yield_idx], res[:wp_idx_per_100mm], res[:jain_yield_equity], res[:max_rel_residual]
          ],
          [res[:surf_runoff_m3], res[:deep_perc_m3], res[:et_reliability], res[:mean_stress_days], res[:max_branch_util], res[:gini_yield]],
          res[:field_yields],
          res[:field_deliv_mm],
          res[:quota_used_frac]
        ]
      end
      results = raw_results.map do |sc_num, wi, ci, si, qi, ki, pi, csv_row, extra, fy, fdm, quf|
        {
          sc_num: sc_num, wi: wi, ci: ci, si: si, qi: qi, ki: ki, pi: pi,
          csv_row: csv_row, extra: extra, field_yields: fy, field_deliv_mm: fdm, quota_used_frac: quf
        }
      end

      ctx.metrics[:factorial_results] = results
      ctx.metrics[:c1_fac_max_rel_res] = results.map { |r| r[:csv_row][15] }.max
      ctx.metrics[:c4_fac_max_branch_util] = results.map { |r| r[:extra][4] }.max
      ys = results.map { |r| r[:csv_row][12] }
      ctx.metrics[:c5_fac_min_y] = ys.min
      ctx.metrics[:c5_fac_max_y] = ys.max

      el = Time.now - t0
      ctx.write_csv('S42', 'out/s42_parallel_exec.csv',
                    %w[workers scenarios_count elapsed_sec throughput_runs_per_s max_rel_residual max_branch_util],
                    [[ctx.workers, results.length, el, results.length / [el, 1e-6].max,
                      ctx.metrics[:c1_fac_max_rel_res], ctx.metrics[:c4_fac_max_branch_util]]],
                    deterministic: false, skip_vacuous: true)
      ctx.record_stage('S42', 'factorial_parallel_run', el, 1)
    end

    def s43_write_scenario_csvs(ctx)
      t0 = Time.now
      results = ctx.metrics[:factorial_results]
      ctx.write_scenario_batch('S43', results, SCENARIO_HEADERS, workers: ctx.workers)
      ctx.write_csv('S43', 'out/s43_scenarios_manifest.csv',
                    %w[first_file last_file scenarios_written],
                    [[format('out/scenarios/sc_%05d.csv', results.first[:sc_num]),
                      format('out/scenarios/sc_%05d.csv', results.last[:sc_num]),
                      results.length]], skip_vacuous: true)
      ctx.record_stage('S43', 'write_scenario_csvs', Time.now - t0, results.length + 1)
    end

    def aggregate_row(gtype, gval, sub)
      ys = sub.map { |r| r[:csv_row][12] }
      med_y, iqr_y = Stats.median_iqr(ys)
      wps = sub.map { |r| r[:csv_row][13] }
      js = sub.map { |r| r[:csv_row][14] }
      rels = sub.map { |r| r[:extra][2] }
      sds = sub.map { |r| r[:extra][3] }
      wd = sub.map { |r| r[:csv_row][8] }
      [gtype, gval, sub.length, Stats.mean(ys), med_y, iqr_y, Stats.mean(wps),
       Stats.mean(js), Stats.mean(rels), Stats.mean(sds), Stats.mean(wd)]
    end

    def s44_regime_aggregates(ctx)
      t0 = Time.now
      results = ctx.metrics[:factorial_results]
      full_rows = results.map { |r| r[:csv_row] + r[:extra] }
      ctx.write_csv('S44', 'out/large_s44_all_10240.csv', FULL_IDX_HEADERS, full_rows,
                    deterministic: false, skip_vacuous: false, family: 'large_master_csv')

      rows = [aggregate_row('overall', 'ALL', results)]
      [
        ['weather', :wi, ->(k) { Weather::PROFILES[k][:code] }],
        ['portfolio', :ci, ->(k) { Valley::PORTFOLIOS[k][:code] }],
        ['soil', :si, ->(k) { Valley::SOILS[k][:code] }],
        ['quota', :qi, ->(k) { Valley::QUOTAS[k][:code] }],
        ['canal', :ki, ->(k) { Valley::CANAL_CONDITIONS[k][:code] }],
        ['policy', :pi, ->(k) { Valley::POLICIES[k][:code] }]
      ].each do |gtype, key, namer|
        results.group_by { |r| r[key] }.sort_by(&:first).each do |k, sub|
          rows << aggregate_row(gtype, namer.call(k), sub)
        end
      end
      ctx.write_csv('S44', 'out/s44_regime_aggregates.csv',
                    %w[group_type group_value n_scenarios mean_yield_idx median_yield_idx iqr_yield_idx
                       mean_wp_100mm mean_jain_yield mean_et_rel mean_stress_days mean_withdrawal_m3], rows)
      ctx.record_stage('S44', 'regime_aggregates', Time.now - t0, 2)
    end

    def s45_policy_ranking(ctx)
      t0 = Time.now
      results = ctx.metrics[:factorial_results]
      regimes = [
        ['ALL', ->(_r) { true }],
        ['LOW_QUOTA_Q0_Q1', ->(r) { r[:qi] <= 1 }],
        ['AMPLE_QUOTA_Q2_Q3', ->(r) { r[:qi] >= 2 }],
        ['CRIT_DROUGHT_W1_W3_W7', ->(r) { [1, 3, 7].include?(r[:wi]) }],
        ['CANAL_DISRUPTED_K1_K3', ->(r) { r[:ki] >= 1 }],
        ['TIGHT_CRIT_DROUGHT', ->(r) { r[:qi] <= 1 && [1, 3, 7].include?(r[:wi]) }]
      ]

      rows = []
      reg_summary = {}
      regimes.each do |rname, pred|
        sub = results.select(&pred)
        next if sub.empty?

        blocks = sub.group_by { |r| [r[:wi], r[:ci], r[:si], r[:qi], r[:ki]] }.values
        win_cnt = Hash.new(0)
        blocks.each do |blk|
          act = blk.select { |r| r[:pi].positive? }
          best_y = act.map { |r| r[:csv_row][12] }.max
          act.each { |r| win_cnt[r[:pi]] += 1 if (r[:csv_row][12] - best_y).abs <= 1e-6 }
        end

        p0_mean = Stats.mean(sub.select { |r| r[:pi].zero? }.map { |r| r[:csv_row][12] })
        reg_summary[rname] = {}
        (0..4).each do |pi|
          ps = sub.select { |r| r[:pi] == pi }
          next if ps.empty?

          ys = ps.map { |r| r[:csv_row][12] }
          my = Stats.mean(ys); med_y, iqr_y = Stats.median_iqr(ys)
          mw = Stats.mean(ps.map { |r| r[:csv_row][13] })
          mj = Stats.mean(ps.map { |r| r[:csv_row][14] })
          mrel = Stats.mean(ps.map { |r| r[:extra][2] })
          msd = Stats.mean(ps.map { |r| r[:extra][3] })
          gain_pct = p0_mean.positive? ? 100.0 * (my - p0_mean) / p0_mean : 0.0
          wrate = pi.zero? || blocks.empty? ? 0.0 : win_cnt[pi].to_f / blocks.length
          reg_summary[rname][pi] = { mean_y: my, wp: mw, jain: mj, win_rate: wrate, gain_pct: gain_pct }
          rows << [rname, Valley::POLICIES[pi][:code], ps.length, my, med_y, iqr_y, mw, mj, mrel, msd, gain_pct, wrate]
        end
      end

      ctx.metrics[:regime_policy_summary] = reg_summary
      ctx.write_csv('S45', 'out/s45_policy_ranking.csv',
                    %w[regime policy_id scenario_count mean_yield_idx median_yield_idx iqr_yield_idx
                       mean_wp_100mm mean_jain_yield mean_et_rel mean_stress_days pct_gain_vs_p0 win_rate], rows)
      ctx.record_stage('S45', 'policy_ranking', Time.now - t0, 1)
    end

    def s46_water_productivity(ctx)
      t0 = Time.now
      results = ctx.metrics[:factorial_results]
      rows = []
      Valley::QUOTAS.each do |q|
        sub_q = results.select { |r| r[:qi] == q[:idx] }
        Valley::POLICIES.each do |p|
          sub = sub_q.select { |r| r[:pi] == p[:idx] }
          next if sub.empty?

          rows << [q[:code], p[:code], sub.length, Stats.mean(sub.map { |r| r[:csv_row][8] }),
                   Stats.mean(sub.map { |r| r[:csv_row][10] }), Stats.mean(sub.map { |r| r[:extra][1] }),
                   Stats.mean(sub.map { |r| r[:csv_row][12] }), Stats.mean(sub.map { |r| r[:csv_row][13] })]
        end
      end
      ctx.write_csv('S46', 'out/s46_water_productivity.csv',
                    %w[quota_id policy_id n_scenarios mean_withdrawal_m3 mean_deliv_m3 mean_deep_perc_m3 mean_yield_idx mean_wp_100mm], rows)
      ctx.record_stage('S46', 'water_productivity', Time.now - t0, 1)
    end

    def s47_spatial_equity(ctx)
      t0 = Time.now
      results = ctx.metrics[:factorial_results]
      rows = []
      results.group_by { |r| [r[:ki], r[:pi]] }.sort_by(&:first).each do |(ki, pi), sub|
        j_ys = sub.map { |r| r[:csv_row][14] }
        ginis = sub.map { |r| r[:extra][5] }
        j_allocs = sub.map { |r| Stats.jain_equity(r[:field_deliv_mm]) }
        rows << [Valley::CANAL_CONDITIONS[ki][:code], Valley::POLICIES[pi][:code], sub.length,
                 Stats.mean(j_ys), j_ys.min, ginis.max, Stats.mean(ginis), Stats.mean(j_allocs), Stats.mean(sub.map { |r| r[:csv_row][12] })]
      end
      j_all = results.map { |r| r[:csv_row][14] }
      ctx.metrics[:c9_fac_min_jain] = j_all.min; ctx.metrics[:c9_fac_max_jain] = j_all.max
      ctx.write_csv('S47', 'out/s47_spatial_equity.csv',
                    %w[canal_id policy_id n_scenarios mean_jain_yield min_jain max_gini mean_gini mean_jain_alloc mean_yield_idx], rows)
      ctx.record_stage('S47', 'spatial_equity', Time.now - t0, 1)
    end

    def s48_critical_phase_timing(ctx)
      t0 = Time.now
      results = ctx.metrics[:factorial_results]
      by_tup = {}
      results.each { |r| by_tup[[r[:wi], r[:ci], r[:si], r[:qi], r[:ki], r[:pi]]] = r }

      rows = []
      pair_labels = ['PairA_240_CritGap_vs_Bal', 'PairB_360_EarlySurplus_vs_Steady',
                     'PairC_480_StormBurst_vs_Freq', 'PairD_600_HeatCrit_vs_WetCool']
      max_pair_shape_dy = 0.0

      4.times do |pid|
        wa = 2 * pid; wb = 2 * pid + 1
        next unless by_tup.keys.any? { |k| k[0] == wa } && by_tup.keys.any? { |k| k[0] == wb }

        Valley::POLICIES.each do |pol|
          dys = []; dwps = []; b_worse = 0
          Valley::PORTFOLIOS.each do |pf|
            Valley::SOILS.each do |s|
              Valley::QUOTAS.each do |q|
                Valley::CANAL_CONDITIONS.each do |kc|
                  ra = by_tup[[wa, pf[:idx], s[:idx], q[:idx], kc[:idx], pol[:idx]]]
                  rb = by_tup[[wb, pf[:idx], s[:idx], q[:idx], kc[:idx], pol[:idx]]]
                  next unless ra && rb

                  dy = rb[:csv_row][12] - ra[:csv_row][12]
                  dys << dy
                  dwps << (rb[:csv_row][13] - ra[:csv_row][13])
                  b_worse += 1 if dy < -1e-6
                end
              end
            end
          end
          next if dys.empty?

          mdy = Stats.mean(dys)
          max_pair_shape_dy = mdy.abs if mdy.abs > max_pair_shape_dy
          rows << [pid, pair_labels[pid], pol[:code], dys.length, mdy, Stats.sd(dys), Stats.mean(dwps), b_worse.to_f / dys.length]
        end
      end
      ctx.metrics[:c4_max_pair_yield_shift] = max_pair_shape_dy
      ctx.metrics[:phase_timing_rows] = rows
      ctx.write_csv('S48', 'out/s48_phase_timing_analysis.csv',
                    %w[pair_id contrast policy_id matched_blocks mean_diff_yield_idx sd_diff_yield mean_diff_wp frac_b_lower_yield], rows)
      ctx.record_stage('S48', 'critical_phase_timing', Time.now - t0, 1)
    end
  end
end
