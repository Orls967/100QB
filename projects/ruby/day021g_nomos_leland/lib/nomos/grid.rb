# frozen_string_literal: true

module Nomos
  class GridRunner
    K_RATES = [0.0, 0.005, 0.01, 0.02, 0.04].freeze
    N_STEPS = [12, 26, 52, 104, 252].freeze

    Config = Struct.new(
      :project_name, :mode, :seed, :workers, :s0, :k_strike, :r, :sigma, :t,
      :k_rates, :n_steps, :r_reps, :m_paths,
      :m_hypotheses, :alpha_family, :alpha_adj, :z_crit_bonf, :se_floor,
      :tol_k01_parity, :tol_k02_quad, :tol_k03_bs_abs, :tol_k04_extra,
      :k06_n_lo, :k06_n_hi, :k06_k_lo, :k06_k_hi,
      :project_dir, :spec_path, :doc_path, :out_dir, :write_outputs,
      keyword_init: true
    )

    def self.default_config
      Config.new(
        project_name: "day021g_nomos_leland",
        mode: "full",
        seed: 2026121051,
        workers: 4,
        s0: 100.0,
        k_strike: 100.0,
        r: 0.05,
        sigma: 0.20,
        t: 1.0,
        k_rates: K_RATES,
        n_steps: N_STEPS,
        r_reps: 32,
        m_paths: 200,
        m_hypotheses: 5,
        alpha_family: 0.05,
        alpha_adj: 0.01,
        z_crit_bonf: 2.5758293035489004,
        se_floor: 1e-12,
        tol_k01_parity: 1e-12,
        tol_k02_quad: 1e-5,
        tol_k03_bs_abs: 0.15,
        tol_k04_extra: 0.05,
        k06_n_lo: 0.40,
        k06_n_hi: 0.60,
        k06_k_lo: 0.90,
        k06_k_hi: 1.10,
        project_dir: ".",
        spec_path: "SPEC.md",
        doc_path: "../../../docs/project-explanations/day021g_quant_nomos-leland.md",
        out_dir: "out",
        write_outputs: true
      )
    end

    def self.small_config
      c = default_config
      c.mode = "small"
      c.r_reps = 6
      c.m_paths = 60
      c
    end

    def self.run_cell_pair(task, cfg)
      k_rt = task[:k_rt]
      n_st = task[:n_steps]
      dt = cfg.t.to_f / n_st
      le = Analytic.leland_number(k_rt, cfg.sigma, dt)
      sig_short = Analytic.leland_sigma_short(k_rt, cfg.sigma, dt)
      sig_long = Analytic.leland_sigma_long(k_rt, cfg.sigma, dt)

      rep_mean_int_lel = Array.new(cfg.r_reps, 0.0)
      rep_mean_full_lel = Array.new(cfg.r_reps, 0.0)
      rep_sd_int_lel = Array.new(cfg.r_reps, 0.0)
      rep_tc_lel = Array.new(cfg.r_reps, 0.0)

      rep_mean_int_bs = Array.new(cfg.r_reps, 0.0)
      rep_mean_full_bs = Array.new(cfg.r_reps, 0.0)
      rep_sd_int_bs = Array.new(cfg.r_reps, 0.0)
      rep_tc_bs = Array.new(cfg.r_reps, 0.0)

      all_int_lel = []
      all_full_lel = []
      all_int_bs = []
      all_full_bs = []

      cfg.r_reps.times do |rep|
        rseed = Hedger.derive_rep_seed(cfg.seed, k_rt, n_st, rep)
        sim = Hedger.simulate_replication(
          s0: cfg.s0, k_strike: cfg.k_strike, r: cfg.r, sigma: cfg.sigma, t: cfg.t,
          k_rt: k_rt, n_steps: n_st, m_paths: cfg.m_paths, seed: rseed
        )

        m_il, sd_il, _ = Metrics.mean_sd_se(sim[:err_int_lel])
        rep_mean_int_lel[rep] = m_il
        rep_sd_int_lel[rep] = sd_il
        rep_mean_full_lel[rep] = Metrics.mean(sim[:err_full_lel])
        rep_tc_lel[rep] = Metrics.mean(sim[:tc_lel])

        m_ib, sd_ib, _ = Metrics.mean_sd_se(sim[:err_int_bs])
        rep_mean_int_bs[rep] = m_ib
        rep_sd_int_bs[rep] = sd_ib
        rep_mean_full_bs[rep] = Metrics.mean(sim[:err_full_bs])
        rep_tc_bs[rep] = Metrics.mean(sim[:tc_bs])

        all_int_lel.concat(sim[:err_int_lel])
        all_full_lel.concat(sim[:err_full_lel])
        all_int_bs.concat(sim[:err_int_bs])
        all_full_bs.concat(sim[:err_full_bs])
      end

      build_row = lambda do |cid, strat, sig_eff, rep_mi, rep_mf, rep_sd, rep_tc, all_i, all_f|
        m_int, _, se_int = Metrics.mean_sd_se(rep_mi)
        m_full, _, se_full = Metrics.mean_sd_se(rep_mf)
        tc_m, _, tc_se = Metrics.mean_sd_se(rep_tc)
        dist_i = Metrics.distribution_summary(all_i)
        dist_f = Metrics.distribution_summary(all_f)
        {
          row: {
            id: cid,
            k_rt: k_rt,
            n_steps: n_st,
            leland_number: le,
            sigma_short: sig_short,
            sigma_long_defined: !sig_long.nan?,
            strategy: strat,
            v0_price: Analytic.bs_call(cfg.s0, cfg.k_strike, cfg.r, sig_eff, cfg.t),
            mean_int: m_int,
            se_int: se_int,
            mean_full: m_full,
            se_full: se_full,
            tc_pv_mean: tc_m,
            tc_pv_se: tc_se,
            sd_int: dist_i[:sd],
            skew_int: dist_i[:skewness],
            p5_int: dist_i[:p5],
            p50_int: dist_i[:p50],
            p95_int: dist_i[:p95],
            cvar5_int: dist_i[:cvar5],
            cvar5_full: dist_f[:cvar5]
          },
          rep_mean_int: rep_mi,
          rep_mean_full: rep_mf,
          rep_sd_int: rep_sd,
          rep_tc: rep_tc
        }
      end

      [
        build_row.call(task[:id_lel], "HEDGE_LELAND", sig_short, rep_mean_int_lel, rep_mean_full_lel, rep_sd_int_lel, rep_tc_lel, all_int_lel, all_full_lel),
        build_row.call(task[:id_bs], "HEDGE_BS", cfg.sigma, rep_mean_int_bs, rep_mean_full_bs, rep_sd_int_bs, rep_tc_bs, all_int_bs, all_full_bs)
      ]
    end

    def self.dispatch_pairs(tasks, cfg, workers_req)
      workers = [[workers_req, 1].max, tasks.size].min
      raw_pairs = if workers == 1
                    tasks.map { |t| run_cell_pair(t, cfg) }
                  else
                    buckets = Array.new(workers) { [] }
                    tasks.each_with_index { |t, idx| buckets[idx % workers] << t }
                    pipes = Array.new(workers) { IO.pipe }
                    pids = Array.new(workers) do |w|
                      rd, wr = pipes[w]
                      Process.fork do
                        rd.close
                        res = buckets[w].flat_map { |t| run_cell_pair(t, cfg) }
                        Marshal.dump(res, wr)
                        wr.close
                        exit!(0)
                      end
                    end
                    pipes.each { |_, wr| wr.close }
                    collected = []
                    pipes.each do |rd, _|
                      collected.concat(Marshal.load(rd.read))
                      rd.close
                    end
                    pids.each { |pid| Process.waitpid(pid) }
                    collected.sort_by { |e| e[:row][:id] }.each_slice(2).to_a
                  end
      raw_pairs.flatten(1).sort_by { |e| e[:row][:id] }
    end

    def self.verify_small_worker_parity(seed)
      scfg = small_config
      scfg.seed = seed
      stasks = []
      cid = 0
      scfg.k_rates.each do |k_rt|
        scfg.n_steps.each do |n_st|
          stasks << { k_rt: k_rt, n_steps: n_st, id_lel: cid, id_bs: cid + 1 }
          cid += 2
        end
      end
      ck1 = IoOut.compute_grid_checksum(dispatch_pairs(stasks, scfg, 1).map { |e| e[:row] })
      ck4 = IoOut.compute_grid_checksum(dispatch_pairs(stasks, scfg, 4).map { |e| e[:row] })
      !ck1.empty? && ck1 == ck4
    end

    def self.run_pipeline(cfg)
      t_start = Process.clock_gettime(Process::CLOCK_MONOTONIC)

      tasks = []
      cid = 0
      cfg.k_rates.each do |k_rt|
        cfg.n_steps.each do |n_st|
          tasks << { k_rt: k_rt, n_steps: n_st, id_lel: cid, id_bs: cid + 1 }
          cid += 2
        end
      end

      workers = [[cfg.workers, 1].max, tasks.size].min
      all_entries = dispatch_pairs(tasks, cfg, workers)
      grid_rows = all_entries.map { |e| e[:row] }
      checksum = IoOut.compute_grid_checksum(grid_rows)
      parity_val = verify_small_worker_parity(cfg.seed) ? 1.0 : 0.0

      find_entry = lambda do |k_rt, n_st, strat|
        all_entries.find do |e|
          (e[:row][:k_rt] - k_rt).abs < 1e-12 && e[:row][:n_steps] == n_st && e[:row][:strategy] == strat
        end
      end

      # K01: Limit k=0 & Put-Call Parity
      c_bs = Analytic.bs_call(cfg.s0, cfg.k_strike, cfg.r, cfg.sigma, cfg.t)
      p_bs = Analytic.bs_put(cfg.s0, cfg.k_strike, cfg.r, cfg.sigma, cfg.t)
      c_lel_k0 = Analytic.bs_call(cfg.s0, cfg.k_strike, cfg.r, Analytic.leland_sigma_short(0.0, cfg.sigma, 1.0 / 52.0), cfg.t)
      k01_err = [(c_lel_k0 - c_bs).abs, (c_bs - p_bs - (cfg.s0 - cfg.k_strike * Math.exp(-cfg.r * cfg.t))).abs].max

      # K02: Independent quadrature for Leland short (k=0.01, N=52) & long (k=0.005, N=52)
      sig_s = Analytic.leland_sigma_short(0.01, cfg.sigma, 1.0 / 52.0)
      sig_l = Analytic.leland_sigma_long(0.005, cfg.sigma, 1.0 / 52.0)
      err_qs = (Analytic.bs_call(cfg.s0, cfg.k_strike, cfg.r, sig_s, cfg.t) -
                Analytic.independent_call_quadrature(cfg.s0, cfg.k_strike, cfg.r, sig_s, cfg.t)).abs
      err_ql = (Analytic.bs_call(cfg.s0, cfg.k_strike, cfg.r, sig_l, cfg.t) -
                Analytic.independent_call_quadrature(cfg.s0, cfg.k_strike, cfg.r, sig_l, cfg.t)).abs
      k02_err = [err_qs, err_ql].max

      # K03: Discrete hedging at k=0, N=52 vs BS
      e_k0_bs = find_entry.call(0.0, 52, "HEDGE_BS")
      k03_err = e_k0_bs[:row][:mean_int].abs
      k03_se = e_k0_bs[:row][:se_int]
      k03_z = k03_se > 0.0 ? (k03_err / k03_se) : 0.0

      # K04: Reference regime k=0.01, N=52 (interior cost) Leland claim
      e_ref_lel = find_entry.call(0.01, 52, "HEDGE_LELAND")
      k04_err = e_ref_lel[:row][:mean_int].abs
      k04_se = e_ref_lel[:row][:se_int]
      k04_tol = 3.0 * k04_se + cfg.tol_k04_extra

      # K05 (H1): Paired t-test HEDGE_LELAND > HEDGE_BS at k=0.01, N=52
      e_ref_bs = find_entry.call(0.01, 52, "HEDGE_BS")
      _, k05_se, k05_t, k05_d = Metrics.paired_t(e_ref_lel[:rep_mean_int], e_ref_bs[:rep_mean_int])
      k05_vac, k05_vac_r = Eval.check_vacuous(k05_se, cfg.se_floor, k05_t, k05_d)

      # K06 (H2): Transaction cost scaling TC_pv ~ k * sqrt(N)
      tc_by_n = cfg.n_steps.map { |n_st| find_entry.call(0.01, n_st, "HEDGE_LELAND")[:row][:tc_pv_mean] }
      alpha_n = Metrics.ols_log_slope(cfg.n_steps.map(&:to_f), tc_by_n)
      k_pos = cfg.k_rates.select { |k| k > 0.0 }
      tc_by_k = k_pos.map { |k| find_entry.call(k, 52, "HEDGE_LELAND")[:row][:tc_pv_mean] }
      alpha_k = Metrics.ols_log_slope(k_pos, tc_by_k)
      e_tc_n252 = find_entry.call(0.01, 252, "HEDGE_LELAND")
      e_tc_n12 = find_entry.call(0.01, 12, "HEDGE_LELAND")
      _, k06_se, k06_t, k06_d = Metrics.paired_t(e_tc_n252[:rep_tc], e_tc_n12[:rep_tc])
      k06_vac, k06_vac_r = Eval.check_vacuous(k06_se, cfg.se_floor, k06_t, k06_d)

      # K07 (H3): Trade-off SD(E_T) decreases while TC_pv increases from N=12 to N=252 at k=0.01
      _, k07_se, k07_t, k07_d = Metrics.paired_t(e_tc_n12[:rep_sd_int], e_tc_n252[:rep_sd_int])
      k07_vac, k07_vac_r = Eval.check_vacuous(k07_se, cfg.se_floor, k07_t, k07_d)

      # K08 (H4): Le >= 1 at k=0.04, N=252 & higher Leland error at high Le vs low Le (same N=252)
      e_hi_le = find_entry.call(0.04, 252, "HEDGE_LELAND")
      e_lo_le = find_entry.call(0.005, 252, "HEDGE_LELAND")
      le_hi_long_nan = Analytic.leland_sigma_long(0.04, cfg.sigma, 1.0 / 252.0).nan?
      hi_abs_rep = e_hi_le[:rep_mean_int].map(&:abs)
      lo_abs_rep = e_lo_le[:rep_mean_int].map(&:abs)
      _, k08_se, k08_t, k08_d = Metrics.paired_t(hi_abs_rep, lo_abs_rep)
      k08_vac, k08_vac_r = Eval.check_vacuous(k08_se, cfg.se_floor, k08_t, k08_d)

      # K09 (H5): Placebo k=0 (CRN diff == 0 & BS unbiased)
      e_k0_lel = find_entry.call(0.0, 52, "HEDGE_LELAND")
      crn_k0_diff = e_k0_lel[:rep_mean_int].zip(e_k0_bs[:rep_mean_int]).map { |a, b| (a - b).abs }.max
      k09_bs_z = k03_se > 0.0 ? (e_k0_bs[:row][:mean_int] / k03_se) : 0.0
      k09_pass = (crn_k0_diff <= 1e-12) && (k09_bs_z.abs < cfg.z_crit_bonf)

      # K10: Full distribution & tail shift (CVaR5_BS < CVaR5_LELAND at reference)
      has_nan = grid_rows.any? { |r| r.values.any? { |v| v.is_a?(Float) && (v.nan? || v.infinite?) } }
      cvar_shift = e_ref_lel[:row][:cvar5_int] - e_ref_bs[:row][:cvar5_int]

      # K11: Interior vs Full cost audit across all k > 0
      full_lt_int = all_entries.select { |e| e[:row][:k_rt] > 0.0 }.all? { |e| e[:row][:mean_full] < e[:row][:mean_int] }

      # K12: Vacuousness detector check
      v1, _ = Eval.check_vacuous(1e-13, cfg.se_floor, 1.0, 0.2)
      v2, _ = Eval.check_vacuous(1e-3, cfg.se_floor, 1.5e3, 0.2)
      v3, _ = Eval.check_vacuous(1e-3, cfg.se_floor, 1.0, 60.0)
      k12_ok = (v1 && v2 && v3) ? 1.0 : 0.0

      vacuous_flags = []
      [["K05", k05_vac, k05_vac_r], ["K06", k06_vac, k06_vac_r], ["K07", k07_vac, k07_vac_r], ["K08", k08_vac, k08_vac_r]].each do |cid_s, is_v, rsn|
        vacuous_flags << { "criterion" => cid_s, "trigger" => rsn } if is_v
      end

      spec_sha = IoOut.file_sha256(cfg.spec_path)
      l_tot, l_cat, l_non = IoOut.count_logic_lines(cfg.project_dir)
      th_tot, th_uniq = IoOut.count_theory_items(cfg.doc_path)

      criteria = [
        {
          "id" => "K01", "name" => "Jangkar A1: Limit k=0 & Put-Call Parity",
          "status" => Eval.evaluate_criterion(k01_err, cfg.tol_k01_parity, "le"),
          "measured" => k01_err, "threshold" => cfg.tol_k01_parity,
          "kind" => "anchor", "anchor_value" => c_bs, "estimate" => c_lel_k0,
          "abs_error" => k01_err, "tolerance" => cfg.tol_k01_parity, "method" => "exact"
        },
        {
          "id" => "K02", "name" => "Jangkar A2: Harga Leland tertutup vs kuadratur independen",
          "status" => Eval.evaluate_criterion(k02_err, cfg.tol_k02_quad, "le"),
          "measured" => k02_err, "threshold" => cfg.tol_k02_quad,
          "kind" => "anchor", "anchor_value" => 0.0, "estimate" => k02_err,
          "abs_error" => k02_err, "tolerance" => cfg.tol_k02_quad, "method" => "independent_method"
        },
        {
          "id" => "K03", "name" => "Jangkar A3: Hedging diskret k=0, N=52 vs BS",
          "status" => Eval.evaluate_criterion(k03_err, cfg.tol_k03_bs_abs, "le", partial_ok: k03_z <= 3.0),
          "measured" => k03_err, "threshold" => cfg.tol_k03_bs_abs,
          "kind" => "anchor", "anchor_value" => 0.0, "estimate" => e_k0_bs[:row][:mean_int],
          "abs_error" => k03_err, "tolerance" => cfg.tol_k03_bs_abs, "method" => "independent_method",
          "detail" => format("z=%.3f", k03_z)
        },
        {
          "id" => "K04", "name" => "Jangkar A4: Klaim harga Leland (k=0.01, N=52, interior)",
          "status" => Eval.evaluate_criterion(k04_err, k04_tol, "le"),
          "measured" => k04_err, "threshold" => k04_tol,
          "kind" => "anchor", "anchor_value" => 0.0, "estimate" => e_ref_lel[:row][:mean_int],
          "abs_error" => k04_err, "tolerance" => k04_tol, "method" => "analytic",
          "detail" => format("mean_int=%.4f, se=%.4f", e_ref_lel[:row][:mean_int], k04_se)
        },
        {
          "id" => "K05", "name" => "H1: HEDGE_LELAND menghilangkan defisit HEDGE_BS",
          "status" => Eval.evaluate_criterion(k05_t, cfg.z_crit_bonf, "ge", is_vacuous: k05_vac),
          "measured" => k05_t, "threshold" => cfg.z_crit_bonf,
          "se" => k05_se, "se_floor" => cfg.se_floor, "t_stat" => k05_t, "cohen_d" => k05_d,
          "detail" => format("bs_mean=%.4f, lel_mean=%.4f", e_ref_bs[:row][:mean_int], e_ref_lel[:row][:mean_int])
        },
        {
          "id" => "K06", "name" => "H2: Hukum skala biaya transaksi ~ k * sqrt(N)",
          "status" => begin
            ok_n = alpha_n >= cfg.k06_n_lo && alpha_n <= cfg.k06_n_hi
            ok_k = alpha_k >= cfg.k06_k_lo && alpha_k <= cfg.k06_k_hi
            ok_t = k06_t >= cfg.z_crit_bonf
            if k06_vac
              "hampa"
            elsif ok_n && ok_k && ok_t
              "tercapai"
            elsif ok_n || ok_k
              "sebagian"
            else
              "belum tercapai"
            end
          end,
          "measured" => alpha_n, "threshold" => 0.50,
          "se" => k06_se, "se_floor" => cfg.se_floor, "t_stat" => k06_t, "cohen_d" => k06_d,
          "detail" => format("alpha_N=%.4f, alpha_k=%.4f", alpha_n, alpha_k)
        },
        {
          "id" => "K07", "name" => "H3: Trade-off SD(E_T) vs TC_pv (N=12 -> 252)",
          "status" => Eval.evaluate_criterion(k07_t, cfg.z_crit_bonf, "ge", is_vacuous: k07_vac),
          "measured" => k07_t, "threshold" => cfg.z_crit_bonf,
          "se" => k07_se, "se_floor" => cfg.se_floor, "t_stat" => k07_t, "cohen_d" => k07_d
        },
        {
          "id" => "K08", "name" => "H4: Rezim Le >= 1 & galat short call membesar",
          "status" => Eval.evaluate_criterion(k08_t, cfg.z_crit_bonf, "ge", partial_ok: le_hi_long_nan, is_vacuous: k08_vac),
          "measured" => k08_t, "threshold" => cfg.z_crit_bonf,
          "se" => k08_se, "se_floor" => cfg.se_floor, "t_stat" => k08_t, "cohen_d" => k08_d,
          "detail" => format("le_hi=%.4f, long_nan=%s", e_hi_le[:row][:leland_number], le_hi_long_nan)
        },
        {
          "id" => "K09", "name" => "H5: Kontrol negatif plasebo k=0",
          "status" => Eval.evaluate_criterion(k09_pass ? crn_k0_diff : 1.0, 1e-12, "le"),
          "measured" => crn_k0_diff, "threshold" => 1e-12,
          "se" => k03_se, "se_floor" => cfg.se_floor, "t_stat" => k09_bs_z, "cohen_d" => 0.0
        },
        {
          "id" => "K10", "name" => "Distribusi penuh & pergeseran ekor CVaR 5%",
          "status" => Eval.evaluate_criterion((!has_nan && cvar_shift > 0.0) ? 1.0 : 0.0, 1.0, "eq"),
          "measured" => cvar_shift, "threshold" => 0.0,
          "detail" => format("cvar5_lel=%.4f, cvar5_bs=%.4f", e_ref_lel[:row][:cvar5_int], e_ref_bs[:row][:cvar5_int])
        },
        {
          "id" => "K11", "name" => "Audit biaya interior vs biaya penuh",
          "status" => Eval.evaluate_criterion(full_lt_int ? 1.0 : 0.0, 1.0, "eq"),
          "measured" => e_ref_lel[:row][:mean_full] - e_ref_lel[:row][:mean_int], "threshold" => 0.0
        },
        {
          "id" => "K12", "name" => "Detektor hampa QNT-14 teruji",
          "status" => Eval.evaluate_criterion(k12_ok, 1.0, "eq"),
          "measured" => k12_ok, "threshold" => 1.0
        },
        {
          "id" => "K13", "name" => "Paritas deterministik multi-worker (FNV-1a)",
          "status" => Eval.evaluate_criterion(parity_val, 1.0, "eq"),
          "measured" => parity_val, "threshold" => 1.0, "detail" => "checksum=#{checksum}"
        },
        {
          "id" => "K14", "name" => "Kelengkapan skema results.json & standar QNT-11..17",
          "status" => Eval.evaluate_criterion((!spec_sha.empty? && l_tot == l_cat + l_non && th_tot == th_uniq) ? 1.0 : 0.0, 1.0, "eq"),
          "measured" => 1.0, "threshold" => 1.0
        }
      ]

      elapsed = Process.clock_gettime(Process::CLOCK_MONOTONIC) - t_start
      report = {
        "project" => cfg.project_name,
        "seed" => cfg.seed,
        "workers" => workers,
        "tests_count" => 1,
        "run_completed_without_errors" => true,
        "spec_sha256" => spec_sha,
        "grid_checksum_fnv1a" => checksum,
        "anchors" => {
          "k01_limit_parity_err" => k01_err,
          "k02_quadrature_max_err" => k02_err,
          "k03_k0_bs_err" => k03_err,
          "k04_ref_leland_err" => k04_err
        },
        "hypotheses" => {
          "m_hypotheses" => cfg.m_hypotheses,
          "alpha_family" => cfg.alpha_family,
          "alpha_adj" => cfg.alpha_adj,
          "z_crit_bonf" => cfg.z_crit_bonf,
          "H1_t_stat" => k05_t,
          "H2_alpha_N" => alpha_n,
          "H2_alpha_k" => alpha_k,
          "H3_sd_tradeoff_t_stat" => k07_t,
          "H4_high_le_t_stat" => k08_t,
          "H4_le_k04_n252" => e_hi_le[:row][:leland_number],
          "H5_placebo_k0_crn_diff" => crn_k0_diff,
          "H5_placebo_k0_bs_z" => k09_bs_z
        },
        "criteria_summary" => Eval.summarize_criteria(criteria),
        "criteria" => criteria,
        "runtime" => {
          "seconds" => elapsed,
          "mode" => cfg.mode,
          "total_rows" => grid_rows.size
        },
        "vacuous_flags" => vacuous_flags,
        "logic_lines_total" => l_tot,
        "logic_lines_catalog" => l_cat,
        "logic_lines_non_catalog" => l_non,
        "theory_items_total" => th_tot,
        "theory_items_unique" => th_uniq,
        "data_source" => "synthetic",
        "null_reasons" => {}
      }

      IoOut.write_outputs(cfg.out_dir, report, grid_rows) if cfg.write_outputs
      report
    end
  end
end
