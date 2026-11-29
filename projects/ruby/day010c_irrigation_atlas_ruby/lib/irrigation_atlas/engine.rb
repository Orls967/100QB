# frozen_string_literal: true

require_relative 'valley'
require_relative 'stats'

module IrrigationAtlas
  # Daily coupled reservoir -> 3-branch canal -> 12-field root-zone balance &
  # phase-sensitive crop stress simulator for synthetic Lembah Sagara.
  module Engine
    module_function

    PHASE_TARGET_FRAC = [0.40, 0.72, 1.00, 0.25].freeze
    PHASE_DEMAND_WEIGHT = [0.25, 0.65, 1.40, 0.20].freeze

    def branch_capacities(canal_idx, branch_mult_override = nil)
      mults = branch_mult_override || Valley::CANAL_CONDITIONS[canal_idx][:cap_mults]
      caps = Array.new(Valley::N_BRANCHES)
      losses = Array.new(Valley::N_BRANCHES)
      effs = Array.new(Valley::N_BRANCHES)
      Valley::BRANCHES.each_with_index do |br, bi|
        caps[bi] = br[:cap_m3_day] * mults[bi]
        losses[bi] = br[:loss_frac]
        effs[bi] = 1.0 - br[:loss_frac]
      end
      [caps, losses, effs]
    end

    # Precompute phase-weighted seasonal future demand sums per (portfolio) so P3 paces quota cleanly.
    def precompute_p3_rem_weights(crop_scheds)
      n = crop_scheds.length
      days = Valley::N_DAYS
      rem_w = Array.new(days, 0.0)
      day_field_w = Array.new(days) { Array.new(n, 0.0) }
      acc = 0.0
      (days - 1).downto(0) do |d|
        d_sum = 0.0
        n.times do |f|
          ph = crop_scheds[f][:daily_phase][d]
          w = PHASE_DEMAND_WEIGHT[ph] * crop_scheds[f][:daily_ky][d]
          day_field_w[d][f] = w
          d_sum += w
        end
        acc += d_sum
        rem_w[d] = acc
      end
      [rem_w, day_field_w]
    end

    PORTFOLIO_P3_WEIGHTS = Valley::PORTFOLIOS.map do |pf|
      scheds = pf[:crops].map { |sym| Valley::CROP_SCHEDULES[sym] }
      precompute_p3_rem_weights(scheds)
    end.freeze

    PORTFOLIO_FAST = Valley::PORTFOLIOS.each_with_index.map do |pf, ci|
      scheds = pf[:crops].map { |sym| Valley::CROP_SCHEDULES[sym] }
      rem_w, day_w = PORTFOLIO_P3_WEIGHTS[ci]
      {
        field_kc: scheds.map { |sc| sc[:daily_kc] }.freeze,
        field_phase: scheds.map { |sc| sc[:daily_phase] }.freeze,
        field_ky: scheds.map { |sc| sc[:ky] }.freeze,
        rem_w: rem_w,
        sum_day_w: day_w.map { |dw| dw.first(12).sum(0.0) }.freeze
      }.freeze
    end.freeze

    CANAL_CAPS_CACHE = (0...Valley::CANAL_CONDITIONS.length).map do |ki|
      caps, losses, effs = branch_capacities(ki, nil)
      [caps.freeze, losses.freeze, effs.freeze].freeze
    end.freeze

    def simulate_fast12(rain_mm, et0_mm, portfolio_idx, soil, policy_idx, quota_m3,
                        canal_idx, taw_mult, infil_mult, rain_mult, et0_mult, branch_mult_override)
      n_days = Valley::N_DAYS
      mm_to_m3 = Valley::FIELD_AREA_M2 * 0.001
      caps, losses, effs = branch_mult_override ? branch_capacities(canal_idx, branch_mult_override) : CANAL_CAPS_CACHE[canal_idx]
      c0, c1, c2 = caps
      l0, l1, l2 = losses
      e0, e1, e2 = effs

      pf = PORTFOLIO_FAST[portfolio_idx]
      f_kc = pf[:field_kc]
      f_ph = pf[:field_phase]
      f_ky = pf[:field_ky]
      rem_w_p3 = pf[:rem_w]
      sum_day_w_p3 = pf[:sum_day_w]

      taw = soil[:taw_mm] * taw_mult
      init_s = soil[:init_frac] * taw
      s_soil = Array.new(12, init_s)
      s_init_tot_m3 = s_soil.sum(0.0) * mm_to_m3
      infil_cap = soil[:infil_cap_mm] * infil_mult
      p_dep = soil[:p_dep]
      raw_lim = (1.0 - p_dep) * taw
      thresh_p2 = (1.0 - 0.85 * p_dep) * taw

      et_act_phase = Array.new(48, 0.0)
      et_pot_phase = Array.new(48, 0.0)
      deliv_field_mm = Array.new(12, 0.0)
      req_net_field_mm = Array.new(12, 0.0)
      stress_days = Array.new(12, 0)
      req_gross = Array.new(12, 0.0)
      day_et_pot = Array.new(12, 0.0)
      day_ph = Array.new(12, 0)

      rain_raw_tot_m3 = 0.0; p_eff_tot_m3 = 0.0; surf_runoff_tot_m3 = 0.0
      deliv_tot_m3 = 0.0; canal_loss_tot_m3 = 0.0; withdrawal_tot_m3 = 0.0
      et_act_tot_m3 = 0.0; et_pot_tot_m3 = 0.0; deep_perc_tot_m3 = 0.0
      req_gross_tot_m3 = 0.0
      quota_left = quota_m3.to_f
      max_branch_util = 0.0
      p1_daily_gross = quota_m3.to_f / (12 * 110.0)

      d = 0
      while d < n_days
        rain_d = rain_mm[d] * rain_mult
        et0_d = et0_mm[d] * et0_mult
        p_eff_d = rain_d < infil_cap ? rain_d : infil_cap
        surf_d = rain_d - p_eff_d
        rain_raw_tot_m3 += rain_d * mm_to_m3 * 12
        p_eff_tot_m3 += p_eff_d * mm_to_m3 * 12
        surf_runoff_tot_m3 += surf_d * mm_to_m3 * 12

        if policy_idx == 0
          f = 0
          while f < 12
            ph_d = f_ph[f][d]
            et_pot = et0_d * f_kc[f][d]
            s_mid = s_soil[f] + p_eff_d
            perc = s_mid > taw ? (s_mid - taw) : 0.0
            s_wet = s_mid - perc
            ks = if raw_lim > 1e-12
                   s_wet >= raw_lim ? 1.0 : (s_wet / raw_lim)
                 else
                   1.0
                 end
            ks = 0.0 if ks < 0.0
            ks = 1.0 if ks > 1.0
            et_cand = et_pot * ks
            et_act = et_cand < s_wet ? et_cand : s_wet
            s_soil[f] = s_wet - et_act
            idx4 = (f << 2) + ph_d
            et_act_phase[idx4] += et_act
            et_pot_phase[idx4] += et_pot
            et_act_tot_m3 += et_act * mm_to_m3
            et_pot_tot_m3 += et_pot * mm_to_m3
            deep_perc_tot_m3 += perc * mm_to_m3
            stress_days[f] += 1 if ks < 0.999999 && et_pot > 1e-9
            f += 1
          end
          d += 1
          next
        end

        br0 = 0.0; br1 = 0.0; br2 = 0.0
        f = 0
        while f < 12
          bi = f >> 2
          eff_b = bi == 0 ? e0 : (bi == 1 ? e1 : e2)
          ph_d = f_ph[f][d]
          et_pot_f = et0_d * f_kc[f][d]
          day_ph[f] = ph_d
          day_et_pot[f] = et_pot_f
          s_avail_pre = s_soil[f] + p_eff_d
          s_avail_pre = taw if s_avail_pre > taw

          rg = case policy_idx
               when 1
                 d < 110 ? p1_daily_gross : 0.0
               when 2
                 if s_avail_pre < thresh_p2
                   need_mm = 0.90 * taw - s_avail_pre
                   need_mm > 0.0 ? (need_mm * mm_to_m3 / eff_b) : 0.0
                 else
                   0.0
                 end
               when 3
                 tgt = PHASE_TARGET_FRAC[ph_d] * taw
                 need_mm = (tgt + 0.35 * et_pot_f) - s_avail_pre
                 need_mm = 0.0 if need_mm < 0.0
                 need_mm *= (ph_d == 2 ? 1.15 : 0.80)
                 max_add = taw - s_avail_pre
                 need_mm = max_add if max_add < need_mm
                 need_mm > 0.0 ? (need_mm * mm_to_m3 / eff_b) : 0.0
               when 4
                 need_mm = (et_pot_f + 0.55 * raw_lim) - s_avail_pre
                 need_mm = 0.0 if need_mm < 0.0
                 max_add = taw - s_avail_pre
                 need_mm = max_add if max_add < need_mm
                 need_mm > 0.0 ? (need_mm * mm_to_m3 / eff_b) : 0.0
               else
                 0.0
               end
          req_gross[f] = rg
          req_gross_tot_m3 += rg
          req_net_field_mm[f] += (rg * eff_b) / mm_to_m3
          if bi == 0
            br0 += rg
          elsif bi == 1
            br1 += rg
          else
            br2 += rg
          end
          f += 1
        end

        daily_quota_cap = quota_left
        if policy_idx == 3 && quota_left > 0.0 && rem_w_p3[d] > 1e-12
          pace = quota_left * (sum_day_w_p3[d] / rem_w_p3[d]) * 1.30
          daily_quota_cap = pace if pace < daily_quota_cap
        end

        bs0 = (br0 > c0 && br0 > 1e-12) ? (c0 / br0) : 1.0
        bs1 = (br1 > c1 && br1 > 1e-12) ? (c1 / br1) : 1.0
        bs2 = (br2 > c2 && br2 > 1e-12) ? (c2 / br2) : 1.0
        # Keep identical left-to-right sum order for IEEE-754 parity
        capped_tot = 0.0
        f = 0
        while f < 12
          bs = f < 4 ? bs0 : (f < 8 ? bs1 : bs2)
          capped_tot += req_gross[f] * bs
          f += 1
        end
        q_scale = (capped_tot > daily_quota_cap && capped_tot > 1e-12) ? (daily_quota_cap / capped_tot) : 1.0

        day_withdrawn = 0.0; day_loss = 0.0; day_deliv = 0.0
        bu0 = 0.0; bu1 = 0.0; bu2 = 0.0

        f = 0
        while f < 12
          bi = f >> 2
          bs = bi == 0 ? bs0 : (bi == 1 ? bs1 : bs2)
          lb = bi == 0 ? l0 : (bi == 1 ? l1 : l2)
          gg = (req_gross[f] * bs) * q_scale
          if bi == 0
            bu0 += gg
          elsif bi == 1
            bu1 += gg
          else
            bu2 += gg
          end
          loss_m3 = gg * lb
          deliv_m3 = gg - loss_m3
          deliv_mm = deliv_m3 / mm_to_m3

          day_withdrawn += gg
          day_loss += loss_m3
          day_deliv += deliv_m3
          deliv_field_mm[f] += deliv_mm

          s_mid = s_soil[f] + p_eff_d + deliv_mm
          perc = s_mid > taw ? (s_mid - taw) : 0.0
          s_wet = s_mid - perc

          ph_d = day_ph[f]
          et_pot = day_et_pot[f]
          ks = if raw_lim > 1e-12
                 s_wet >= raw_lim ? 1.0 : (s_wet / raw_lim)
               else
                 1.0
               end
          ks = 0.0 if ks < 0.0
          ks = 1.0 if ks > 1.0

          et_cand = et_pot * ks
          et_act = et_cand < s_wet ? et_cand : s_wet
          s_soil[f] = s_wet - et_act

          idx4 = (f << 2) + ph_d
          et_act_phase[idx4] += et_act
          et_pot_phase[idx4] += et_pot
          et_act_tot_m3 += et_act * mm_to_m3
          et_pot_tot_m3 += et_pot * mm_to_m3
          deep_perc_tot_m3 += perc * mm_to_m3

          stress_days[f] += 1 if ks < 0.999999 && et_pot > 1e-9
          f += 1
        end

        if c0 > 1e-12
          u = bu0 / c0; max_branch_util = u if u > max_branch_util
        elsif bu0 > 1e-12
          max_branch_util = Float::INFINITY
        end
        if c1 > 1e-12
          u = bu1 / c1; max_branch_util = u if u > max_branch_util
        elsif bu1 > 1e-12
          max_branch_util = Float::INFINITY
        end
        if c2 > 1e-12
          u = bu2 / c2; max_branch_util = u if u > max_branch_util
        elsif bu2 > 1e-12
          max_branch_util = Float::INFINITY
        end

        quota_left -= day_withdrawn
        quota_left = 0.0 if quota_left < 0.0 && quota_left > -1e-9
        withdrawal_tot_m3 += day_withdrawn
        canal_loss_tot_m3 += day_loss
        deliv_tot_m3 += day_deliv
        d += 1
      end

      field_yields = Array.new(12) do |f|
        ky = f_ky[f]
        base = f << 2
        y = 1.0
        4.times do |pid|
          pot_p = et_pot_phase[base + pid]
          act_p = et_act_phase[base + pid]
          eta = pot_p > 1e-12 ? (act_p / pot_p) : 1.0
          pf = 1.0 - ky[pid] * (1.0 - eta)
          pf = 0.0 if pf < 0.0
          pf = 1.0 if pf > 1.0
          y *= pf
        end
        y
      end

      s_final_tot_m3 = s_soil.sum(0.0) * mm_to_m3
      res_root_m3 = (s_init_tot_m3 + p_eff_tot_m3 + deliv_tot_m3) - (et_act_tot_m3 + deep_perc_tot_m3 + s_final_tot_m3)
      res_canal_m3 = withdrawal_tot_m3 - (canal_loss_tot_m3 + deliv_tot_m3)
      res_rain_m3 = rain_raw_tot_m3 - (p_eff_tot_m3 + surf_runoff_tot_m3)
      denom = [s_init_tot_m3 + rain_raw_tot_m3 + withdrawal_tot_m3, 1.0].max
      max_rel_res = [res_root_m3.abs, res_canal_m3.abs, res_rain_m3.abs].max / denom

      mean_y = Stats.mean(field_yields)
      mean_p_eff_mm = p_eff_tot_m3 / (mm_to_m3 * 12)
      mean_deliv_mm = deliv_tot_m3 / (mm_to_m3 * 12)
      mean_et_act_mm = et_act_tot_m3 / (mm_to_m3 * 12)
      mean_et_pot_mm = et_pot_tot_m3 / (mm_to_m3 * 12)
      wp_total = (mean_p_eff_mm + mean_deliv_mm) > 1e-9 ? (mean_y / ((mean_p_eff_mm + mean_deliv_mm) / 100.0)) : 0.0
      et_rel = mean_et_pot_mm > 1e-12 ? (mean_et_act_mm / mean_et_pot_mm) : 1.0

      {
        rain_raw_m3: rain_raw_tot_m3, rain_eff_m3: p_eff_tot_m3, surf_runoff_m3: surf_runoff_tot_m3,
        withdrawal_m3: withdrawal_tot_m3, canal_loss_m3: canal_loss_tot_m3, irrig_deliv_m3: deliv_tot_m3,
        et_act_m3: et_act_tot_m3, et_pot_m3: et_pot_tot_m3, deep_perc_m3: deep_perc_tot_m3,
        s_init_m3: s_init_tot_m3, s_final_m3: s_final_tot_m3,
        mean_soil_final_mm: s_final_tot_m3 / (mm_to_m3 * 12), mean_deliv_mm: mean_deliv_mm,
        mean_et_act_mm: mean_et_act_mm, mean_et_pot_mm: mean_et_pot_mm,
        mean_stress_days: Stats.mean(stress_days), mean_yield_idx: mean_y,
        min_yield_idx: field_yields.min || 0.0, field_yields: field_yields,
        branch_yields: [Stats.mean(field_yields[0, 4]), Stats.mean(field_yields[4, 4]), Stats.mean(field_yields[8, 4])],
        field_deliv_mm: deliv_field_mm, req_net_field_mm: req_net_field_mm, req_gross_m3: req_gross_tot_m3,
        wp_idx_per_100mm: wp_total, et_reliability: et_rel,
        quota_used_frac: quota_m3 > 1e-9 ? (withdrawal_tot_m3 / quota_m3) : 0.0,
        jain_yield_equity: Stats.jain_equity(field_yields), gini_yield: Stats.gini_coeff(field_yields),
        jain_alloc_equity: Stats.jain_equity(deliv_field_mm), max_branch_util: max_branch_util,
        abs_root_res_m3: res_root_m3.abs, abs_canal_res_m3: res_canal_m3.abs, max_rel_residual: max_rel_res,
        trace: nil
      }
    end

    def simulate(rain_mm:, et0_mm:, portfolio_idx: 1, soil:, policy_idx: 0, quota_m3: 300_000.0,
                 canal_idx: 0, n_fields: Valley::N_FIELDS, init_frac_override: nil, taw_mult: 1.0,
                 infil_mult: 1.0, rain_mult: 1.0, et0_mult: 1.0, branch_mult_override: nil,
                 crop_override: nil, field_area_m2: Valley::FIELD_AREA_M2,
                 fixed_gross_schedule: nil, record_trace: false)
      if crop_override.nil? && n_fields == 12 && rain_mm.length == Valley::N_DAYS &&
         init_frac_override.nil? && field_area_m2 == Valley::FIELD_AREA_M2 &&
         fixed_gross_schedule.nil? && !record_trace
        return simulate_fast12(rain_mm, et0_mm, portfolio_idx, soil, policy_idx, quota_m3,
                               canal_idx, taw_mult, infil_mult, rain_mult, et0_mult, branch_mult_override)
      end
      n_days = rain_mm.length
      mm_to_m3 = field_area_m2 * 0.001
      caps, losses, effs = branch_capacities(canal_idx, branch_mult_override)

      crops_syms = crop_override || Valley::PORTFOLIOS[portfolio_idx][:crops]
      scheds = crops_syms.map { |sym| Valley::CROP_SCHEDULES[sym] }
      rem_w_p3, day_w_p3 = if crop_override.nil? && n_fields == 12 && n_days == Valley::N_DAYS
                             PORTFOLIO_P3_WEIGHTS[portfolio_idx]
                           else
                             precompute_p3_rem_weights(scheds)
                           end

      taw = soil[:taw_mm] * taw_mult
      init_f = init_frac_override.nil? ? soil[:init_frac] : init_frac_override
      s_soil = Array.new(n_fields, init_f * taw)
      s_init_tot_m3 = s_soil.sum(0.0) * mm_to_m3
      infil_cap = soil[:infil_cap_mm] * infil_mult
      p_dep = soil[:p_dep]
      raw_lim = (1.0 - p_dep) * taw
      thresh_p2 = (1.0 - 0.85 * p_dep) * taw

      et_act_phase = Array.new(n_fields) { [0.0, 0.0, 0.0, 0.0] }
      et_pot_phase = Array.new(n_fields) { [0.0, 0.0, 0.0, 0.0] }
      deliv_field_mm = Array.new(n_fields, 0.0)
      req_net_field_mm = Array.new(n_fields, 0.0)
      stress_days = Array.new(n_fields, 0)

      rain_raw_tot_m3 = 0.0; p_eff_tot_m3 = 0.0; surf_runoff_tot_m3 = 0.0
      deliv_tot_m3 = 0.0; canal_loss_tot_m3 = 0.0; withdrawal_tot_m3 = 0.0
      et_act_tot_m3 = 0.0; et_pot_tot_m3 = 0.0; deep_perc_tot_m3 = 0.0
      req_gross_tot_m3 = 0.0
      quota_left = quota_m3.to_f
      max_branch_util = 0.0

      trace_rain = record_trace ? Array.new(n_days, 0.0) : nil
      trace_irrig = record_trace ? Array.new(n_days, 0.0) : nil
      trace_et_act = record_trace ? Array.new(n_days, 0.0) : nil
      trace_soil = record_trace ? Array.new(n_days, 0.0) : nil
      trace_stress = record_trace ? Array.new(n_days, 0.0) : nil
      trace_loss = record_trace ? Array.new(n_days, 0.0) : nil

      req_gross = Array.new(n_fields, 0.0)
      granted_gross = Array.new(n_fields, 0.0)
      b_reqs = [0.0, 0.0, 0.0]
      p1_daily_gross = quota_m3.to_f / (n_fields * 110.0)

      d = 0
      while d < n_days
        rain_d = rain_mm[d] * rain_mult
        et0_d = et0_mm[d] * et0_mult
        p_eff_d = rain_d < infil_cap ? rain_d : infil_cap
        surf_d = rain_d - p_eff_d
        rain_raw_tot_m3 += rain_d * mm_to_m3 * n_fields
        p_eff_tot_m3 += p_eff_d * mm_to_m3 * n_fields
        surf_runoff_tot_m3 += surf_d * mm_to_m3 * n_fields

        b_reqs[0] = 0.0; b_reqs[1] = 0.0; b_reqs[2] = 0.0
        f = 0
        while f < n_fields
          bi = f / 4
          eff_b = effs[bi]
          sc = scheds[f]
          kc_d = sc[:daily_kc][d]
          ph_d = sc[:daily_phase][d]
          et_pot_f = et0_d * kc_d
          s_avail_pre = s_soil[f] + p_eff_d
          s_avail_pre = taw if s_avail_pre > taw

          rg = if fixed_gross_schedule
                 fixed_gross_schedule[d][f]
               else
                 case policy_idx
                 when 0
                   0.0
                 when 1
                   d < 110 ? p1_daily_gross : 0.0
                 when 2
                   if s_avail_pre < thresh_p2
                     need_mm = 0.90 * taw - s_avail_pre
                     need_mm > 0.0 ? (need_mm * mm_to_m3 / eff_b) : 0.0
                   else
                     0.0
                   end
                 when 3
                   tgt = PHASE_TARGET_FRAC[ph_d] * taw
                   # Allow up to full RAW in critical phase; mild deficit in initial/maturity saves quota
                   need_mm = (tgt + 0.35 * et_pot_f) - s_avail_pre
                   need_mm = 0.0 if need_mm < 0.0
                   need_mm *= (ph_d == 2 ? 1.15 : 0.80)
                   max_add = taw - s_avail_pre
                   need_mm = max_add if max_add < need_mm
                   need_mm > 0.0 ? (need_mm * mm_to_m3 / eff_b) : 0.0
                 when 4
                   need_mm = (et_pot_f + 0.55 * raw_lim) - s_avail_pre
                   need_mm = 0.0 if need_mm < 0.0
                   max_add = taw - s_avail_pre
                   need_mm = max_add if max_add < need_mm
                   need_mm > 0.0 ? (need_mm * mm_to_m3 / eff_b) : 0.0
                 else
                   0.0
                 end
               end
          req_gross[f] = rg
          req_gross_tot_m3 += rg
          req_net_field_mm[f] += (rg * eff_b) / mm_to_m3
          b_reqs[bi] += rg
          f += 1
        end

        # P3 adaptive seasonal reserve ceiling on non-critical vs critical days when quota is active
        daily_quota_cap = quota_left
        if policy_idx == 3 && !fixed_gross_schedule && quota_left > 0.0 && rem_w_p3[d] > 1e-12
          sum_day_w = day_w_p3[d].first(n_fields).sum(0.0)
          pace = quota_left * (sum_day_w / rem_w_p3[d]) * 1.30
          daily_quota_cap = pace if pace < daily_quota_cap
        end

        # Step 1: Enforce branch daily capacities proportionally per branch
        b_scales = [1.0, 1.0, 1.0]
        bi = 0
        while bi < 3
          if b_reqs[bi] > caps[bi] && b_reqs[bi] > 1e-12
            b_scales[bi] = caps[bi] / b_reqs[bi]
          end
          bi += 1
        end

        capped_tot = 0.0
        f = 0
        while f < n_fields
          val = req_gross[f] * b_scales[f / 4]
          granted_gross[f] = val
          capped_tot += val
          f += 1
        end

        # Step 2: Enforce reservoir seasonal/daily quota proportionally (never breaks branch caps)
        q_scale = (capped_tot > daily_quota_cap && capped_tot > 1e-12) ? (daily_quota_cap / capped_tot) : 1.0

        day_withdrawn = 0.0; day_loss = 0.0; day_deliv = 0.0
        day_et_act = 0.0; day_soil_sum = 0.0; day_ks_sum = 0.0
        b_used = [0.0, 0.0, 0.0]

        f = 0
        while f < n_fields
          bi = f / 4
          gg = granted_gross[f] * q_scale
          b_used[bi] += gg
          loss_m3 = gg * losses[bi]
          deliv_m3 = gg - loss_m3
          deliv_mm = deliv_m3 / mm_to_m3

          day_withdrawn += gg
          day_loss += loss_m3
          day_deliv += deliv_m3
          deliv_field_mm[f] += deliv_mm

          s_mid = s_soil[f] + p_eff_d + deliv_mm
          perc = s_mid > taw ? (s_mid - taw) : 0.0
          s_wet = s_mid - perc

          sc = scheds[f]
          ph_d = sc[:daily_phase][d]
          et_pot = et0_d * sc[:daily_kc][d]
          ks = if raw_lim > 1e-12
                 s_wet >= raw_lim ? 1.0 : (s_wet / raw_lim)
               else
                 1.0
               end
          ks = 0.0 if ks < 0.0
          ks = 1.0 if ks > 1.0

          et_cand = et_pot * ks
          et_act = et_cand < s_wet ? et_cand : s_wet
          s_next = s_wet - et_act
          s_soil[f] = s_next

          et_act_phase[f][ph_d] += et_act
          et_pot_phase[f][ph_d] += et_pot
          et_act_tot_m3 += et_act * mm_to_m3
          et_pot_tot_m3 += et_pot * mm_to_m3
          deep_perc_tot_m3 += perc * mm_to_m3

          stress_days[f] += 1 if ks < 0.999999 && et_pot > 1e-9
          day_et_act += et_act
          day_soil_sum += s_next
          day_ks_sum += ks
          f += 1
        end

        bi = 0
        while bi < 3
          if caps[bi] > 1e-12
            u = b_used[bi] / caps[bi]
            max_branch_util = u if u > max_branch_util
          elsif b_used[bi] > 1e-12
            max_branch_util = Float::INFINITY
          end
          bi += 1
        end

        quota_left -= day_withdrawn
        quota_left = 0.0 if quota_left < 0.0 && quota_left > -1e-9
        withdrawal_tot_m3 += day_withdrawn
        canal_loss_tot_m3 += day_loss
        deliv_tot_m3 += day_deliv

        if record_trace
          trace_rain[d] = rain_d
          trace_irrig[d] = day_deliv / (mm_to_m3 * n_fields)
          trace_et_act[d] = day_et_act / n_fields
          trace_soil[d] = day_soil_sum / n_fields
          trace_stress[d] = 1.0 - (day_ks_sum / n_fields)
          trace_loss[d] = day_loss
        end
        d += 1
      end

      field_yields = Array.new(n_fields) do |f|
        sc = scheds[f]
        y = 1.0
        4.times do |pid|
          pot_p = et_pot_phase[f][pid]
          act_p = et_act_phase[f][pid]
          eta = pot_p > 1e-12 ? (act_p / pot_p) : 1.0
          pf = 1.0 - sc[:ky][pid] * (1.0 - eta)
          pf = 0.0 if pf < 0.0
          pf = 1.0 if pf > 1.0
          y *= pf
        end
        y
      end

      s_final_tot_m3 = s_soil.sum(0.0) * mm_to_m3
      res_root_m3 = (s_init_tot_m3 + p_eff_tot_m3 + deliv_tot_m3) - (et_act_tot_m3 + deep_perc_tot_m3 + s_final_tot_m3)
      res_canal_m3 = withdrawal_tot_m3 - (canal_loss_tot_m3 + deliv_tot_m3)
      res_rain_m3 = rain_raw_tot_m3 - (p_eff_tot_m3 + surf_runoff_tot_m3)
      denom = [s_init_tot_m3 + rain_raw_tot_m3 + withdrawal_tot_m3, 1.0].max
      max_rel_res = [res_root_m3.abs, res_canal_m3.abs, res_rain_m3.abs].max / denom

      mean_y = Stats.mean(field_yields)
      mean_p_eff_mm = p_eff_tot_m3 / (mm_to_m3 * n_fields)
      mean_deliv_mm = deliv_tot_m3 / (mm_to_m3 * n_fields)
      mean_et_act_mm = et_act_tot_m3 / (mm_to_m3 * n_fields)
      mean_et_pot_mm = et_pot_tot_m3 / (mm_to_m3 * n_fields)
      wp_total = (mean_p_eff_mm + mean_deliv_mm) > 1e-9 ? (mean_y / ((mean_p_eff_mm + mean_deliv_mm) / 100.0)) : 0.0
      et_rel = mean_et_pot_mm > 1e-12 ? (mean_et_act_mm / mean_et_pot_mm) : 1.0
      branch_yields = if n_fields == 12
                        [0, 1, 2].map { |b| Stats.mean(field_yields[(b * 4)...(b * 4 + 4)]) }
                      else
                        [mean_y]
                      end

      {
        rain_raw_m3: rain_raw_tot_m3,
        rain_eff_m3: p_eff_tot_m3,
        surf_runoff_m3: surf_runoff_tot_m3,
        withdrawal_m3: withdrawal_tot_m3,
        canal_loss_m3: canal_loss_tot_m3,
        irrig_deliv_m3: deliv_tot_m3,
        et_act_m3: et_act_tot_m3,
        et_pot_m3: et_pot_tot_m3,
        deep_perc_m3: deep_perc_tot_m3,
        s_init_m3: s_init_tot_m3,
        s_final_m3: s_final_tot_m3,
        mean_soil_final_mm: s_final_tot_m3 / (mm_to_m3 * n_fields),
        mean_deliv_mm: mean_deliv_mm,
        mean_et_act_mm: mean_et_act_mm,
        mean_et_pot_mm: mean_et_pot_mm,
        mean_stress_days: Stats.mean(stress_days),
        mean_yield_idx: mean_y,
        min_yield_idx: field_yields.min || 0.0,
        field_yields: field_yields,
        branch_yields: branch_yields,
        field_deliv_mm: deliv_field_mm,
        req_net_field_mm: req_net_field_mm,
        req_gross_m3: req_gross_tot_m3,
        wp_idx_per_100mm: wp_total,
        et_reliability: et_rel,
        quota_used_frac: quota_m3 > 1e-9 ? (withdrawal_tot_m3 / quota_m3) : 0.0,
        jain_yield_equity: Stats.jain_equity(field_yields),
        gini_yield: Stats.gini_coeff(field_yields),
        jain_alloc_equity: Stats.jain_equity(deliv_field_mm),
        max_branch_util: max_branch_util,
        abs_root_res_m3: res_root_m3.abs,
        abs_canal_res_m3: res_canal_m3.abs,
        max_rel_residual: max_rel_res,
        trace: record_trace ? {
          rain_mm: trace_rain, irrig_mm: trace_irrig, et_act_mm: trace_et_act,
          soil_mm: trace_soil, stress: trace_stress, canal_loss_m3: trace_loss
        } : nil
      }
    end
  end
end
