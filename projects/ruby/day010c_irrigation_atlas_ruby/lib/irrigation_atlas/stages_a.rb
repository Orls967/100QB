# frozen_string_literal: true

require_relative 'rng'
require_relative 'valley'
require_relative 'weather'
require_relative 'engine'
require_relative 'stats'

module IrrigationAtlas
  # Group A (S01-S08): Units Config, SplitMix64 Seeds, 12-Field/3-Branch Map, CSV Schemas,
  # Synthetic Params, 3 Hand-Solved Soil+Canal Balance Fixtures, Topology Audit, and Selftest Record.
  module StagesA
    module_function

    def run(ctx)
      s01_units_config(ctx); s02_seed_streams(ctx); s03_field_canal_map(ctx); s04_csv_schema_spec(ctx)
      s05_synthetic_params(ctx); s06_manual_fixtures(ctx); s07_canal_topology_audit(ctx); s08_selftest_record(ctx)
    end

    def s01_units_config(ctx)
      t0 = Time.now
      rows = [
        ['n_fields', Valley::N_FIELDS, 'fields'],
        ['n_branches', Valley::N_BRANCHES, 'branches'],
        ['season_days', Valley::N_DAYS, 'days'],
        ['field_area_m2', Valley::FIELD_AREA_M2, 'm2'],
        ['mm_to_m3_per_field', Valley::MM_TO_M3, 'm3/mm'],
        ['valley_area_m2', Valley::N_FIELDS * Valley::FIELD_AREA_M2, 'm2']
      ]
      ctx.write_csv('S01', 'out/s01_units_config.csv', %w[parameter value unit], rows, skip_vacuous: true)
      ctx.record_stage('S01', 'units_config', Time.now - t0, 1)
    end

    def s02_seed_streams(ctx)
      t0 = Time.now
      rows = (0...16).map do |tid|
        rng = RNG.for_stage(2, tid)
        draws = Array.new(200) { rng.rand }
        [tid, format('%016x', RNG.derive_seed(2, tid)), Stats.mean(draws), Stats.sd(draws)]
      end
      ctx.write_csv('S02', 'out/s02_seed_streams.csv', %w[task_id seed_hex sample_mean sample_sd], rows)
      ctx.record_stage('S02', 'seed_streams', Time.now - t0, 1)
    end

    def s03_field_canal_map(ctx)
      t0 = Time.now
      rows = (0...Valley::N_FIELDS).map do |fid|
        bi = Valley.field_branch(fid)
        br = Valley::BRANCHES[bi]
        [fid, bi, br[:code], br[:name], Valley::FIELD_AREA_M2, br[:cap_m3_day], br[:loss_frac]]
      end
      ctx.write_csv('S03', 'out/s03_field_canal_map.csv',
                    %w[field branch branch_id label area_m2 cap_m3_day loss_frac], rows, skip_vacuous: true)
      ctx.record_stage('S03', 'field_canal_map', Time.now - t0, 1)
    end

    def s04_csv_schema_spec(ctx)
      t0 = Time.now
      rows = [
        ['scenario_csv', 16, 'one_row_per_scenario_id_sc_00001_to_sc_10240'],
        ['sentinel_trace_csv', 7, '120_days_x_7_cols_daily_balance'],
        ['svg_figure', 1, 'rexml_validated_le_30720_bytes'],
        ['results_json', 1, 'pretty_json_criteria_hashes_flags']
      ]
      ctx.write_csv('S04', 'out/s04_csv_schema_spec.csv', %w[artifact cols convention], rows, skip_vacuous: true)
      ctx.record_stage('S04', 'csv_schema_spec', Time.now - t0, 1)
    end

    def s05_synthetic_params(ctx)
      t0 = Time.now
      rows = []
      Valley::CROPS.each_value do |c|
        rows << ['crop', c[:code], c[:phase_days].join('/'), c[:kc].join('/'), c[:ky].join('/')]
      end
      Valley::SOILS.each do |s|
        rows << ['soil', s[:code], s[:taw_mm], s[:infil_cap_mm], s[:p_dep]]
      end
      ctx.write_csv('S05', 'out/s05_synthetic_params.csv', %w[kind id param_a param_b param_c], rows, skip_vacuous: true)
      ctx.record_stage('S05', 'synthetic_params', Time.now - t0, 1)
    end

    def s06_manual_fixtures(ctx)
      t0 = Time.now
      # Fixture F1: Dry soil draining with zero rain, zero irrigation (1 field, 2 days, init=60mm, taw=100, p=0.50, et0=5, kc=1.0? wait kc[0]=0.45 for corn -> et_pot=2.25)
      # Wait: corn day 0..19 has kc=0.45! With et0=[10.0, 10.0], et_pot=4.5/day.
      # Day0: s=60 >= 50 -> ks=1 -> et=4.5 -> s=55.5. Day1: 55.5 >= 50 -> ks=1 -> et=4.5 -> s=51.0 (5100 m3), et_tot=900 m3.
      f1 = Engine.simulate(rain_mm: [0.0, 0.0], et0_mm: [10.0, 10.0],
                           soil: { taw_mm: 100.0, init_frac: 0.60, infil_cap_mm: 50.0, p_dep: 0.50 },
                           policy_idx: 0, quota_m3: 0.0, n_fields: 1, crop_override: [:corn])
      # Fixture F2: Percolation overflow + canal loss exact match (day0: rain=20mm, gross=3000m3 <= 3200 cap on B0 eff=0.92 -> deliv=2760m3=27.6mm, loss=240m3)
      # s_mid = 60+20+27.6=107.6 -> perc=760m3, s_wet=100. et0=10*0.45=4.5 -> et=450m3, s=95.5 (9550m3).
      f2 = Engine.simulate(rain_mm: [20.0], et0_mm: [10.0],
                           soil: { taw_mm: 100.0, init_frac: 0.60, infil_cap_mm: 50.0, p_dep: 0.50 },
                           policy_idx: 1, quota_m3: 10_000.0, n_fields: 1, crop_override: [:corn],
                           fixed_gross_schedule: [[3000.0]])
      # Fixture F3: Severe stressed drawdown below RAW (taw=100, init=30, raw_lim=50 -> ks=30/50=0.60; et_pot=10*0.45=4.5 -> et_act=2.7=270m3, s_final=2730m3)
      f3 = Engine.simulate(rain_mm: [0.0], et0_mm: [10.0],
                           soil: { taw_mm: 100.0, init_frac: 0.30, infil_cap_mm: 50.0, p_dep: 0.50 },
                           policy_idx: 0, quota_m3: 0.0, n_fields: 1, crop_override: [:corn])

      specs = [
        ['F1_DryDrain2d', f1, 5100.0, 900.0, 0.0, 0.0],
        ['F2_PercCanal1d', f2, 9550.0, 450.0, 760.0, 240.0],
        ['F3_StressKs1d', f3, 2730.0, 270.0, 0.0, 0.0]
      ]
      max_err = 0.0
      rows = specs.map do |nm, r, esf, eet, epc, els|
        err = [(r[:s_final_m3] - esf).abs, (r[:et_act_m3] - eet).abs,
               (r[:deep_perc_m3] - epc).abs, (r[:canal_loss_m3] - els).abs, r[:max_rel_residual]].max
        max_err = err if err > max_err
        [nm, r[:s_final_m3], esf, r[:et_act_m3], eet, r[:deep_perc_m3], epc, r[:canal_loss_m3], els, err]
      end
      ctx.metrics[:c3_fixtures_count] = specs.length
      ctx.metrics[:c3_max_err] = max_err
      ctx.write_csv('S06', 'out/s06_manual_fixtures.csv',
                    %w[fixture obs_sfinal exp_sfinal obs_et exp_et obs_perc exp_perc obs_loss exp_loss max_err],
                    rows, skip_vacuous: true)
      ctx.record_stage('S06', 'manual_fixtures', Time.now - t0, 1)
    end

    def s07_canal_topology_audit(ctx)
      t0 = Time.now
      rows = []
      Valley::CANAL_CONDITIONS.each do |kc|
        caps, losses, _effs = Engine.branch_capacities(kc[:idx])
        Valley::BRANCHES.each_with_index do |br, bi|
          rows << [kc[:code], br[:code], br[:cap_m3_day], kc[:cap_mults][bi], caps[bi], losses[bi], 1.0 - losses[bi]]
        end
      end
      ctx.write_csv('S07', 'out/s07_canal_topology_audit.csv',
                    %w[canal_id branch_id base_cap mult eff_cap loss_frac delivery_eff], rows, skip_vacuous: true)
      ctx.record_stage('S07', 'canal_topology_audit', Time.now - t0, 1)
    end

    def s08_selftest_record(ctx)
      t0 = Time.now
      ctx.write_csv('S08', 'out/s08_selftest_summary.csv',
                    %w[check passed], [['selftest_integrated', ctx.selftest_ok ? 1 : 0]], skip_vacuous: true)
      ctx.record_stage('S08', 'selftest_summary', Time.now - t0, 1)
    end
  end
end
