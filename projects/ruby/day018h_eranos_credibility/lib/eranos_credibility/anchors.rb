# frozen_string_literal: true

module EranosCredibility
  module Anchors
    def self.run_all
      rng = RNG::Xoshiro256PlusPlus.new(20_261_207)

      # A1: Conjugate Bayes == Credibility (F1 Normal-Normal & F2 Poisson-Gamma, non-uniform weights)
      w_nonunif = [[0.7, 1.8, 3.1], [2.2, 0.9, 1.4], [4.0, 2.5, 1.1]]
      x_f1 = [[9.1, 10.4, 11.2], [8.5, 9.0, 9.8], [11.5, 10.9, 12.1]]
      mu0_1 = 10.0
      s2_1 = 4.0
      a_1 = 2.0
      max_a1_f1 = 0.0
      w_nonunif.length.times do |i|
        wd = w_nonunif[i].sum
        xb = (0...3).sum { |j| w_nonunif[i][j] * x_f1[i][j] } / wd
        p_cred = Estimators.oracle_credibility([wd], [xb], mu0_1, s2_1 / a_1).first
        p_bayes = Bayes.f1_posterior_mean(wd, xb, mu0_1, s2_1, a_1)
        err = (p_cred - p_bayes).abs
        max_a1_f1 = err if err > max_a1_f1
      end

      alpha_2 = 5.0
      beta_2 = 2.0 # mu0 = 2.5, s2 = 2.5, a = 1.25, kappa = 2.0
      n_f2 = [[2, 5, 8], [4, 1, 3], [9, 6, 4]]
      max_a1_f2 = 0.0
      w_nonunif.length.times do |i|
        wd = w_nonunif[i].sum
        nt = n_f2[i].sum
        xb = nt.to_f / wd
        p_cred = Estimators.oracle_credibility([wd], [xb], alpha_2 / beta_2, beta_2).first
        p_bayes = Bayes.f2_posterior_mean(wd, nt, alpha_2, beta_2)
        err = (p_cred - p_bayes).abs
        max_a1_f2 = err if err > max_a1_f2
      end

      # A2 & A3: Exact 5-pt Bernoulli enumeration
      enum_res = Enumerate.bernoulli_5pt_exact(n_per: 5, i_contracts: 3)
      a2_quad_err = (enum_res[:z_formula] - enum_res[:z_quad_min]).abs
      a2_gold_err = (enum_res[:z_formula] - enum_res[:z_golden]).abs
      a3_s2_err = (enum_res[:e_s2_hat] - enum_res[:s2_true]).abs
      a3_a_err = (enum_res[:e_a_hat_raw] - enum_res[:a_true]).abs

      # A4: Balance property sum w_i. * P_i == sum w_i. * Xbar_i,w
      sim_f1 = Model.simulate_portfolio(family: :f1, i_cnt: 25, n_per: 6, cv_w: 1.2, kappa: 2.0, rng: rng)
      bs = Estimators.buhlmann_straub(sim_f1[:weights], sim_f1[:x])
      tot_prem = (0...25).sum { |i| bs[:w_dots][i] * bs[:premiums][i] }
      tot_claim = (0...25).sum { |i| bs[:w_dots][i] * bs[:x_bars][i] }
      a4_balance_err = (tot_prem - tot_claim).abs

      # A5: Limits (a->0 => Z->0, a->inf or w->inf => Z->1, uniform weights => classic Buhlmann, I=1, zero variance)
      z_a0 = 5.0 / (5.0 + (4.0 / 1e-15))
      z_ainf = 5.0 / (5.0 + (4.0 / 1e15))
      z_winf = 1e15 / (1e15 + 2.0)
      unif_w = Array.new(10) { Array.new(4, 1.0) }
      x_unif = Array.new(10) { Array.new(4) { rng.normal(10.0, 2.0) } }
      bs_u = Estimators.buhlmann_straub(unif_w, x_unif)
      p_uw = Estimators.unweighted_buhlmann(x_unif)
      a5_unif_err = (0...10).map { |i| (bs_u[:premiums][i] - p_uw[i]).abs }.max
      bs_single = Estimators.buhlmann_straub([[1.0, 2.0, 3.0]], [[10.0, 11.0, 12.0]])
      bs_zerovar = Estimators.buhlmann_straub([[1.0, 2.0], [1.5, 2.5]], [[7.0, 7.0], [7.0, 7.0]])
      a5_ok = z_a0 <= 1e-12 && (1.0 - z_ainf).abs <= 1e-12 && (1.0 - z_winf).abs <= 1e-12 &&
              a5_unif_err <= 1e-12 && bs_single[:premiums].all?(&:finite?) && bs_zerovar[:premiums].all?(&:finite?)

      # A6: Invariances (permutation, shift, scale of X, and weight+s2 scaling)
      w_orig = sim_f1[:weights]
      x_orig = sim_f1[:x]
      perm_c = (0...25).to_a.reverse
      w_perm = perm_c.map { |i| w_orig[i].reverse }
      x_perm = perm_c.map { |i| x_orig[i].reverse }
      bs_perm = Estimators.buhlmann_straub(w_perm, x_perm)
      a6_perm_err = (0...25).map { |idx| (bs[:premiums][perm_c[idx]] - bs_perm[:premiums][idx]).abs }.max

      shift_c = 17.5
      scale_k = 3.25
      x_shift = x_orig.map { |row| row.map { |v| v + shift_c } }
      x_scale = x_orig.map { |row| row.map { |v| v * scale_k } }
      bs_shift = Estimators.buhlmann_straub(w_orig, x_shift)
      bs_scale = Estimators.buhlmann_straub(w_orig, x_scale)
      a6_shift_err = (0...25).map { |i| (bs_shift[:premiums][i] - (bs[:premiums][i] + shift_c)).abs }.max
      a6_scale_err = (0...25).map { |i| (bs_scale[:premiums][i] - (bs[:premiums][i] * scale_k)).abs }.max

      lam_w = 5.0
      w_scaled = w_orig.map { |row| row.map { |w| w * lam_w } }
      bs_wscaled = Estimators.buhlmann_straub(w_scaled, x_orig)
      a6_wscale_err = (0...25).map { |i| (bs_wscaled[:premiums][i] - bs[:premiums][i]).abs }.max

      # A7: F3 Gauss-Hermite vs Composite Trapezoidal rule + convergence
      n16, w16 = Quad.gauss_hermite_normal(16)
      n32, w32 = Quad.gauss_hermite_normal(32)
      n64, w64 = Quad.gauss_hermite_normal(64)
      ntrap, wtrap = Quad.trapezoidal_normal(-8.0, 8.0, 601)
      stat_test = [5, 1.8, 1.2]
      p_kw = {
        gf: Model::F3_PARAMS[:gamma_f],
        gs: Model::F3_PARAMS[:gamma_s],
        l0: Model::F3_PARAMS[:lambda0],
        ms: Model::F3_PARAMS[:mu_s],
        ss: Model::F3_PARAMS[:sigma_s],
        e_sev_base: Math.exp(Model::F3_PARAMS[:mu_s] + 0.5 * Model::F3_PARAMS[:sigma_s]**2)
      }
      gh16 = Bayes.f3_posterior_mean_quad(3.5, stat_test, n16, w16, **p_kw)
      gh32 = Bayes.f3_posterior_mean_quad(3.5, stat_test, n32, w32, **p_kw)
      gh64 = Bayes.f3_posterior_mean_quad(3.5, stat_test, n64, w64, **p_kw)
      trap_val = Bayes.f3_posterior_mean_quad(3.5, stat_test, ntrap, wtrap, **p_kw)
      a7_err_16_trap = (gh16 - trap_val).abs
      a7_err_32_trap = (gh32 - trap_val).abs
      a7_err_64_trap = (gh64 - trap_val).abs

      {
        a1: { max_f1_err: max_a1_f1, max_f2_err: max_a1_f2, pass: max_a1_f1 <= 1e-12 && max_a1_f2 <= 1e-12 },
        a2: { quad_err: a2_quad_err, golden_err: a2_gold_err, pass: a2_quad_err <= 1e-12 && a2_gold_err <= 1e-9 },
        a3: { s2_err: a3_s2_err, a_err: a3_a_err, pass: a3_s2_err <= 1e-12 && a3_a_err <= 1e-12 },
        a4: { balance_err: a4_balance_err, pass: a4_balance_err <= 1e-12 },
        a5: { z_a0: z_a0, z_ainf: z_ainf, z_winf: z_winf, unif_err: a5_unif_err, pass: a5_ok },
        a6: { perm_err: a6_perm_err, shift_err: a6_shift_err, scale_err: a6_scale_err, wscale_err: a6_wscale_err,
              pass: [a6_perm_err, a6_shift_err, a6_scale_err, a6_wscale_err].max <= 1e-10 },
        a7: { gh16: gh16, gh32: gh32, gh64: gh64, trap: trap_val,
              err16: a7_err_16_trap, err32: a7_err_32_trap, err64: a7_err_64_trap,
              pass: a7_err_64_trap <= 1e-8 }
      }
    end
  end
end
