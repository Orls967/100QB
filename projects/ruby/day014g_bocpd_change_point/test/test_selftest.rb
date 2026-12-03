# frozen_string_literal: true

require 'minitest/autorun'
require 'bocpd_change_point'

class TestSelftest < Minitest::Test
  def test_selftest
    # 1. PRNG determinism
    r1 = BocpdChangePoint::Rng.new(123_456)
    r2 = BocpdChangePoint::Rng.new(123_456)
    seq1 = Array.new(50) { r1.normal }
    seq2 = Array.new(50) { r2.normal }
    assert_equal seq1, seq2

    # 2. Additional models & Weibull hazard reduction (k=1 -> constant hazard)
    nkv = BocpdChangePoint::NormalKnownVarModel.new
    pg = BocpdChangePoint::PoissonGammaModel.new
    xs_n = [0.2, -0.5, 1.1, 0.3]
    st_n = nkv.init_state
    xs_n[0..-2].each { |x| st_n = nkv.update_state(st_n, x) }
    assert_in_delta nkv.log_marginal(xs_n) - nkv.log_marginal(xs_n[0..-2]),
                    nkv.log_predictive(xs_n.last, st_n), 1e-12

    xs_p = [2, 0, 3, 1]
    st_p = pg.init_state
    xs_p[0..-2].each { |x| st_p = pg.update_state(st_p, x) }
    assert_in_delta pg.log_marginal(xs_p) - pg.log_marginal(xs_p[0..-2]),
                    pg.log_predictive(xs_p.last, st_p), 1e-12

    wh = BocpdChangePoint::WeibullHazard.new(lambda_w: 20.0, k: 1.0)
    ch = BocpdChangePoint::ConstantHazard.new(1.0 - Math.exp(-1.0 / 20.0))
    (0..10).each do |r|
      assert_in_delta ch.hazard(r), wh.hazard(r), 1e-12
    end

    # 3. Anchors A1-A7
    anc = BocpdChangePoint::JsonOut.run_anchors(workers: 4)
    assert_operator anc[:a1][:max_quad_err_64], :<=, 1e-8
    assert_operator anc[:a1][:max_pred_diff], :<=, 1e-12

    assert_operator anc[:a2][:max_ev_err], :<=, 1e-12
    assert_operator anc[:a2][:max_cp_err], :<=, 1e-12
    assert_operator anc[:a2][:max_rl_err], :<=, 1e-12

    assert_equal 0, anc[:a3][:mismatches]
    assert_operator anc[:a3][:max_score_err], :<=, 1e-12

    assert_operator anc[:a4][:max_geom_err], :<=, 1e-12
    assert_operator anc[:a4][:max_mass_err], :<=, 1e-12

    assert_operator anc[:a5][:diff_64_128], :<=, 1e-8
    assert_operator anc[:a5][:max_abs_z], :<=, anc[:a5][:z_crit_bonf_001]

    assert_operator anc[:a6][:err_h0], :<=, 1e-12
    assert_operator anc[:a6][:err_h1], :<=, 1e-12
    assert anc[:a6][:zero_var_finite]

    assert_operator anc[:a7][:rl_inv_err], :<=, 1e-10
    assert_operator anc[:a7][:ev_scale_err], :<=, 1e-10
    assert_operator anc[:a7][:rev_ev_err], :<=, 1e-12

    # 4. Worker parity (1, 2, 4, 8)
    thr = {
      cusum_hc: BocpdChangePoint::Arl.calibrate_cusum_threshold(100.0, k: 0.5, n_quad: 32),
      bocpd_g_tau: 0.35,
      bocpd_s_tau: 0.35
    }
    res_by_w = [1, 2, 4, 8].map do |w|
      BocpdChangePoint::Mc.eval_delay_cell(
        noise_spec: :gaussian_iid, jump_type: :mean_1_0, thresholds: thr,
        r_reps: 40, workers: w, base_seed: 20_261_203, cell_index: 777
      )
    end
    res_by_w[1..].each do |rw|
      assert_equal res_by_w[0][:cusum][:delay], rw[:cusum][:delay]
      assert_equal res_by_w[0][:bocpd_gaussian][:delay], rw[:bocpd_gaussian][:delay]
      assert_equal res_by_w[0][:bocpd_student_t][:delay], rw[:bocpd_student_t][:delay]
    end

    # 5. Placebo negative control (time reversal on iid)
    placebo = BocpdChangePoint::Mc.eval_placebo_reversal(
      tau_g: 0.35, r_reps: 400, workers: 4, base_seed: 20_261_203
    )
    assert_operator placebo[:t].abs, :<=, 2.5
  end
end
