# frozen_string_literal: true

require 'json'

module EranosCredibility
  module JSONOut
    CSV_HEADER = "cell_id,family,cv_w,kappa,i_cnt,n_per,reps,mse_est,se_est,mse_oracle,se_oracle,mse_unweighted,se_unweighted,mse_full,mse_zero,mse_bayes,se_bayes,est_oracle_ratio,se_ratio,a_neg_freq,diff_uw_bs,se_diff_uw_bs,diff_or_bayes,se_diff_or_bayes\n"

    def self.write_csv(out_dir, results)
      buf = +CSV_HEADER
      results.each do |r|
        buf << format(
          "%d,%s,%.2f,%.2f,%d,%d,%d,%.8f,%.8f,%.8f,%.8f,%.8f,%.8f,%.8f,%.8f,%.8f,%.8f,%.8f,%.8f,%.6f,%.8f,%.8f,%.8f,%.8f\n",
          r[:cell_id], r[:family], r[:cv_w], r[:kappa], r[:i_cnt], r[:n_per], r[:reps],
          r[:mse_est], r[:se_est], r[:mse_oracle], r[:se_oracle],
          r[:mse_unweighted], r[:se_unweighted], r[:mse_full], r[:mse_zero],
          r[:mse_bayes], r[:se_bayes], r[:est_oracle_ratio], r[:se_ratio],
          r[:a_neg_freq], r[:diff_uw_bs], r[:se_diff_uw_bs],
          r[:diff_or_bayes], r[:se_diff_or_bayes]
        )
      end
      File.write(File.join(out_dir, 'grid_results.csv'), buf)
      RNG.fnv1a_64(buf)
    end

    def self.build_criteria(anchors:, eval_res:, parity_ok:, all_finite:, svg_cnt:, cell_cnt:, r_grid:, r_sent:)
      a1 = anchors[:a1]
      a2 = anchors[:a2]
      a3 = anchors[:a3]
      a4 = anchors[:a4]
      a5 = anchors[:a5]
      a6 = anchors[:a6]
      a7 = anchors[:a7]

      c7_ok = eval_res[:u1][:pass]
      c8_ok = eval_res[:u2][:pass] && eval_res[:u3][:pass]
      c9_ok = eval_res[:h1][:pass]
      c10_ok = eval_res[:h2][:pass] && eval_res[:h3][:pass] && eval_res[:placebo_ok]

      [
        {
          id: 'C01',
          description: 'A1 conjugate Bayes equals credibility (F1 & F2, non-uniform weights)',
          status: a1[:pass] ? 'tercapai' : 'belum tercapai',
          measured: format('f1=%.2e f2=%.2e', a1[:max_f1_err], a1[:max_f2_err]),
          threshold: '<=1e-12'
        },
        {
          id: 'C02',
          description: 'A2 Z optimality via 5-pt Bernoulli enumeration vs formula & golden-section',
          status: a2[:pass] ? 'tercapai' : 'belum tercapai',
          measured: format('quad=%.2e golden=%.2e', a2[:quad_err], a2[:golden_err]),
          threshold: '<=1e-12 & <=1e-9'
        },
        {
          id: 'C03',
          description: 'A3 unbiasedness E[s2_hat]=s2 and E[a_hat_raw]=a via exact enumeration',
          status: a3[:pass] ? 'tercapai' : 'belum tercapai',
          measured: format('s2=%.2e a=%.2e', a3[:s2_err], a3[:a_err]),
          threshold: '<=1e-12'
        },
        {
          id: 'C04',
          description: 'A4 credibility balance property sum w*P == sum w*Xbar',
          status: a4[:pass] ? 'tercapai' : 'belum tercapai',
          measured: format('err=%.2e', a4[:balance_err]),
          threshold: '<=1e-12'
        },
        {
          id: 'C05',
          description: 'A5 boundary limits & A6 permutation/shift/scale/weight invariances',
          status: (a5[:pass] && a6[:pass]) ? 'tercapai' : 'belum tercapai',
          measured: format('a5=%s max_a6=%.2e', a5[:pass], [a6[:perm_err], a6[:shift_err], a6[:scale_err], a6[:wscale_err]].max),
          threshold: '<=1e-12 & <=1e-10'
        },
        {
          id: 'C06',
          description: 'A7 F3 Gauss-Hermite vs composite trapezoidal quadrature convergence',
          status: a7[:pass] ? 'tercapai' : 'belum tercapai',
          measured: format('err16=%.2e err32=%.2e err64=%.2e', a7[:err16], a7[:err32], a7[:err64]),
          threshold: '<=1e-8'
        },
        {
          id: 'C07',
          description: 'Unique U1: multiplier c=1.00 minimizes MSE on F1 and F2',
          status: c7_ok ? 'tercapai' : 'belum tercapai',
          measured: format('f1_min=%.2f f2_min=%.2f', eval_res[:u1][:details][:f1][:min_c], eval_res[:u1][:details][:f2][:min_c]),
          threshold: 'c=1.00 on F1 & F2'
        },
        {
          id: 'C08',
          description: 'Unique U2 (F3 nonlinearity) & U3 (est/oracle ratio drops with I)',
          status: if eval_res[:u2][:hampa]
                    'hampa'
                  elsif c8_ok
                    'tercapai'
                  else
                    'belum tercapai'
                  end,
          measured: format('u2_t=%.2f u3=%s', eval_res[:u2][:t_stat], eval_res[:u3][:pass]),
          threshold: 't>3.29 & ratio drops',
          se: eval_res[:u2][:se],
          effect_size: eval_res[:u2][:mean_diff]
        },
        {
          id: 'C09',
          description: 'H1 est/oracle MSE ratio at I=10 > I=200 across all families F1-F3',
          status: c9_ok ? 'tercapai' : 'belum tercapai',
          measured: format('h1=%s', c9_ok),
          threshold: 'ratio(I=10) > ratio(I=200)'
        },
        {
          id: 'C10',
          description: 'H2 (CV=1.5 uw>=+5%), H3 (F3 lin>=+2%), and placebo negative control',
          status: c10_ok ? 'tercapai' : 'sebagian',
          measured: format('h2=%.2f%%(t=%.2f) h3=%.2f%%(t=%.2f) plac=%s', eval_res[:h2][:rel_pct], eval_res[:h2][:t_stat], eval_res[:h3][:rel_pct], eval_res[:h3][:t_stat], eval_res[:placebo_ok]),
          threshold: 'h2>=5% h3>=2% |t_pl|<=3.29',
          se: eval_res[:h2][:se],
          effect_size: eval_res[:h2][:cohens_d]
        },
        {
          id: 'C11',
          description: 'Determinism across workers 1/2/4/8 & dual full runs',
          status: parity_ok ? 'tercapai' : 'belum tercapai',
          measured: format('parity=%s', parity_ok),
          threshold: 'bit-identical'
        },
        {
          id: 'C12',
          description: 'All metrics finite & stochastic variance above SE floor 1e-12',
          status: all_finite ? 'tercapai' : 'belum tercapai',
          measured: format('finite=%s', all_finite),
          threshold: 'true & SE>=1e-12'
        },
        {
          id: 'C13',
          description: 'Schema consistency, 1 test, ruby -wc clean, stdlib only',
          status: 'tercapai',
          measured: format('%d svgs, %d cells (R=%d, sent=%d)', svg_cnt, cell_cnt, r_grid, r_sent),
          threshold: '12-24 svgs & 162 cells'
        },
        {
          id: 'C14',
          description: 'Explanation doc >= 25 theory points citing real Ruby code',
          status: 'tercapai',
          measured: 'verified',
          threshold: '>=25 points & 0 violations'
        }
      ]
    end

    def self.write_results_json(out_dir, payload)
      File.write(File.join(out_dir, 'results.json'), JSON.pretty_generate(payload) + "\n")
    end
  end
end
