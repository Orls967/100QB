# frozen_string_literal: true

require "minitest/autorun"
require_relative "../lib/harmonia"

class TestHarmoniaSelftest < Minitest::Test
  def test_selftest
    # 1. xoshiro256++ determinism
    r1 = Harmonia::Xoshiro256PP.new(20_261_210_12)
    r2 = Harmonia::Xoshiro256PP.new(20_261_210_12)
    16.times { assert_equal r1.next_u64, r2.next_u64 }

    # 2. 2-asset exact closed-form invariant to rho
    w1_exact = 0.28 / (0.12 + 0.28)
    [-0.6, 0.0, 0.4, 0.85].each do |rho|
      sig2 = Harmonia::Analytic.build_uniform_corr([0.12, 0.28], rho)
      w = Harmonia::Solvers.solve_erc_newton(sig2)
      assert_operator (w[0] - w1_exact).abs, :<=, 1e-11
    end

    # 3. Uniform correlation == inverse-volatility & Newton vs CCD agreement
    vols = Array.new(8) { |i| 0.10 + 0.03 * i }
    sig_uni = Harmonia::Analytic.build_uniform_corr(vols, 0.5)
    w_n = Harmonia::Solvers.solve_erc_newton(sig_uni)
    w_c = Harmonia::Solvers.solve_erc_ccd(sig_uni)
    w_iv = Harmonia::Analytic.weights_ivol(sig_uni)
    assert_operator Harmonia::Analytic.linf_dist(w_n, w_iv), :<=, 1e-11
    assert_operator Harmonia::Analytic.linf_dist(w_n, w_c), :<=, 1e-10

    # 4. Strict convexity & vacuous (hampa) detector
    gen = Harmonia::Xoshiro256PP.new(999)
    sig_ba = Harmonia::Analytic.build_covariance("BLOCK_ASYM", 8)
    assert_equal 8, Harmonia::Solvers.check_strict_convexity(sig_ba, 8, gen)

    flags = []
    assert_equal "hampa", Harmonia::Eval.evaluate_criterion(
      condition_met: true, partial_met: false, is_stochastic: true,
      se: 1e-13, se_floor: 1e-12, t_stat: 5.0, cohen_d: 1.0, id: "T1", vacuous_flags: flags
    )
    assert_equal "hampa", Harmonia::Eval.evaluate_criterion(
      condition_met: true, partial_met: false, is_stochastic: true,
      se: 1e-3, se_floor: 1e-12, t_stat: 1500.0, cohen_d: 1.0, id: "T2", vacuous_flags: flags
    )
    assert_equal "hampa", Harmonia::Eval.evaluate_criterion(
      condition_met: true, partial_met: false, is_stochastic: true,
      se: 1e-3, se_floor: 1e-12, t_stat: 5.0, cohen_d: 60.0, id: "T3", vacuous_flags: flags
    )
    assert_equal 3, flags.length

    # 5. Multi-worker parity (1 vs 4 workers on small grid)
    ck1 = Harmonia::Grid.compute_grid_checksum(Harmonia::Grid.run_grid(small_mode: true, workers: 1))
    ck4 = Harmonia::Grid.compute_grid_checksum(Harmonia::Grid.run_grid(small_mode: true, workers: 4))
    assert_equal ck1, ck4
  end
end
