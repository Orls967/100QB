# frozen_string_literal: true

require_relative 'stats'

module CAAtlas
  # Elementary Cellular Automata (rules 0..255): Array vs bit-parallel Integer engines,
  # ANF/QM Boolean minimization, V4 symmetries (Burnside), dynamics, and ring functional graphs.
  module ECA
    CANONICAL_CLASSES = {
      0 => 'Class 1', 255 => 'Class 1', 8 => 'Class 1', 32 => 'Class 1', 160 => 'Class 1', 128 => 'Class 1',
      4 => 'Class 2', 108 => 'Class 2', 30 => 'Class 3', 45 => 'Class 3', 90 => 'Class 3L', 150 => 'Class 3L'
    }.freeze
    LINEAR_RULES = [0, 60, 90, 102, 150, 170, 204, 240].freeze

    module_function

    def truth_table(rule)
      Array.new(8) { |i| (rule >> i) & 1 }
    end

    def step_array(rule, arr)
      w = arr.length
      out = Array.new(w, 0)
      i = 0
      while i < w
        out[i] = (rule >> ((arr[(i - 1) % w] << 2) | (arr[i] << 1) | arr[(i + 1) % w])) & 1
        i += 1
      end
      out
    end

    def step_array_lut(lut, arr)
      w = arr.length
      return [] if w.zero?

      out = Array.new(w, 0)
      out[0] = lut[(arr[w - 1] << 2) | (arr[0] << 1) | arr[1 % w]]
      i = 1
      while i < w - 1
        out[i] = lut[(arr[i - 1] << 2) | (arr[i] << 1) | arr[i + 1]]
        i += 1
      end
      out[w - 1] = lut[(arr[w - 2] << 2) | (arr[w - 1] << 1) | arr[0]] if w > 1
      out
    end

    def array_to_bitset(arr)
      b = 0
      arr.each_with_index { |v, i| b |= (1 << i) unless v.zero? }
      b
    end

    def bitset_to_array(bits, width)
      Array.new(width) { |i| (bits >> i) & 1 }
    end

    def step_bitset_8term(rule, row, width, mask = (1 << width) - 1)
      return 0 if rule.zero?
      return mask if rule == 255

      l = ((row << 1) | (row >> (width - 1))) & mask
      rt = (row >> 1) | ((row & 1) << (width - 1))
      nl = l ^ mask; nc = row ^ mask; nrt = rt ^ mask
      out = 0
      out |= (l & row & rt) if (rule & 128) != 0
      out |= (l & row & nrt) if (rule & 64) != 0
      out |= (l & nc & rt) if (rule & 32) != 0
      out |= (l & nc & nrt) if (rule & 16) != 0
      out |= (nl & row & rt) if (rule & 8) != 0
      out |= (nl & row & nrt) if (rule & 4) != 0
      out |= (nl & nc & rt) if (rule & 2) != 0
      out |= (nl & nc & nrt) if (rule & 1) != 0
      out
    end

    def anf_coeffs(rule)
      a = Array.new(8) { |i| (rule >> i) & 1 }
      3.times do |bit|
        step = 1 << bit
        8.times { |i| a[i] ^= a[i ^ step] if (i & step) != 0 }
      end
      coeff = 0
      8.times { |i| coeff |= (1 << i) unless a[i].zero? }
      coeff
    end

    def qm_minimal_sop(rule)
      return [] if rule.zero?
      return [[0, 0]] if rule == 255

      minterms = (0..7).select { |m| ((rule >> m) & 1) == 1 }
      terms = minterms.map { |m| [7, m] }
      primes = []
      loop do
        used = {}; next_terms = []
        terms.each_with_index do |(cm1, vm1), i|
          ((i + 1)...terms.length).each do |j|
            cm2, vm2 = terms[j]
            next unless cm1 == cm2

            diff = vm1 ^ vm2
            next unless diff.positive? && (diff & (diff - 1)).zero?

            used[i] = used[j] = true
            cand = [cm1 & ~diff, vm1 & (cm1 & ~diff)]
            next_terms << cand unless next_terms.include?(cand)
          end
        end
        terms.each_with_index { |t, i| primes << t unless used[i] || primes.include?(t) }
        break if next_terms.empty?

        terms = next_terms
      end

      covers = primes.map do |cm, vm|
        cov = 0
        minterms.each_with_index { |m, idx| cov |= (1 << idx) if (m & cm) == vm }
        cov
      end
      full = (1 << minterms.length) - 1
      best = nil
      n_p = primes.length
      (1...(1 << n_p)).each do |sub|
        cov = 0; cost = 0
        n_p.times do |pi|
          next if ((sub >> pi) & 1).zero?

          cov |= covers[pi]
          cost += Stats.popcount(primes[pi][0]) + 1
        end
        next unless cov == full

        if best.nil? || cost < best[0]
          best = [cost, (0...n_p).select { |pi| ((sub >> pi) & 1) == 1 }.map { |pi| primes[pi] }]
        end
      end
      best ? best[1] : []
    end

    def build_min_circuit(rule)
      return { mode: :const0, ops: 0, expr: '0' } if rule.zero?
      return { mode: :const1, ops: 0, expr: '1' } if rule == 255

      anf = anf_coeffs(rule)
      anf_terms = (0..7).select { |m| ((anf >> m) & 1) == 1 }
      anf_ops = [anf_terms.length - 1, 0].max + anf_terms.sum { |m| [Stats.popcount(m) - 1, 0].max }
      anf_expr = anf_terms.map do |m|
        next '1' if m.zero?

        [[4, 'L'], [2, 'C'], [1, 'R']].filter_map { |b, s| s if (m & b) != 0 }.join('&')
      end.join(' ^ ')

      sop = qm_minimal_sop(rule)
      neg_needed = 0
      sop.each { |cm, vm| neg_needed |= (cm & ~vm) }
      sop_ops = Stats.popcount(neg_needed) + [sop.length - 1, 0].max + sop.sum { |cm, _| [Stats.popcount(cm) - 1, 0].max }
      sop_expr = sop.map do |cm, vm|
        next '1' if cm.zero?

        [[4, 'L'], [2, 'C'], [1, 'R']].filter_map { |b, s| ((vm & b).zero? ? "~#{s}" : s) if (cm & b) != 0 }.join('&')
      end.join(' | ')

      if anf_ops <= sop_ops
        { mode: :anf, anf: anf, ops: anf_ops, expr: anf_expr }
      else
        { mode: :sop, sop: sop, neg_mask: neg_needed, ops: sop_ops, expr: sop_expr }
      end
    end

    MIN_CIRCUITS = Array.new(256) { |r| build_min_circuit(r) }.freeze

    def step_bitset_min(rule, row, width, mask = (1 << width) - 1)
      circ = MIN_CIRCUITS[rule]
      mode = circ[:mode]
      return 0 if mode == :const0
      return mask if mode == :const1

      l = ((row << 1) | (row >> (width - 1))) & mask
      rt = (row >> 1) | ((row & 1) << (width - 1))
      if mode == :anf
        anf = circ[:anf]
        out = (anf & 1) != 0 ? mask : 0
        out ^= rt if (anf & 2) != 0
        out ^= row if (anf & 4) != 0
        out ^= (row & rt) if (anf & 8) != 0
        out ^= l if (anf & 16) != 0
        out ^= (l & rt) if (anf & 32) != 0
        out ^= (l & row) if (anf & 64) != 0
        out ^= (l & row & rt) if (anf & 128) != 0
        return out
      end

      neg = circ[:neg_mask]
      nl = (neg & 4) != 0 ? (l ^ mask) : 0
      nc = (neg & 2) != 0 ? (row ^ mask) : 0
      nrt = (neg & 1) != 0 ? (rt ^ mask) : 0
      out = 0
      circ[:sop].each do |cm, vm|
        term = mask
        term &= ((vm & 4) != 0 ? l : nl) if (cm & 4) != 0
        term &= ((vm & 2) != 0 ? row : nc) if (cm & 2) != 0
        term &= ((vm & 1) != 0 ? rt : nrt) if (cm & 1) != 0
        out |= term
      end
      out
    end

    def simulate_bitset(rule, init_row, width, steps)
      mask = (1 << width) - 1
      rows = Array.new(steps)
      cur = init_row & mask
      rows[0] = cur
      t = 1
      while t < steps
        cur = step_bitset_min(rule, cur, width, mask)
        rows[t] = cur
        t += 1
      end
      rows
    end

    def reflect_rule(rule)
      out = 0
      8.times do |k|
        rk = ((k & 1) << 2) | (k & 2) | ((k >> 2) & 1)
        out |= (((rule >> rk) & 1) << k)
      end
      out
    end

    def complement_rule(rule)
      out = 0
      8.times { |k| out |= ((1 - ((rule >> (7 - k)) & 1)) << k) }
      out
    end

    def reflect_comp_rule(rule)
      complement_rule(reflect_rule(rule))
    end

    def burnside_class_count(ops)
      fixed = ops.map { |op| (0..255).count { |r| op.call(r) == r } }
      { group_order: ops.length, fixed_counts: fixed, classes: fixed.sum / ops.length.to_f }
    end

    def enumerate_orbits(ops)
      seen = Array.new(256, false)
      orbits = []
      256.times do |r|
        next if seen[r]

        members = ops.map { |op| op.call(r) }.uniq.sort
        members.each { |m| seen[m] = true }
        orbits << { canon: members.first, members: members, size: members.length }
      end
      orbits
    end

    def rule90_pascal_counts(t_max)
      width = 2 * t_max + 5
      mask = (1 << width) - 1
      row = 1 << (t_max + 2)
      (0..t_max).map do |t|
        obs = Stats.popcount(row)
        exp = 1 << Stats.popcount(t)
        l = ((row << 1) | (row >> (width - 1))) & mask
        rt = (row >> 1) | ((row & 1) << (width - 1))
        row = l ^ rt
        [t, obs, exp, obs - exp]
      end
    end

    def test_additivity(rule, width: 64, steps: 3, n_trials: 10_000, rng:)
      mask = (1 << width) - 1
      violations = 0
      n_trials.times do
        fx = RNG.random_bits(width, 0.5, rng)
        fy = RNG.random_bits(width, 0.5, rng)
        fxy = fx ^ fy
        steps.times do
          fx = step_bitset_min(rule, fx, width, mask)
          fy = step_bitset_min(rule, fy, width, mask)
          fxy = step_bitset_min(rule, fxy, width, mask)
        end
        violations += 1 if fxy != (fx ^ fy)
      end
      { rule: rule, trials: n_trials, violations: violations, violation_frac: violations.to_f / n_trials }
    end

    def traffic_flux(rule, width:, rho:, trans_steps:, meas_steps: 40, n_rep: 30, rng:, canonical_k: true)
      mask = (1 << width) - 1
      k_cars = (rho * width).round
      fluxes = Array.new(n_rep) do
        row = canonical_k ? RNG.random_fixed_weight_bits(width, k_cars, rng) : RNG.random_bits(width, rho, rng)
        trans_steps.times { row = step_bitset_min(rule, row, width, mask) }
        acc = 0.0
        meas_steps.times do
          rt = (row >> 1) | ((row & 1) << (width - 1))
          acc += Stats.popcount(row & (rt ^ mask)).to_f / width
          row = step_bitset_min(rule, row, width, mask)
        end
        acc / meas_steps
      end
      exact_rho = canonical_k ? (k_cars.to_f / width) : rho
      { rho_target: rho, rho_actual: exact_rho, flux_mean: Stats.mean(fluxes),
        flux_se: Stats.se_iid(fluxes), flux_theory: [exact_rho, 1.0 - exact_rho].min }
    end

    def measure_damage_spreading(rule, width: 256, steps: 64, n_rep: 24, rng:)
      mask = (1 << width) - 1; center = width / 2; flip = 1 << center; half_w = width / 2
      fracs = []; excesses = []; speeds = []
      n_rep.times do
        x = RNG.random_bits(width, 0.5, rng); xp = x ^ flip
        steps.times do
          x = step_bitset_min(rule, x, width, mask)
          xp = step_bitset_min(rule, xp, width, mask)
        end
        delta = x ^ xp; pop = Stats.popcount(delta)
        fracs << (pop.to_f / width)
        excesses << ([pop - 1, 0].max.to_f / width)
        if delta.zero?
          speeds << 0.0
        else
          min_dx = width; max_dx = -width; v = delta; idx = 0
          while v.positive?
            if (v & 1) == 1
              dx = ((idx - center + half_w) % width) - half_w
              min_dx = dx if dx < min_dx
              max_dx = dx if dx > max_dx
            end
            v >>= 1; idx += 1
          end
          speeds << ((max_dx - min_dx).to_f / (2.0 * steps))
        end
      end
      { damage_frac_mean: Stats.mean(fracs), damage_frac_se: Stats.se_iid(fracs),
        excess_damage_mean: Stats.mean(excesses), excess_damage_se: Stats.se_iid(excesses),
        spread_speed_mean: Stats.mean(speeds), spread_speed_se: Stats.se_iid(speeds) }
    end

    def ring_cycle_structure(rule, width)
      n_states = 1 << width; mask = n_states - 1
      succ = Array.new(n_states); rem_in = Array.new(n_states, 0)
      n_states.times do |s|
        nx = step_bitset_min(rule, s, width, mask)
        succ[s] = nx; rem_in[nx] += 1
      end
      queue = (0...n_states).select { |s| rem_in[s].zero? }
      n_goe = queue.length
      order = []; qh = 0
      while qh < queue.length
        u = queue[qh]; qh += 1; order << u
        v = succ[u]; rem_in[v] -= 1
        queue << v if rem_in[v].zero?
      end
      comp_id = Array.new(n_states, -1); dist = Array.new(n_states, 0)
      cycle_lens = []; comp_sizes = []
      n_states.times do |s|
        next unless rem_in[s].positive? && comp_id[s] == -1

        cid = cycle_lens.length; clen = 0; cur = s
        while comp_id[cur] == -1
          comp_id[cur] = cid; clen += 1; cur = succ[cur]
        end
        cycle_lens << clen; comp_sizes << clen
      end
      max_trans = 0; trans_sum = 0
      (order.length - 1).downto(0) do |i|
        u = order[i]; v = succ[u]; cid = comp_id[v]
        comp_id[u] = cid; d = dist[v] + 1; dist[u] = d
        comp_sizes[cid] += 1; trans_sum += d; max_trans = d if d > max_trans
      end
      pairs = cycle_lens.each_index.map { |ci| [cycle_lens[ci], comp_sizes[ci]] }.sort
      { width: width, n_states: n_states, total_covered: comp_sizes.sum, n_components: cycle_lens.length,
        n_goe: n_goe, n_fixed: pairs.count { |cl, _| cl == 1 }, max_cycle: cycle_lens.max || 0,
        max_transient: max_trans, mean_transient: trans_sum.to_f / n_states, signature: pairs }
    end
  end
end
