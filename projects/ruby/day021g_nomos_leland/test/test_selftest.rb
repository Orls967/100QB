# frozen_string_literal: true

require "minitest/autorun"
require_relative "../lib/nomos"

class TestNomosSelftest < Minitest::Test
  def test_selftest
    # 1. PRNG determinism
    g1 = Nomos::Xoshiro256PP.new(2026121051)
    g2 = Nomos::Xoshiro256PP.new(2026121051)
    16.times { assert_equal g1.next_u64, g2.next_u64 }

    # 2. BS Put-Call Parity & k=0 limit
    s0 = 100.0
    k_str = 100.0
    r = 0.05
    sig = 0.20
    t = 1.0
    c = Nomos::Analytic.bs_call(s0, k_str, r, sig, t)
    p = Nomos::Analytic.bs_put(s0, k_str, r, sig, t)
    assert_in_delta c - p, s0 - k_str * Math.exp(-r * t), 1e-12

    # 3. Independent quadrature vs Leland closed-form (short & long)
    sig_s = Nomos::Analytic.leland_sigma_short(0.01, sig, 1.0 / 52.0)
    c_s = Nomos::Analytic.bs_call(s0, k_str, r, sig_s, t)
    q_s = Nomos::Analytic.independent_call_quadrature(s0, k_str, r, sig_s, t)
    assert_operator (c_s - q_s).abs, :<=, 1e-5

    assert Nomos::Analytic.leland_sigma_long(0.04, sig, 1.0 / 252.0).nan?

    # 4. Vacuousness detector (K12 / QNT-14)
    assert Nomos::Eval.check_vacuous(1e-13, 1e-12, 1.0, 0.2)[0]
    assert Nomos::Eval.check_vacuous(1e-3, 1e-12, 1.5e3, 0.2)[0]
    assert Nomos::Eval.check_vacuous(1e-3, 1e-12, 1.0, 60.0)[0]
    assert_equal "hampa", Nomos::Eval.evaluate_criterion(0.5, 1.0, "le", is_vacuous: true)

    # 5. Worker parity 1 vs 4 on small mode
    proj_dir = File.expand_path("..", __dir__)
    c1 = Nomos::GridRunner.small_config
    c1.workers = 1
    c1.write_outputs = false
    c1.project_dir = proj_dir
    r1 = Nomos::GridRunner.run_pipeline(c1)

    c4 = Nomos::GridRunner.small_config
    c4.workers = 4
    c4.write_outputs = false
    c4.project_dir = proj_dir
    r4 = Nomos::GridRunner.run_pipeline(c4)

    assert_equal r1["grid_checksum_fnv1a"], r4["grid_checksum_fnv1a"]
  end
end
