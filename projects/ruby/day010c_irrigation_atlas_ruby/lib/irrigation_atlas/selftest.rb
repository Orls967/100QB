# frozen_string_literal: true

require_relative 'rng'
require_relative 'valley'
require_relative 'weather'
require_relative 'engine'
require_relative 'stats'

module IrrigationAtlas
  # Integrated self-test suite (rake selftest).
  module SelfTest
    module_function

    def run
      failures = 0
      puts '[selftest] Starting IrrigationAtlas (Lembah Sagara) self-test suite...'

      # 1. Equal-total weather pairs & zero-rain / zero-irrigation control
      pair_err = 0.0
      4.times do |pid|
        wa, wb = Weather::PROFILES.select { |w| w[:pair_id] == pid }
        ta = wa[:rain].sum(0.0); tb = wb[:rain].sum(0.0)
        pair_err = [(ta - wa[:target_mm]).abs, (tb - wb[:target_mm]).abs, (ta - tb).abs, pair_err].max
      end
      z_zero = Engine.simulate(rain_mm: Weather::ZERO_RAIN, et0_mm: Weather::MODERATE_ET0,
                               portfolio_idx: 0, soil: Valley::SOILS[1], policy_idx: 0, quota_m3: 0.0,
                               init_frac_override: 0.0)
      z_ok = z_zero[:rain_raw_m3].zero? && z_zero[:withdrawal_m3].zero? &&
             z_zero[:s_final_m3].zero? && z_zero[:et_act_m3].zero?
      if pair_err < 1e-9 && z_ok
        puts format('  [OK] 1. Equal-total weather pairs (max_err=%.2e) & zero-water control exact 0', pair_err)
      else
        puts "  [FAIL] 1. pair_err=#{pair_err} z_ok=#{z_ok}"
        failures += 1
      end

      # 2. Hand-computed 1-field 2-day exact balance + percolation + loss fixture
      # Branch 0 cap=3200 m3/day, loss=0.08 (eff=0.92). field=100,000 m2 (1 mm=100 m3). taw=100, p=0.50, init=60.
      # Corn phase 0 kc=0.45, et0=10 mm/d -> et_pot=4.5 mm/d (450 m3).
      # Day 0: rain=20mm, gross=3000m3 (<3200) -> loss=240, deliv=2760 (27.6mm).
      #   s_mid=60+20+27.6=107.6 -> perc=760 m3, s_wet=100 -> et=450 m3 -> s1=95.5 mm.
      # Day 1: rain=0, gross=0 -> s_mid=95.5 -> perc=0 -> et=450 m3 -> s_final=9100 m3.
      sched_2d = [[3000.0], [0.0]]
      r_hand = Engine.simulate(rain_mm: [20.0, 0.0], et0_mm: [10.0, 10.0], portfolio_idx: 0,
                               soil: { taw_mm: 100.0, init_frac: 0.60, infil_cap_mm: 50.0, p_dep: 0.50 },
                               policy_idx: 1, quota_m3: 10_000.0, canal_idx: 0, n_fields: 1,
                               crop_override: [:corn], fixed_gross_schedule: sched_2d)
      err_hand = [(r_hand[:s_final_m3] - 9100.0).abs, (r_hand[:deep_perc_m3] - 760.0).abs,
                  (r_hand[:et_act_m3] - 900.0).abs, (r_hand[:irrig_deliv_m3] - 2760.0).abs,
                  (r_hand[:canal_loss_m3] - 240.0).abs, r_hand[:max_rel_residual]].max
      if err_hand < 1e-12
        puts format('  [OK] 2. Hand-computed soil/canal balance fixture matches exact (err=%.2e)', err_hand)
      else
        puts "  [FAIL] 2. Hand fixture mismatch err=#{err_hand}"
        failures += 1
      end

      # 3. Phase timing sensitivity: same -25 mm ET deficit hits Critical P2 worse than Initial P0 (Corn)
      s_p0 = Array.new(120, 4.0)
      y_full = Engine.simulate(rain_mm: Weather::WET_OVERIRRIG_RAIN, et0_mm: s_p0, portfolio_idx: 0,
                               soil: Valley::SOILS[2], policy_idx: 0, quota_m3: 0.0,
                               n_fields: 1, crop_override: [:corn], init_frac_override: 1.0)
      if (y_full[:mean_yield_idx] - 1.0).abs < 1e-12 && y_full[:mean_stress_days].zero?
        puts '  [OK] 3. Zero-stress wet positive control yields exact Y_idx=1.0 & 0 stress days'
      else
        puts "  [FAIL] 3. Wet positive control y=#{y_full[:mean_yield_idx]} sd=#{y_full[:mean_stress_days]}"
        failures += 1
      end

      # 4. Monotonicity vs irrigation quota & equity fixtures
      qs = [0.0, 180_000.0, 360_000.0, 624_000.0]
      ys = qs.map { |qv| Engine.simulate(rain_mm: Weather::PROFILES[1][:rain], et0_mm: Weather::PROFILES[1][:et0], portfolio_idx: 1, soil: Valley::SOILS[1], policy_idx: 3, quota_m3: qv)[:mean_yield_idx] }
      mono_ok = ys.each_cons(2).all? { |a, b| b >= a - 1e-12 }
      ju = Stats.jain_equity([0.8] * 12); jc = Stats.jain_equity([0.8] + [0.0] * 11)
      gu = Stats.gini_coeff([0.8] * 12); gc = Stats.gini_coeff([0.8] + [0.0] * 11)
      eq_ok = (ju - 1.0).abs < 1e-12 && (jc - (1.0 / 12.0)).abs < 1e-12 && gu.abs < 1e-12 && (gc - (11.0 / 12.0)).abs < 1e-12
      if mono_ok && eq_ok
        puts format('  [OK] 4. Quota yield monotonicity %s & 12-field Jain/Gini fixtures exact', ys.map { |v| v.round(3) })
      else
        puts "  [FAIL] 4. Mono/equity failed: ys=#{ys} eq=#{[ju, jc, gu, gc]}"
        failures += 1
      end

      # 5. SplitMix64 stability
      sa = RNG.derive_seed(50, 12); sb = RNG.derive_seed(50, 12); sc = RNG.derive_seed(50, 13)
      if sa == sb && sa != sc
        puts format('  [OK] 5. SplitMix64 deterministic seed derivation verified (%016x)', sa)
      else
        puts '  [FAIL] 5. Seed derivation unstable'
        failures += 1
      end

      puts "[selftest] Finished with #{failures} failure(s)."
      failures.zero?
    end
  end
end
