# frozen_string_literal: true

require_relative "rng"
require_relative "analytic"
require_relative "solvers"
require_relative "metrics"

module Harmonia
  module Eval
    SE_FLOOR = 1e-12
    Z_CRIT_BONF = 2.5758293035489004

    module_function

    def evaluate_criterion(condition_met:, partial_met:, is_stochastic:, se:, se_floor:, t_stat:, cohen_d:, id:, vacuous_flags:)
      if is_stochastic
        if !se.finite? || !t_stat.finite? || !cohen_d.finite?
          vacuous_flags << { criterion: id, trigger: "non_finite_metric" }
          return "hampa"
        end
        if se < se_floor
          vacuous_flags << { criterion: id, trigger: "se < se_floor" }
          return "hampa"
        end
        if t_stat.abs > 1000.0
          vacuous_flags << { criterion: id, trigger: "|t_stat| > 1e3" }
          return "hampa"
        end
        if cohen_d.abs > 50.0
          vacuous_flags << { criterion: id, trigger: "|cohen_d| > 50" }
          return "hampa"
        end
      end
      return "tercapai" if condition_met
      return "sebagian" if partial_met

      "belum tercapai"
    end

    def find_cell(cells, structure, n, t_obs)
      cells.find { |c| c[:structure] == structure && c[:n] == n && c[:t_obs] == t_obs }
    end

    def run_uniqueness_and_convexity(seed)
      gen = Xoshiro256PP.new(Harmonia.derive_seed(seed, 999, 0))
      max_multi_diff = 0.0
      max_solver_diff = 0.0
      convex_passed = 0
      convex_total = 0

      %w[BLOCK_ASYM FACTOR_HET ISO_PLB].each do |st|
        [4, 8, 16].each do |n|
          sigma = Analytic.build_covariance(st, n)
          w_ref = Solvers.solve_erc_newton(sigma)
          w_ccd = Solvers.solve_erc_ccd(sigma)
          max_solver_diff = [max_solver_diff, Analytic.linf_dist(w_ref, w_ccd)].max

          32.times do
            y0 = Array.new(n) { 10.0**(-3.0 + 6.0 * gen.next_uniform) }
            w_n = Solvers.solve_erc_newton(sigma, y0)
            w_c = Solvers.solve_erc_ccd(sigma, y0)
            max_multi_diff = [
              max_multi_diff,
              Analytic.linf_dist(w_n, w_ref),
              Analytic.linf_dist(w_c, w_ref)
            ].max
          end

          convex_total += 16
          convex_passed += Solvers.check_strict_convexity(sigma, 16, gen)
        end
      end

      {
        max_multi_diff: max_multi_diff,
        max_solver_diff: max_solver_diff,
        convex_passed: convex_passed,
        convex_total: convex_total
      }
    end

    def evaluate_all(cells:, seed:, parity_ok:, vacuous_detector_ok:, schema_ok:)
      vacuous_flags = []
      anchors = []
      hypotheses = []
      criteria = []

      # K01: Two-asset closed-form invariant to rho
      s1 = 0.12
      s2 = 0.28
      w1_exact = s2 / (s1 + s2)
      k01_err = 0.0
      [-0.6, 0.0, 0.4, 0.85].each do |rho|
        sig2 = Analytic.build_uniform_corr([s1, s2], rho)
        w = Solvers.solve_erc_newton(sig2)
        k01_err = [k01_err, (w[0] - w1_exact).abs].max
      end
      k01_st = evaluate_criterion(
        condition_met: k01_err <= 1e-11, partial_met: k01_err <= 1e-8,
        is_stochastic: false, se: 0.0, se_floor: SE_FLOOR, t_stat: 0.0, cohen_d: 0.0,
        id: "K01", vacuous_flags: vacuous_flags
      )
      anchors << {
        id: "A1_TwoAsset_Invariant", kind: "anchor",
        title: "Solusi tertutup ERC 2-aset invarian terhadap korelasi rho",
        method: "exact", anchor_value: w1_exact, estimate: w1_exact + k01_err,
        abs_error: k01_err, tolerance: 1e-11, status: k01_st
      }
      criteria << {
        id: "K01", title: "Jangkar A1: Dua aset tertutup invarian terhadap rho",
        status: k01_st, measured: format("max_err=%.3e", k01_err), threshold: "<= 1e-11",
        kind: "anchor", method: "exact", anchor_value: w1_exact,
        estimate: w1_exact + k01_err, abs_error: k01_err, tolerance: 1e-11
      }

      # K02: Uniform correlation (N=8, rho=0.5) == inverse-volatility
      vols8 = Array.new(8) { |i| 0.10 + 0.03 * i }
      sig_uni = Analytic.build_uniform_corr(vols8, 0.5)
      w_erc_uni = Solvers.solve_erc_newton(sig_uni)
      w_ivol_uni = Analytic.weights_ivol(sig_uni)
      k02_err = Analytic.linf_dist(w_erc_uni, w_ivol_uni)
      k02_st = evaluate_criterion(
        condition_met: k02_err <= 1e-11, partial_met: k02_err <= 1e-8,
        is_stochastic: false, se: 0.0, se_floor: SE_FLOOR, t_stat: 0.0, cohen_d: 0.0,
        id: "K02", vacuous_flags: vacuous_flags
      )
      anchors << {
        id: "A2_UniformCorr_IVOL", kind: "anchor",
        title: "Kovarian korelasi seragam (N=8, rho=0.5) sama dengan inverse-volatility",
        method: "exact", anchor_value: w_ivol_uni[0], estimate: w_erc_uni[0],
        abs_error: k02_err, tolerance: 1e-11, status: k02_st
      }
      criteria << {
        id: "K02", title: "Jangkar A2: Kovarian korelasi seragam = inverse-volatility",
        status: k02_st, measured: format("max_err=%.3e", k02_err), threshold: "<= 1e-11",
        kind: "anchor", method: "exact", anchor_value: w_ivol_uni[0],
        estimate: w_erc_uni[0], abs_error: k02_err, tolerance: 1e-11
      }

      # K03: Newton-Spinu vs CCD agreement across all structures & N
      max_sdiff = cells.map { |c| c[:solver_diff] }.max
      max_rc_dev = cells.map { |c| c[:pop_rc_dev_erc] }.max
      k03_ok = max_sdiff <= 1e-10 && max_rc_dev <= 1e-10
      k03_st = evaluate_criterion(
        condition_met: k03_ok, partial_met: max_sdiff <= 1e-8,
        is_stochastic: false, se: 0.0, se_floor: SE_FLOOR, t_stat: 0.0, cohen_d: 0.0,
        id: "K03", vacuous_flags: vacuous_flags
      )
      anchors << {
        id: "A3_Newton_vs_CCD", kind: "anchor",
        title: "Kesepakatan dua solver independen Newton-Spinu vs CCD",
        method: "independent_method", anchor_value: 0.0, estimate: max_sdiff,
        abs_error: max_sdiff, tolerance: 1e-10, status: k03_st
      }
      criteria << {
        id: "K03", title: "Jangkar A3: Kesepakatan Newton-Spinu vs CCD",
        status: k03_st, measured: format("diff=%.3e, rc=%.3e", max_sdiff, max_rc_dev),
        threshold: "<= 1e-10", kind: "anchor", method: "independent_method",
        anchor_value: 0.0, estimate: max_sdiff, abs_error: max_sdiff, tolerance: 1e-10
      }

      # K04: Maillard-Roncalli-Teiletche variance inequality sigma_GMV <= sigma_ERC <= sigma_EW
      max_viol = 0.0
      %w[BLOCK_ASYM FACTOR_HET].each do |st|
        [8, 16].each do |n|
          c = find_cell(cells, st, n, 120)
          v1 = [0.0, c[:pop_vol_gmv] - c[:pop_vol_erc]].max
          v2 = [0.0, c[:pop_vol_erc] - c[:pop_vol_ew]].max
          max_viol = [max_viol, v1, v2].max
        end
      end
      mrt_ok = max_viol <= 1e-12
      ba16 = find_cell(cells, "BLOCK_ASYM", 16, 120)
      k04_st = evaluate_criterion(
        condition_met: mrt_ok, partial_met: false,
        is_stochastic: false, se: 0.0, se_floor: SE_FLOOR, t_stat: 0.0, cohen_d: 0.0,
        id: "K04", vacuous_flags: vacuous_flags
      )
      anchors << {
        id: "A4_MRT_Variance_Order", kind: "anchor",
        title: "Ketaksamaan varians Maillard-Roncalli-Teiletche",
        method: "analytic", anchor_value: 0.0, estimate: max_viol,
        abs_error: max_viol, tolerance: 1e-12, status: k04_st
      }
      criteria << {
        id: "K04", title: "Jangkar A4: Ketaksamaan varians sigma_GMV <= sigma_ERC <= sigma_EW",
        status: k04_st,
        measured: format(
          "viol=%.2e (gmv=%.5f<=erc=%.5f<=ew=%.5f)",
          max_viol, ba16[:pop_vol_gmv], ba16[:pop_vol_erc], ba16[:pop_vol_ew]
        ),
        threshold: "sigma_GMV <= sigma_ERC <= sigma_EW",
        kind: "anchor", method: "analytic", anchor_value: 0.0,
        estimate: max_viol, abs_error: max_viol, tolerance: 1e-12
      }

      # K05: Global multi-start uniqueness & strict convexity
      uniq = run_uniqueness_and_convexity(seed)
      k05_ok = uniq[:max_multi_diff] <= 1e-10 && uniq[:max_solver_diff] <= 1e-10 &&
               uniq[:convex_passed] == uniq[:convex_total]
      k05_st = evaluate_criterion(
        condition_met: k05_ok, partial_met: uniq[:max_multi_diff] <= 1e-8,
        is_stochastic: false, se: 0.0, se_floor: SE_FLOOR, t_stat: 0.0, cohen_d: 0.0,
        id: "K05", vacuous_flags: vacuous_flags
      )
      criteria << {
        id: "K05", title: "Uji keunikan global 32-start & konveksitas ketat Spinu",
        status: k05_st,
        measured: format("multi_diff=%.2e, conv=%d/%d", uniq[:max_multi_diff], uniq[:convex_passed], uniq[:convex_total]),
        threshold: "<= 1e-10 & 100% convex"
      }

      # K06 (H1): BLOCK_ASYM (N=16, T=120) ||w_ERC - w*||_1 < ||w_GMV - w*||_1
      h1 = Metrics.paired_t_test(ba16[:rep_err_l1_gmv], ba16[:rep_err_l1_erc])
      k06_st = evaluate_criterion(
        condition_met: h1[:t_stat] >= Z_CRIT_BONF, partial_met: h1[:mean_diff] > 0.0,
        is_stochastic: true, se: h1[:se], se_floor: SE_FLOOR, t_stat: h1[:t_stat],
        cohen_d: h1[:cohen_d], id: "K06", vacuous_flags: vacuous_flags
      )
      hypotheses << {
        id: "H1_ERC_WeightStability",
        title: "ERC lebih stabil bobotnya dibanding GMV (BLOCK_ASYM N=16, T=120)",
        status: k06_st, measured: h1[:mean_diff], threshold: 0.0,
        se: h1[:se], t_stat: h1[:t_stat], cohen_d: h1[:cohen_d]
      }
      criteria << {
        id: "K06", title: "H1: Stabilitas bobot ERC vs GMV (BLOCK_ASYM N=16, T=120)",
        status: k06_st, measured: format("diff=%.4f", h1[:mean_diff]), threshold: "t >= 2.5758",
        se: h1[:se], se_floor: SE_FLOOR, t_stat: h1[:t_stat], cohen_d: h1[:cohen_d]
      }

      # K07 (H2): BLOCK_ASYM (N=16, T=120) rc_max_dev(ERC) < rc_max_dev(EW) & oos_var(ERC) < oos_var(EW)
      h2_rc = Metrics.paired_t_test(ba16[:rep_rc_dev_oos_ew], ba16[:rep_rc_dev_oos_erc])
      h2_var = Metrics.paired_t_test(ba16[:rep_oos_var_ew], ba16[:rep_oos_var_erc])
      h2_min_t = [h2_rc[:t_stat], h2_var[:t_stat]].min
      h2_min_se = [h2_rc[:se], h2_var[:se]].min
      h2_min_d = h2_rc[:t_stat] <= h2_var[:t_stat] ? h2_rc[:cohen_d] : h2_var[:cohen_d]
      k07_st = evaluate_criterion(
        condition_met: h2_min_t >= Z_CRIT_BONF, partial_met: h2_rc[:mean_diff] > 0.0,
        is_stochastic: true, se: h2_min_se, se_floor: SE_FLOOR, t_stat: h2_min_t,
        cohen_d: h2_min_d, id: "K07", vacuous_flags: vacuous_flags
      )
      hypotheses << {
        id: "H2_ERC_vs_EW_RiskAndVar",
        title: "ERC menurunkan konsentrasi risiko & varians OOS dibanding EW",
        status: k07_st, measured: h2_rc[:mean_diff], threshold: 0.0,
        se: h2_min_se, t_stat: h2_min_t, cohen_d: h2_min_d
      }
      criteria << {
        id: "K07", title: "H2: ERC menurunkan rc_max_dev & varians OOS vs EW",
        status: k07_st, measured: format("rc_diff=%.4f, min_t=%.2f", h2_rc[:mean_diff], h2_min_t),
        threshold: "min_t >= 2.5758",
        se: h2_min_se, se_floor: SE_FLOOR, t_stat: h2_min_t, cohen_d: h2_min_d
      }

      # K08 (H3): BLOCK_ASYM (N=8) ||w_ERC - w*||_1 & rc_max_dev shrink from T=60 to T=500
      ba8_60 = find_cell(cells, "BLOCK_ASYM", 8, 60)
      ba8_500 = find_cell(cells, "BLOCK_ASYM", 8, 500)
      two_sample = lambda do |a, b|
        m1 = Metrics.mean(a)
        m2 = Metrics.mean(b)
        s1 = Metrics.std_dev(a)
        s2 = Metrics.std_dev(b)
        se_v = Math.sqrt((s1 * s1) / a.length + (s2 * s2) / b.length)
        sd_p = Math.sqrt(0.5 * (s1 * s1 + s2 * s2))
        { mean_diff: m1 - m2, se: se_v, t_stat: (m1 - m2) / se_v, cohen_d: (m1 - m2) / sd_p }
      end
      h3_l1 = two_sample.call(ba8_60[:rep_err_l1_erc], ba8_500[:rep_err_l1_erc])
      h3_rc = two_sample.call(ba8_60[:rep_rc_dev_oos_erc], ba8_500[:rep_rc_dev_oos_erc])
      h3_min_t = [h3_l1[:t_stat], h3_rc[:t_stat]].min
      h3_min_se = [h3_l1[:se], h3_rc[:se]].min
      h3_min_d = h3_l1[:t_stat] <= h3_rc[:t_stat] ? h3_l1[:cohen_d] : h3_rc[:cohen_d]
      k08_st = evaluate_criterion(
        condition_met: h3_min_t >= Z_CRIT_BONF, partial_met: h3_l1[:mean_diff] > 0.0,
        is_stochastic: true, se: h3_min_se, se_floor: SE_FLOOR, t_stat: h3_min_t,
        cohen_d: h3_min_d, id: "K08", vacuous_flags: vacuous_flags
      )
      hypotheses << {
        id: "H3_SampleConsistency_T",
        title: "Konsistensi galat bobot & rc_dev ERC dari T=60 ke T=500 (N=8)",
        status: k08_st, measured: h3_l1[:mean_diff], threshold: 0.0,
        se: h3_min_se, t_stat: h3_min_t, cohen_d: h3_min_d
      }
      criteria << {
        id: "K08", title: "H3: Konsistensi galat sampel ERC (T=60 -> T=500, N=8)",
        status: k08_st, measured: format("l1_decay=%.4f, min_t=%.2f", h3_l1[:mean_diff], h3_min_t),
        threshold: "min_t >= 2.5758",
        se: h3_min_se, se_floor: SE_FLOOR, t_stat: h3_min_t, cohen_d: h3_min_d
      }

      # K09 (H4): BLOCK_ASYM (N=16, T=120) HHI(ERC) < HHI(GMV)
      h4 = Metrics.paired_t_test(ba16[:rep_hhi_gmv], ba16[:rep_hhi_erc])
      k09_st = evaluate_criterion(
        condition_met: h4[:t_stat] >= Z_CRIT_BONF, partial_met: h4[:mean_diff] > 0.0,
        is_stochastic: true, se: h4[:se], se_floor: SE_FLOOR, t_stat: h4[:t_stat],
        cohen_d: h4[:cohen_d], id: "K09", vacuous_flags: vacuous_flags
      )
      hypotheses << {
        id: "H4_Diversification_HHI",
        title: "Konsentrasi bobot HHI ERC lebih rendah dibanding GMV (N=16, T=120)",
        status: k09_st, measured: h4[:mean_diff], threshold: 0.0,
        se: h4[:se], t_stat: h4[:t_stat], cohen_d: h4[:cohen_d]
      }
      criteria << {
        id: "K09", title: "H4: Diversifikasi bobot HHI ERC < GMV (N=16, T=120)",
        status: k09_st, measured: format("hhi_diff=%.4f", h4[:mean_diff]), threshold: "t >= 2.5758",
        se: h4[:se], se_floor: SE_FLOOR, t_stat: h4[:t_stat], cohen_d: h4[:cohen_d]
      }

      # K10 (H5): Placebo ISO_PLB (N=8, T=250)
      iso8 = find_cell(cells, "ISO_PLB", 8, 250)
      sig_iso = Analytic.build_covariance("ISO_PLB", 8)
      w_iso_ew = Analytic.weights_ew(8)
      w_iso_erc = Solvers.solve_erc_newton(sig_iso)
      w_iso_gmv = Analytic.weights_gmv(sig_iso)
      iso_pop_err = [Analytic.linf_dist(w_iso_erc, w_iso_ew), Analytic.linf_dist(w_iso_gmv, w_iso_ew)].max
      iso_rel_vol = (iso8[:oos_vol_erc_mean] - iso8[:oos_vol_ew]).abs / iso8[:oos_vol_ew]
      k10_ok = iso_pop_err <= 1e-12 && iso8[:pop_rc_dev_erc] <= 1e-12 && iso_rel_vol <= 0.05
      h5_stat = Metrics.one_sample_t_test(iso8[:rep_err_l1_erc], 0.0)
      k10_st = evaluate_criterion(
        condition_met: k10_ok, partial_met: iso_pop_err <= 1e-9,
        is_stochastic: true, se: h5_stat[:se], se_floor: SE_FLOOR,
        t_stat: h5_stat[:t_stat], cohen_d: h5_stat[:cohen_d],
        id: "K10", vacuous_flags: vacuous_flags
      )
      hypotheses << {
        id: "H5_PlaceboIsotropic",
        title: "Kontrol negatif plasebo ISO_PLB (N=8, T=250)",
        status: k10_st, measured: iso_rel_vol, threshold: 0.05,
        se: h5_stat[:se], t_stat: h5_stat[:t_stat], cohen_d: h5_stat[:cohen_d]
      }
      criteria << {
        id: "K10", title: "H5: Kontrol negatif plasebo ISO_PLB (N=8, T=250)",
        status: k10_st, measured: format("pop_err=%.2e, rel_vol=%.5f", iso_pop_err, iso_rel_vol),
        threshold: "pop_err <= 1e-12 & rel_vol <= 0.05",
        se: h5_stat[:se], se_floor: SE_FLOOR, t_stat: h5_stat[:t_stat], cohen_d: h5_stat[:cohen_d]
      }

      # K11: All 36 cells complete & finite
      k11_ok = cells.length == 36 && cells.all? do |c|
        c[:err_l1_erc_mean].finite? && c[:err_l1_gmv_mean].finite? && c[:oos_vol_erc_mean].finite?
      end
      k11_st = evaluate_criterion(
        condition_met: k11_ok, partial_met: false, is_stochastic: false,
        se: 0.0, se_floor: SE_FLOOR, t_stat: 0.0, cohen_d: 0.0,
        id: "K11", vacuous_flags: vacuous_flags
      )
      criteria << {
        id: "K11", title: "Peta lengkap 36 sel (N, T) & struktur bebas NaN/Inf",
        status: k11_st, measured: "#{cells.length}/36 finite", threshold: "36/36 finite"
      }

      # K12: Vacuous detector tested
      k12_st = evaluate_criterion(
        condition_met: vacuous_detector_ok, partial_met: false, is_stochastic: false,
        se: 0.0, se_floor: SE_FLOOR, t_stat: 0.0, cohen_d: 0.0,
        id: "K12", vacuous_flags: vacuous_flags
      )
      criteria << {
        id: "K12", title: "Detektor hampa teruji (se < se_floor, |t| > 1e3, |d| > 50)",
        status: k12_st, measured: vacuous_detector_ok ? "3/3 triggers detected" : "failed",
        threshold: "3/3 triggers detected"
      }

      # K13: Multi-worker parity
      k13_st = evaluate_criterion(
        condition_met: parity_ok, partial_met: false, is_stochastic: false,
        se: 0.0, se_floor: SE_FLOOR, t_stat: 0.0, cohen_d: 0.0,
        id: "K13", vacuous_flags: vacuous_flags
      )
      criteria << {
        id: "K13", title: "Paritas deterministik multi-worker (1/2/4/8)",
        status: k13_st, measured: parity_ok ? "bit-identical" : "mismatch",
        threshold: "bit-identical checksum"
      }

      # K14: Schema & standard completeness
      k14_st = evaluate_criterion(
        condition_met: schema_ok, partial_met: false, is_stochastic: false,
        se: 0.0, se_floor: SE_FLOOR, t_stat: 0.0, cohen_d: 0.0,
        id: "K14", vacuous_flags: vacuous_flags
      )
      criteria << {
        id: "K14", title: "Kelengkapan skema results.json & kepatuhan standar Ruby",
        status: k14_st, measured: schema_ok ? "complete" : "incomplete",
        threshold: "QNT-11..17 & RB-01..07"
      }

      summary = {
        total: criteria.length,
        tercapai: criteria.count { |c| c[:status] == "tercapai" },
        sebagian: criteria.count { |c| c[:status] == "sebagian" },
        belum_tercapai: criteria.count { |c| c[:status] == "belum tercapai" },
        hampa: criteria.count { |c| c[:status] == "hampa" },
        belum_diketahui: criteria.count { |c| c[:status] == "belum diketahui" }
      }

      {
        anchors: anchors,
        hypotheses: hypotheses,
        criteria_summary: summary,
        criteria: criteria,
        vacuous_flags: vacuous_flags,
        uniqueness: uniq
      }
    end
  end
end
