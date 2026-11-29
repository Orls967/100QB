# frozen_string_literal: true

require_relative 'valley'
require_relative 'weather'
require_relative 'engine'
require_relative 'stats'

module IrrigationAtlas
  # Group D (S29-S38): Reservoir Quotas, Quota Sweeps, 3-Branch Canal Capacities & Losses,
  # Disruptions, Proportional Sharing Fixtures, Coupled Balance, Capacity Invariants, & Equity Fixtures.
  module StagesD
    module_function

    def run(ctx)
      s29_reservoir_quotas(ctx); s30_quota_sweep(ctx); s31_canal_branches(ctx); s32_conveyance_loss(ctx)
      s33_canal_disruptions(ctx); s34_sharing_fixtures(ctx); s35_coupled_balance(ctx)
      s36_capacity_invariants(ctx); s37_supply_reliability(ctx); s38_network_equity_fixtures(ctx)
    end

    def s29_reservoir_quotas(ctx)
      t0 = Time.now
      rows = Valley::QUOTAS.map { |q| [q[:code], q[:name], q[:quota_m3], q[:valley_mm]] }
      ctx.write_csv('S29', 'out/s29_reservoir_quotas.csv', %w[quota_id name quota_m3 valley_mm], rows, skip_vacuous: true)
      ctx.record_stage('S29', 'reservoir_quotas', Time.now - t0, 1)
    end

    def s30_quota_sweep(ctx)
      t0 = Time.now
      rows = []
      w = Weather::PROFILES[1]
      Valley::QUOTAS.each do |q|
        Valley::POLICIES.each do |p|
          r = Engine.simulate(rain_mm: w[:rain], et0_mm: w[:et0], portfolio_idx: 1, soil: Valley::SOILS[1],
                              policy_idx: p[:idx], quota_m3: q[:quota_m3])
          rows << [q[:code], p[:code], r[:withdrawal_m3], r[:irrig_deliv_m3], r[:mean_yield_idx], r[:wp_idx_per_100mm], r[:et_reliability]]
        end
      end
      ctx.write_csv('S30', 'out/s30_quota_sweep.csv',
                    %w[quota_id policy_id withdrawal_m3 irrig_deliv_m3 yield_idx wp_idx_100mm et_reliability], rows)
      ctx.record_stage('S30', 'quota_sweep', Time.now - t0, 1)
    end

    def s31_canal_branches(ctx)
      t0 = Time.now
      rows = []
      Valley::CANAL_CONDITIONS.each do |kc|
        caps, losses, _effs = Engine.branch_capacities(kc[:idx])
        3.times { |b| rows << [kc[:code], kc[:name], b, Valley::BRANCHES[b][:code], caps[b], losses[b]] }
      end
      ctx.write_csv('S31', 'out/s31_canal_branches.csv',
                    %w[canal_id name branch branch_code cap_m3_day loss_frac], rows, skip_vacuous: true)
      ctx.record_stage('S31', 'canal_branches', Time.now - t0, 1)
    end

    def s32_conveyance_loss(ctx)
      t0 = Time.now
      rows = []
      Valley::CANAL_CONDITIONS.each do |kc|
        Valley::QUOTAS.each do |q|
          r = Engine.simulate(rain_mm: Weather::PROFILES[3][:rain], et0_mm: Weather::PROFILES[3][:et0],
                              portfolio_idx: 0, soil: Valley::SOILS[1], policy_idx: 4, quota_m3: q[:quota_m3], canal_idx: kc[:idx])
          l_frac = r[:withdrawal_m3] > 1e-9 ? (r[:canal_loss_m3] / r[:withdrawal_m3]) : 0.0
          rows << [kc[:code], q[:code], r[:withdrawal_m3], r[:canal_loss_m3], r[:irrig_deliv_m3], l_frac, r[:max_branch_util]]
        end
      end
      ctx.write_csv('S32', 'out/s32_conveyance_loss.csv',
                    %w[canal_id quota_id withdrawal_m3 canal_loss_m3 irrig_deliv_m3 loss_share max_branch_util], rows)
      ctx.record_stage('S32', 'conveyance_loss', Time.now - t0, 1)
    end

    def s33_canal_disruptions(ctx)
      t0 = Time.now
      rows = []
      Valley::CANAL_CONDITIONS.each do |kc|
        [1, 3, 4].each do |pi|
          r = Engine.simulate(rain_mm: Weather::PROFILES[7][:rain], et0_mm: Weather::PROFILES[7][:et0],
                              portfolio_idx: 3, soil: Valley::SOILS[0], policy_idx: pi, quota_m3: 444_000.0, canal_idx: kc[:idx])
          rows << [kc[:code], Valley::POLICIES[pi][:code], *r[:branch_yields], r[:mean_yield_idx], r[:jain_yield_equity], r[:max_branch_util]]
        end
      end
      ctx.write_csv('S33', 'out/s33_canal_disruptions.csv',
                    %w[canal_id policy_id b0_yield b1_yield b2_yield mean_yield_idx jain_yield max_branch_util], rows)
      ctx.record_stage('S33', 'canal_disruptions', Time.now - t0, 1)
    end

    def s34_sharing_fixtures(ctx)
      t0 = Time.now
      # Overload branch capacities & seasonal quota intentionally via huge calendar request
      huge_req = Array.new(120) { Array.new(12, 2_000.0) }
      rows = Valley::CANAL_CONDITIONS.map do |kc|
        r = Engine.simulate(rain_mm: Weather::ZERO_RAIN, et0_mm: Weather::MODERATE_ET0, portfolio_idx: 1,
                            soil: Valley::SOILS[1], policy_idx: 1, quota_m3: 180_000.0, canal_idx: kc[:idx],
                            fixed_gross_schedule: huge_req)
        [kc[:code], 180_000.0, r[:withdrawal_m3], r[:max_branch_util], r[:max_rel_residual]]
      end
      ctx.write_csv('S34', 'out/s34_sharing_fixtures.csv',
                    %w[canal_id quota_m3 withdrawal_m3 max_branch_util max_rel_residual], rows, skip_vacuous: true)
      ctx.record_stage('S34', 'sharing_fixtures', Time.now - t0, 1)
    end

    def s35_coupled_balance(ctx)
      t0 = Time.now
      rows = []
      Weather::PROFILES.each do |w|
        r = Engine.simulate(rain_mm: w[:rain], et0_mm: w[:et0], portfolio_idx: 0, soil: Valley::SOILS[2],
                            policy_idx: 3, quota_m3: 444_000.0, canal_idx: 3)
        rows << [w[:code], r[:rain_raw_m3], r[:rain_eff_m3], r[:surf_runoff_m3], r[:withdrawal_m3],
                 r[:canal_loss_m3], r[:irrig_deliv_m3], r[:et_act_m3], r[:deep_perc_m3], r[:s_final_m3], r[:max_rel_residual]]
      end
      ctx.write_csv('S35', 'out/s35_coupled_balance.csv',
                    %w[weather_id rain_raw_m3 rain_eff_m3 surf_runoff_m3 withdrawal_m3 canal_loss_m3 irrig_deliv_m3 et_act_m3 deep_perc_m3 s_final_m3 max_rel_residual], rows)
      ctx.record_stage('S35', 'coupled_balance', Time.now - t0, 1)
    end

    def s36_capacity_invariants(ctx)
      t0 = Time.now
      rows = []
      max_u = 0.0; max_q = 0.0
      Valley::CANAL_CONDITIONS.each do |kc|
        Valley::QUOTAS.each do |q|
          r = Engine.simulate(rain_mm: Weather::PROFILES[7][:rain], et0_mm: Weather::PROFILES[7][:et0],
                              portfolio_idx: 0, soil: Valley::SOILS[0], policy_idx: 4, quota_m3: q[:quota_m3], canal_idx: kc[:idx])
          max_u = r[:max_branch_util] if r[:max_branch_util] > max_u
          max_q = r[:quota_used_frac] if r[:quota_used_frac] > max_q
          rows << [kc[:code], q[:code], r[:max_branch_util], r[:quota_used_frac], r[:withdrawal_m3]]
        end
      end
      ctx.metrics[:c4_probe_max_branch_util] = max_u
      ctx.metrics[:c4_probe_max_quota_frac] = max_q
      ctx.write_csv('S36', 'out/s36_capacity_invariants.csv',
                    %w[canal_id quota_id max_branch_util quota_used_frac withdrawal_m3], rows, skip_vacuous: true)
      ctx.record_stage('S36', 'capacity_invariants', Time.now - t0, 1)
    end

    def s37_supply_reliability(ctx)
      t0 = Time.now
      rows = []
      Valley::QUOTAS.each do |q|
        Valley::PORTFOLIOS.each do |pf|
          r = Engine.simulate(rain_mm: Weather::PROFILES[1][:rain], et0_mm: Weather::PROFILES[1][:et0],
                              portfolio_idx: pf[:idx], soil: Valley::SOILS[1], policy_idx: 4, quota_m3: q[:quota_m3], canal_idx: 2)
          rows << [q[:code], pf[:code], r[:et_reliability], r[:mean_stress_days], r[:mean_yield_idx], r[:wp_idx_per_100mm]]
        end
      end
      ctx.write_csv('S37', 'out/s37_supply_reliability.csv',
                    %w[quota_id portfolio_id et_reliability mean_stress_days yield_idx wp_idx_100mm], rows)
      ctx.record_stage('S37', 'supply_reliability', Time.now - t0, 1)
    end

    def s38_network_equity_fixtures(ctx)
      t0 = Time.now
      u = [0.8] * 12; s = [0.8] + [0.0] * 11; m = [0.9] * 4 + [0.6] * 4 + [0.3] * 4
      ju = Stats.jain_equity(u); gu = Stats.gini_coeff(u)
      js = Stats.jain_equity(s); gs = Stats.gini_coeff(s)
      jm = Stats.jain_equity(m); gm = Stats.gini_coeff(m)
      ctx.metrics[:c9_equity_fixtures_ok] = (ju - 1.0).abs < 1e-12 && (js - (1.0 / 12.0)).abs < 1e-12 &&
                                             gu.abs < 1e-12 && (gs - (11.0 / 12.0)).abs < 1e-12
      ctx.write_csv('S38', 'out/s38_network_equity_fixtures.csv',
                    %w[fixture jain_equity expected_jain gini_coeff expected_gini], [
                      ['uniform_12', ju, 1.0, gu, 0.0],
                      ['branch_graded', jm, (7.2**2) / (12.0 * (4 * 0.81 + 4 * 0.36 + 4 * 0.09)), gm, gm],
                      ['single_field_only', js, 1.0 / 12.0, gs, 11.0 / 12.0]
                    ], skip_vacuous: true)
      ctx.record_stage('S38', 'network_equity_fixtures', Time.now - t0, 1)
    end
  end
end
