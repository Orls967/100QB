# frozen_string_literal: true

module EranosCredibility
  module Stats
    Z_CRIT_BONF = 3.290527 # m = 10, alpha = 0.01 two-sided

    def self.evaluate_unique_and_hypotheses(results, placebo)
      # U1: c = 1.00 (index 3) is minimum MSE among 7 multipliers on F1 and F2
      u1_by_fam = {}
      %i[f1 f2].each do |fam|
        sub = results.select { |r| r[:family] == fam }
        c_means = Array.new(Grid::C_MULTS.length) do |ci|
          sub.sum { |r| r[:c_means][ci] } / sub.length.to_f
        end
        min_idx = c_means.each_with_index.min_by { |v, _| v }.last
        u1_by_fam[fam] = {
          c_means: c_means,
          min_c: Grid::C_MULTS[min_idx],
          is_c1_min: min_idx == 3
        }
      end
      u1_pass = u1_by_fam[:f1][:is_c1_min] && u1_by_fam[:f2][:is_c1_min]

      # U2: on F3, oracle linear credibility MSE > Bayes quadrature MSE significantly
      f3_sub = results.select { |r| r[:family] == :f3 }
      f3_diffs = f3_sub.map { |r| r[:diff_or_bayes] }
      m_u2, se_u2 = Special.mean_se(f3_diffs)
      t_u2 = m_u2 / se_u2
      u2_hampa = t_u2.abs > 1e3
      u2_pass = t_u2 > Z_CRIT_BONF

      # U3: estimated/oracle MSE ratio decreases from I=10 to I=200
      u3_by_fam = {}
      Grid::FAMILIES.each do |fam|
        r10 = results.select { |r| r[:family] == fam && r[:i_cnt] == 10 }
        r200 = results.select { |r| r[:family] == fam && r[:i_cnt] == 200 }
        m10 = r10.sum { |r| r[:est_oracle_ratio] } / r10.length.to_f
        m200 = r200.sum { |r| r[:est_oracle_ratio] } / r200.length.to_f
        u3_by_fam[fam] = { ratio_i10: m10, ratio_i200: m200, drops: m10 > m200 }
      end
      u3_pass = Grid::FAMILIES.all? { |fam| u3_by_fam[fam][:drops] }

      # H1: ratio at I=10 > ratio at I=200 across all families
      h1_pass = u3_pass

      # H2: at CV(w)=1.5 on F1, unweighted Buhlmann MSE >= 5% higher than Buhlmann-Straub
      f1_cv15 = results.select { |r| r[:family] == :f1 && (r[:cv_w] - 1.5).abs < 1e-9 }
      m_bs_15 = f1_cv15.sum { |r| r[:mse_est] } / f1_cv15.length.to_f
      m_uw_15 = f1_cv15.sum { |r| r[:mse_unweighted] } / f1_cv15.length.to_f
      h2_pct = m_bs_15 > 1e-12 ? ((m_uw_15 - m_bs_15) / m_bs_15 * 100.0) : 0.0
      _, se_h2, t_h2, d_h2 = Special.paired_t_and_d(
        f1_cv15.map { |r| r[:mse_est] },
        f1_cv15.map { |r| r[:mse_unweighted] }
      )
      h2_pass = h2_pct >= 5.0 && t_h2 > Z_CRIT_BONF

      # H3: on F3, oracle linear credibility MSE >= 2% higher than Bayes quadrature
      m_or_f3 = f3_sub.sum { |r| r[:mse_oracle] } / f3_sub.length.to_f
      m_bay_f3 = f3_sub.sum { |r| r[:mse_bayes] } / f3_sub.length.to_f
      h3_pct = m_bay_f3 > 1e-12 ? ((m_or_f3 - m_bay_f3) / m_bay_f3 * 100.0) : 0.0
      _, se_h3, t_h3, d_h3 = Special.paired_t_and_d(
        f3_sub.map { |r| r[:mse_bayes] },
        f3_sub.map { |r| r[:mse_oracle] }
      )
      h3_pass = h3_pct >= 2.0 && t_h3 > Z_CRIT_BONF

      placebo_ok = placebo[:t_a_raw].abs <= Z_CRIT_BONF && placebo[:t_mse_diff].abs <= Z_CRIT_BONF

      {
        z_crit_bonf: Z_CRIT_BONF,
        m_tests: 10,
        u1: { pass: u1_pass, details: u1_by_fam },
        u2: { pass: u2_pass, mean_diff: m_u2, se: se_u2, t_stat: t_u2, hampa: u2_hampa },
        u3: { pass: u3_pass, details: u3_by_fam },
        h1: { pass: h1_pass, details: u3_by_fam },
        h2: { pass: h2_pass, rel_pct: h2_pct, se: se_h2, t_stat: t_h2, cohens_d: d_h2 },
        h3: { pass: h3_pass, rel_pct: h3_pct, se: se_h3, t_stat: t_h3, cohens_d: d_h3 },
        placebo_ok: placebo_ok
      }
    end
  end
end
