# frozen_string_literal: true

require_relative 'eca'

module CAAtlas
  # Exact de Bruijn graph B(2,2) analysis for ECA rules: transfer matrices M0, M1,
  # periodic preimage counts, subset DFA topological entropy, Hedlund balance, and Z-injectivity.
  module DeBruijn
    IDENT4 = [1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1].freeze

    module_function

    def transfer_matrices(rule)
      m0 = Array.new(16, 0); m1 = Array.new(16, 0)
      4.times do |u|
        b = u & 1
        2.times do |c|
          v = (b << 1) | c
          out = (rule >> ((u << 1) | c)) & 1
          (out.zero? ? m0 : m1)[u * 4 + v] += 1
        end
      end
      [m0, m1]
    end

    def matmul4(a, b)
      c = Array.new(16, 0)
      4.times do |i|
        r = i * 4; a0 = a[r]; a1 = a[r + 1]; a2 = a[r + 2]; a3 = a[r + 3]
        4.times { |j| c[r + j] = a0 * b[j] + a1 * b[4 + j] + a2 * b[8 + j] + a3 * b[12 + j] }
      end
      c
    end

    def transpose4(m)
      [m[0], m[4], m[8], m[12], m[1], m[5], m[9], m[13], m[2], m[6], m[10], m[14], m[3], m[7], m[11], m[15]]
    end

    def trace_prod_with_t(a, bt)
      a[0] * bt[0] + a[1] * bt[1] + a[2] * bt[2] + a[3] * bt[3] +
        a[4] * bt[4] + a[5] * bt[5] + a[6] * bt[6] + a[7] * bt[7] +
        a[8] * bt[8] + a[9] * bt[9] + a[10] * bt[10] + a[11] * bt[11] +
        a[12] * bt[12] + a[13] * bt[13] + a[14] * bt[14] + a[15] * bt[15]
    end

    def prefix_table(m0, m1, len)
      tbl = [IDENT4.dup]
      len.times { tbl = tbl.flat_map { |pm| [matmul4(pm, m0), matmul4(pm, m1)] } }
      tbl
    end

    def compare_preimages_exhaustive(rule, width)
      n_states = 1 << width; mask = n_states - 1
      bf = Array.new(n_states, 0)
      x = 0
      while x < n_states
        bf[ECA.step_bitset_min(rule, x, width, mask)] += 1
        x += 1
      end

      m0, m1 = transfer_matrices(rule)
      n1 = width / 2; n2 = width - n1
      pref = prefix_table(m0, m1, n1)
      suff_t = prefix_table(m0, m1, n2).map { |sm| transpose4(sm) }

      rev_bits = ->(len) { Array.new(1 << len) { |p| r = 0; len.times { |i| r = (r << 1) | ((p >> i) & 1) }; r } }
      rev1 = rev_bits.call(n1); rev2 = rev_bits.call(n2)
      n1_mask = (1 << n1) - 1

      mismatches = 0; tm_goe = 0; bf_goe = 0; max_pre = 0; y = 0
      while y < n_states
        tm_c = trace_prod_with_t(pref[rev1[y & n1_mask]], suff_t[rev2[y >> n1]])
        bf_c = bf[y]
        mismatches += 1 if tm_c != bf_c
        tm_goe += 1 if tm_c.zero?
        bf_goe += 1 if bf_c.zero?
        max_pre = tm_c if tm_c > max_pre
        y += 1
      end
      { rule: rule, width: width, n_states: n_states, mismatches: mismatches,
        tm_goe: tm_goe, bf_goe: bf_goe, max_preimages: max_pre }
    end

    def hedlund_balance_info(rule, max_len: 5)
      pop3 = Stats.popcount(rule)
      return { pop3: pop3, simple_balanced: false, hedlund_balanced: false, min_block_pre: 0, max_block_pre: 8 } if pop3 != 4

      m0, m1 = transfer_matrices(rule)
      all_ok = true; min_p = 4; max_p = 4
      vecs = [[1, 1, 1, 1]]
      max_len.times do
        nxt = []
        vecs.each do |v|
          [m0, m1].each do |m|
            nv = [0, 0, 0, 0]
            4.times { |i| next if v[i].zero?; 4.times { |j| nv[j] += v[i] * m[i * 4 + j] } }
            tot = nv.sum
            min_p = tot if tot < min_p; max_p = tot if tot > max_p
            all_ok = false if tot != 4
            nxt << nv
          end
        end
        vecs = nxt
      end
      { pop3: pop3, simple_balanced: true, hedlund_balanced: all_ok, min_block_pre: min_p, max_block_pre: max_p }
    end

    def subset_dfa_and_entropy(rule, tol: 1e-10, max_iter: 2000)
      m0, m1 = transfer_matrices(rule)
      adj0 = Array.new(4, 0); adj1 = Array.new(4, 0)
      4.times { |u| 4.times { |v| adj0[u] |= (1 << v) if m0[u * 4 + v].positive?; adj1[u] |= (1 << v) if m1[u * 4 + v].positive? } }

      visited = { 15 => 0 }; states = [15]; trans = []; reaches_empty = false; qi = 0
      while qi < states.length
        sm = states[qi]
        edge = [adj0, adj1].map do |adj|
          ts = 0; 4.times { |u| ts |= adj[u] if ((sm >> u) & 1) == 1 }
          if ts.zero?
            reaches_empty = true; -1
          else
            visited[ts] ||= (states << ts).length - 1
          end
        end
        trans << edge; qi += 1
      end

      n = states.length; alive = Array.new(n, true)
      loop do
        changed = false
        n.times do |i|
          next unless alive[i] && !((trans[i][0] >= 0 && alive[trans[i][0]]) || (trans[i][1] >= 0 && alive[trans[i][1]]))

          alive[i] = false; changed = true
        end
        break unless changed
      end

      live_ids = (0...n).select { |i| alive[i] }
      if live_ids.empty?
        return { surjective_z: !reaches_empty, dfa_states: n, min_dfa_states: 0,
                 spectral_radius: 0.0, topological_entropy: 0.0, power_iters: 0, converged: true }
      end

      remap = {}; live_ids.each_with_index { |old_id, new_id| remap[old_id] = new_id }
      k = live_ids.length
      ltrans = live_ids.map { |oi| [0, 1].map { |b| trans[oi][b] >= 0 && alive[trans[oi][b]] ? remap[trans[oi][b]] : -1 } }

      part = Array.new(k, 0)
      loop do
        sigs = (0...k).map { |i| [ltrans[i][0] >= 0 ? part[ltrans[i][0]] : -1, ltrans[i][1] >= 0 ? part[ltrans[i][1]] : -1] }
        uniq = sigs.uniq
        np = sigs.map { |sg| uniq.index(sg) }
        break if np == part

        part = np
      end

      min_n = part.max + 1
      adj_mat = Array.new(min_n) { Array.new(min_n, 0.0) }
      seen_p = Array.new(min_n, false)
      k.times do |i|
        pid = part[i]; next if seen_p[pid]

        seen_p[pid] = true
        2.times { |b| adj_mat[pid][part[ltrans[i][b]]] += 1.0 if ltrans[i][b] >= 0 }
      end

      v = Array.new(min_n, 1.0 / Math.sqrt(min_n))
      prev_lam = 0.0; lam = 0.0; iters = 0; converged = false
      max_iter.times do |it|
        iters = it + 1
        w = Array.new(min_n) { |i| s = v[i]; min_n.times { |j| s += adj_mat[i][j] * v[j] }; s }
        num = 0.0; den = 0.0
        min_n.times { |i| num += w[i] * v[i]; den += v[i] * v[i] }
        lam = den > 0.0 ? (num / den) : 1.0
        norm = Math.sqrt(w.sum { |x| x * x })
        break if norm <= 1e-30

        v = w.map { |x| x / norm }
        if it.positive? && (lam - prev_lam).abs < tol
          converged = true; break
        end
        prev_lam = lam
      end

      rho = [lam - 1.0, 0.0].max
      { surjective_z: !reaches_empty, dfa_states: n, min_dfa_states: min_n, spectral_radius: rho,
        topological_entropy: rho > 1.0 ? Math.log2(rho) : 0.0, power_iters: iters, converged: converged }
    end

    def injective_z?(rule)
      edges = Array.new(16) { [] }
      4.times do |u|
        bu = u & 1
        4.times do |v|
          bv = v & 1; uv = u * 4 + v
          2.times do |cu|
            u2 = (bu << 1) | cu; fu = (rule >> ((u << 1) | cu)) & 1
            2.times do |cv|
              v2 = (bv << 1) | cv
              edges[uv] << (u2 * 4 + v2) if fu == ((rule >> ((v << 1) | cv)) & 1)
            end
          end
        end
      end

      alive = Array.new(16, true)
      loop do
        changed = false; in_deg = Array.new(16, 0)
        16.times { |s| next unless alive[s]; edges[s].each { |d| in_deg[d] += 1 if alive[d] } }
        16.times do |s|
          next unless alive[s] && (in_deg[s].zero? || edges[s].none? { |d| alive[d] })

          alive[s] = false; changed = true
        end
        break unless changed
      end
      (0..15).none? { |uv| alive[uv] && (uv / 4) != (uv % 4) }
    end
  end
end
