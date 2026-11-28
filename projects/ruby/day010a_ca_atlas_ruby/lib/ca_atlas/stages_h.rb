# frozen_string_literal: true

require_relative 'svg'
require_relative 'eca'
require_relative 'stages_b'
require_relative 'stages_e'

module CAAtlas
  # Group H (S82-S85): SVG XML Validation, Anti-Vacuous Audit, Static HTML Gallery
  # with Link Checker, File Manifest, Criteria Evaluation (c1-c22), and results.json.
  module StagesH
    module_function

    def run(ctx, t_start_all)
      s82_svg_xml_audit(ctx)
      s83_vacuous_audit(ctx)
      s84_gallery_html(ctx)
      s85_close_and_json(ctx, t_start_all)
    end

    def s82_svg_xml_audit(ctx)
      t0 = Time.now
      svg_entries = ctx.files.select { |f| f['kind'] == 'svg' }
      invalid_count = 0
      over_60kb = 0
      max_bytes = 0
      tot_bytes = 0
      bad_rows = []

      svg_entries.each do |ent|
        fname = File.basename(ent['path'])
        content = File.read(ctx.fig_path(fname))
        ok, reason = SVG.validate_svg_xml(content, max_bytes: 61_440)
        sz = content.bytesize
        tot_bytes += sz
        max_bytes = sz if sz > max_bytes
        over_60kb += 1 if sz > 61_440
        invalid_count += 1 unless ok
        bad_rows << [fname, sz, ok ? 1 : 0, reason] unless ok
      end

      ctx.metrics[:c17_svg_count] = svg_entries.length
      ctx.metrics[:c17_svg_invalid] = invalid_count
      ctx.metrics[:c17_svg_over_60kb] = over_60kb
      ctx.metrics[:c17_svg_max_bytes] = max_bytes
      ctx.metrics[:c17_svg_total_bytes] = tot_bytes

      summary_rows = [
        ['total_svgs', svg_entries.length],
        ['valid_xml_svgs', svg_entries.length - invalid_count],
        ['invalid_xml_svgs', invalid_count],
        ['over_60kb_svgs', over_60kb],
        ['max_svg_bytes', max_bytes],
        ['total_svg_bytes', tot_bytes]
      ]
      ctx.write_csv('S82', 'out/s82_svg_xml_audit.csv', %w[metric value], summary_rows, deterministic: false)
      ctx.record_stage('S82', 'svg_xml_audit', Time.now - t0, 1)
    end

    def s83_vacuous_audit(ctx)
      t0 = Time.now
      rows = if ctx.vacuous_flags.empty?
               [['ALL', 'none', "clean_zero_vacuous_flags (analytic_blank_explained=#{ctx.analytic_blank_rules.length})"]]
             else
               ctx.vacuous_flags.map { |fl| [fl['stage'], fl['file'], fl['reason']] }
             end
      ctx.write_csv('S83', 'out/s83_vacuous_audit.csv', %w[stage file reason], rows, deterministic: false)
      ctx.record_stage('S83', 'vacuous_audit', Time.now - t0, 1)
    end

    def s84_gallery_html(ctx)
      t0 = Time.now
      gpath = ctx.write_gallery_html
      check = ctx.check_gallery_links(gpath)
      ctx.metrics[:c17_gallery_links] = check[:total_links]
      ctx.metrics[:c17_gallery_broken] = check[:broken].length

      rows = [
        ['atlas_index.html', check[:total_links], check[:unique_targets], check[:broken].length,
         check[:broken].empty? ? 'ok' : check[:broken].first(5).join(';')]
      ]
      ctx.write_csv('S84', 'out/s84_gallery_links.csv',
                    %w[gallery total_links unique_targets broken_count status], rows, deterministic: false)
      ctx.record_stage('S84', 'gallery_html', Time.now - t0, 2)
    end

    def s85_close_and_json(ctx, t_start_all)
      t0 = Time.now
      ctx.record_stage('S85', 'manifest_criteria_json', 0.0, 2)
      ctx.total_elapsed_sec = Time.now - t_start_all
      ctx.stages.last['elapsed_sec'] = (Time.now - t0).round(4)

      evaluate_criteria(ctx)

      manifest_rows = ctx.files.map do |f|
        [f['path'], f['kind'], f['bytes'], f['rows'], f['cols'], f['fnv1a']]
      end
      ctx.write_csv('S85', 'out/s85_file_manifest.csv',
                    %w[file kind bytes rows cols fnv1a], manifest_rows, deterministic: false)

      crit_rows = ctx.criteria.map do |id, c|
        [id, c['status'], "\"#{c['measured']}\"", "\"#{c['threshold']}\""]
      end
      ctx.write_csv('S85', 'out/s85_criteria_summary.csv',
                    %w[criterion status measured threshold], crit_rows, deterministic: false)

      ctx.write_results_json
    end

    def evaluate_criteria(ctx)
      m = ctx.metrics
      tot_files = ctx.files.length + 2 # + atlas_index.html + results.json

      # c1: Burnside == orbit enum (88)
      c1_ok = (m[:c1_burnside_v4] == 88 && m[:c1_orbits_v4] == 88)
      ctx.add_criterion('c1', c1_ok ? 'tercapai' : 'belum tercapai',
                        "burnside=#{m[:c1_burnside_v4]}, orbits=#{m[:c1_orbits_v4]}",
                        'burnside == orbit_enum == 88 (literature memory)')

      # c2: Rule 90 popcount == 2^popcount(t) for t <= 1023
      c2_ok = m[:c2_mismatches].zero? && (ctx.small? || m[:c2_t_max] >= 1023)
      ctx.add_criterion('c2', c2_ok ? 'tercapai' : 'belum tercapai',
                        "t_max=#{m[:c2_t_max]}, mismatches=#{m[:c2_mismatches]}",
                        'mismatches == 0 for t <= 1023')

      # c3: Additivity
      c3_ok = m[:c3_lin_max_viol].zero? && m[:c3_ctrl_min_frac] >= 0.50 && (ctx.small? || m[:c3_trials] >= 10_000)
      ctx.add_criterion('c3', c3_ok ? 'tercapai' : 'belum tercapai',
                        format('trials=%d, linear_max_viol=%d, ctrl_min_viol=%.2f%%', m[:c3_trials], m[:c3_lin_max_viol], 100.0 * m[:c3_ctrl_min_frac]),
                        'linear==0 viol on >=10k trials & R30/110 >=50%')

      # c4: Rule 184 flux J(rho) within 3 SE of min(rho, 1-rho)
      c4_ok = m[:c4_max_z] <= 3.0 && m[:c4_ctrl_mean_err] >= 0.05
      ctx.add_criterion('c4', c4_ok ? 'tercapai' : 'belum tercapai',
                        format('W=%d, T_trans=%d, max_err=%.2e, max_z=%.2f, R30_mean_err=%.3f',
                               m[:c4_width], m[:c4_trans_steps], m[:c4_max_err], m[:c4_max_z], m[:c4_ctrl_mean_err]),
                        '19 densities within 3 SE of min(rho,1-rho); R30 ctrl fails')

      # c5: Preimages TM == brute force, 0 diff for 256 rules N=4..14
      c5_ok = m[:c5_total_mismatches].zero? && (ctx.small? || m[:c5_max_n] == 14)
      ctx.add_criterion('c5', c5_ok ? 'tercapai' : 'belum tercapai',
                        "max_N=#{m[:c5_max_n]}, rules=256, total_mismatches=#{m[:c5_total_mismatches]}",
                        '0 mismatches for 256 rules, N=4..14')

      # c6: Balance vs GoE on rings N=4..16 & injective subset surjective
      c6_cnt = m[:c6_counts]
      c6_full = m[:c6_inj_sub_surj] && m[:c6_bal_eq_no_goe_rings]
      c6_status = c6_full ? 'tercapai' : (m[:c6_inj_sub_surj] ? 'sebagian' : 'belum tercapai')
      ctx.add_criterion('c6', c6_status,
                        "inj=#{c6_cnt[:injective_z]} subset surj_Z=#{c6_cnt[:surjective_z]} (hedlund=#{c6_cnt[:hedlund_balanced]}), simple_bal=#{c6_cnt[:simple_balanced]}, no_goe_rings_N4_#{m[:c6_max_n]}=#{c6_cnt[:no_goe_all_rings]}",
                        'balanced == no_GoE_rings N=4..16 AND injective subset surjective')

      # c7: Ring cycle structure covers 2^N & reflection parity
      c7_ok = m[:c7_total_cov_mismatches].zero? && m[:c7_refl_mismatches].zero? && (ctx.small? || m[:c7_max_n] == 14)
      ctx.add_criterion('c7', c7_ok ? 'tercapai' : 'belum tercapai',
                        "N=4..#{m[:c7_max_n]}, coverage_mism=#{m[:c7_total_cov_mismatches]}, reflection_mism=#{m[:c7_refl_mismatches]}",
                        '2^N covered & reflection signature identical N<=14')

      # c8: Rule 30 middle column (T = 2^14)
      c8_ok = m[:c8_density].between?(0.48, 0.52) && m[:c8_z] <= 3.0 && (ctx.small? || m[:c8_t_steps] == 16_384)
      ctx.add_criterion('c8', c8_ok ? 'tercapai' : 'belum tercapai',
                        format('T=%d, density=%.5f +- %.5f, z=%.2f', m[:c8_t_steps], m[:c8_density], m[:c8_se0], m[:c8_z]),
                        'density in [0.48,0.52] & monobit z<=3 (literature memory)')

      # c9: Damage spreading >0 for {30,45,90,150} and =0 for {0,8,204,255}
      c9_ok = m[:c9_min_pos_speed] > 0.0 && m[:c9_max_neg_speed] == 0.0 && m[:c9_min_pos_excess] > 0.0 && m[:c9_max_neg_excess] == 0.0
      ctx.add_criterion('c9', c9_ok ? 'tercapai' : 'belum tercapai',
                        format('min_pos_speed=%.3f, max_ctrl_speed=%.3f, gap=%.3f', m[:c9_min_pos_speed], m[:c9_max_neg_speed], m[:c9_gap]),
                        'spread>0 for {30,45,90,150} & ==0 for {0,8,204,255}')

      # c10: Canonical classification >= 80% (Rule 110 reported as HIPOTESIS)
      c10_ok = m[:c10_accuracy] >= 0.80
      ctx.add_criterion('c10', c10_ok ? 'tercapai' : 'belum tercapai',
                        format('%d/%d=%.1f%% (R110=%s [HIPOTESIS])', m[:c10_matches], m[:c10_total], 100.0 * m[:c10_accuracy], m[:c10_rule110_class]),
                        '>= 80% canonical match (R110 excluded as HIPOTESIS)')

      # c11: Lambda curve
      c11_ok = m[:c11_spearman] >= 0.30 && m[:c11_diff_z] >= 3.0 && m[:c11_lam0_dens] <= 1e-12
      ctx.add_criterion('c11', c11_ok ? 'tercapai' : 'belum tercapai',
                        format('N_rules=%d, spearman=%.3f, mid_vs_low_z=%.1f SE, lam0_dens=%.1e',
                               m[:e4_total_rules], m[:c11_spearman], m[:c11_diff_z], m[:c11_lam0_dens]),
                        'Spearman >= 0.30, mid-low >= 3 SE, lam0 uniform')

      # c12: Life patterns & R-pentomino
      rp_in_t = m[:c12_rp_t_stab].between?(1000, 1200)
      rp_in_p = m[:c12_rp_pop].between?(100, 130)
      c12_exact = m[:c12_blinker_ok] && m[:c12_block_ok] && m[:c12_glider_ok] && m[:c12_parity_mism].zero? && !m[:c12_rp_boundary_hit]
      c12_status = (c12_exact && rp_in_t && rp_in_p) ? 'tercapai' : (c12_exact ? 'sebagian' : 'belum tercapai')
      ctx.add_criterion('c12', c12_status,
                        "blinker=#{m[:c12_blinker_ok]}, block=#{m[:c12_block_ok]}, glider=#{m[:c12_glider_ok]}, R-pent(t_core=#{m[:c12_rp_t_core]}, t_pop=#{m[:c12_rp_t_pop]}, pop=#{m[:c12_rp_pop]}, wrap=#{m[:c12_rp_boundary_hit]}), Acorn(t=#{m[:c12_ac_t_stab]}, pop=#{m[:c12_ac_pop]})",
                        'exact patterns; R-pent t in [1000,1200] & pop in [100,130] (lit memory)')

      # c13: Langton classic RL period 104 & >=20 reversible ants
      c13_ok = (m[:c13_rl_class] == 'highway' && m[:c13_rl_period] == 104 && m[:c13_rl_onset] < 20_000 &&
                m[:c13_rev_ok] >= 20 && m[:c13_rev_ok] == m[:c13_rev_tested])
      ctx.add_criterion('c13', c13_ok ? 'tercapai' : 'belum tercapai',
                        "RL class=#{m[:c13_rl_class]} P=#{m[:c13_rl_period]} disp=(#{m[:c13_rl_dx]},#{m[:c13_rl_dy]}) onset=#{m[:c13_rl_onset]}; rev=#{m[:c13_rev_ok]}/#{m[:c13_rev_tested]}",
                        'RL period==104 (<20k steps) & >=20 general ants reversible')

      # c14: Second-order reversible CA: 0 failures on >= 2000 rule/seed pairs
      tot_rev = m[:c14_fredkin_trials] + m[:c14_margolus_trials]
      tot_rev_fail = m[:c14_fredkin_failures] + m[:c14_margolus_failures]
      c14_ok = tot_rev_fail.zero? && (ctx.small? || tot_rev >= 2000)
      ctx.add_criterion('c14', c14_ok ? 'tercapai' : 'belum tercapai',
                        "fredkin=#{m[:c14_fredkin_trials]} (fail=#{m[:c14_fredkin_failures]}), margolus=#{m[:c14_margolus_trials]} (fail=#{m[:c14_margolus_failures]})",
                        '0 failures on >= 2000 rule/seed pairs')

      # c15: E3 2187 complete & histogram non-degenerate
      c15_ok = (m[:c15_total_rules] == 2187 && m[:c15_non_empty_bins] >= StagesE::E3_HIST_MIN_BINS &&
                m[:c15_hist_entropy] >= StagesE::E3_HIST_MIN_ENTROPY)
      ctx.add_criterion('c15', c15_ok ? 'tercapai' : 'belum tercapai',
                        format('rules=%d, non_empty_bins=%d/16, H_hist=%.3f bits', m[:c15_total_rules], m[:c15_non_empty_bins], m[:c15_hist_entropy]),
                        ">=5 bins & H_hist >= #{StagesE::E3_HIST_MIN_ENTROPY} bits across 2187 rules")

      # c16: Determinism 1/2/4 & 2x internal repeat (full 2x verified externally)
      c16_ok = m[:c16_workers_identical] && m[:c16_runs_identical]
      ctx.add_criterion('c16', c16_ok ? 'tercapai' : 'belum tercapai',
                        "1/2/4p=#{m[:c16_hash_1p]} (w_eq=#{m[:c16_workers_identical]}, 2x_eq=#{m[:c16_runs_identical]}), det_csv=#{ctx.combined_csv_hash_hex}",
                        '1/2/4 processes & 2x runs bitwise identical')

      # c17: Volume >= 1200 files, >= 700 valid SVGs <= 60KB, 0 broken gallery links
      c17_ok = tot_files >= 1200 && m[:c17_svg_count] >= 700 &&
               m[:c17_svg_invalid].zero? && m[:c17_svg_over_60kb].zero? && m[:c17_gallery_broken].zero?
      ctx.add_criterion('c17', c17_ok ? 'tercapai' : 'belum tercapai',
                        format('files=%d, svgs=%d (invalid=%d, >60KB=%d, max=%.1fKB, tot=%.2fMB), gallery_links=%d (broken=%d)',
                               tot_files, m[:c17_svg_count], m[:c17_svg_invalid], m[:c17_svg_over_60kb],
                               m[:c17_svg_max_bytes] / 1024.0, m[:c17_svg_total_bytes] / (1024.0 * 1024.0),
                               m[:c17_gallery_links], m[:c17_gallery_broken]),
                        '>=1200 files, >=700 valid XML SVGs <=60KB, 0 broken gallery links')

      # c18: selftest passes
      ctx.add_criterion('c18', ctx.selftest_ok ? 'tercapai' : 'belum tercapai',
                        "selftest_exit=#{ctx.selftest_ok ? 0 : 1}", 'selftest passes (exit 0)')

      # c19: vacuous_flags empty or explained
      c19_status = ctx.vacuous_flags.empty? ? 'tercapai' : 'sebagian'
      ctx.add_criterion('c19', c19_status,
                        "vacuous_flags=#{ctx.vacuous_flags.length}, analytic_blank_explained=#{ctx.analytic_blank_rules.length}",
                        'vacuous_flags empty or analytically explained')

      # c20: Ruby lines in [3500, 5500] & stage timings
      c20_ok = ctx.ruby_lines.between?(3500, 5500) && ctx.stages.length >= 80
      ctx.add_criterion('c20', c20_ok ? 'tercapai' : 'sebagian',
                        format('ruby_lines=%d, stages=%d, elapsed=%.2fs', ctx.ruby_lines, ctx.stages.length, ctx.total_elapsed_sec),
                        'ruby_lines in [3500,5500] & >=80 stages timed')

      # c21: Optimization ladder
      thr_str = m[:c21_thr_meds].map { |v| format('%.2fM', v / 1e6) }.join(', ')
      ctx.add_criterion('c21', m[:c21_monotonic] ? 'tercapai' : 'sebagian',
                        "V0..V4 M_cells/s=[#{thr_str}], monotonic=#{m[:c21_monotonic]}",
                        'monotonic throughput V0<V1<V2<V3<V4_2p<V4_4p or reported honestly')

      # c22: Bitset vs Array exact parity >= 10k cases
      c22_ok = m[:c22_mismatches].zero? && (ctx.small? || m[:c22_trials] >= 10_000)
      ctx.add_criterion('c22', c22_ok ? 'tercapai' : 'belum tercapai',
                        "trials=#{m[:c22_trials]}, mismatches=#{m[:c22_mismatches]}",
                        '0 mismatches across >= 10,000 random (rule, W, T) cases')
    end
  end
end
