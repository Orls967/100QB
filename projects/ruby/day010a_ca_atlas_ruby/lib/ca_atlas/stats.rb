# frozen_string_literal: true

require 'zlib'

module CAAtlas
  # Summary statistics, information-theoretic metrics, FNV-1a hashing, and Zlib roundtrip.
  module Stats
    FNV_OFFSET = 14_695_981_039_346_656_037
    FNV_PRIME = 1_099_511_628_211
    MASK64 = 0xFFFFFFFFFFFFFFFF

    POP16 = Array.new(65_536) do |x|
      c = 0
      v = x
      while v.positive?
        v &= (v - 1)
        c += 1
      end
      c
    end.freeze

    module_function

    # Fast exact population count (Hamming weight) for arbitrarily wide Integer bitsets.
    def popcount(n)
      return 0 if n <= 0

      c = 0
      v = n
      while v.positive?
        c += POP16[v & 0xFFFF]
        v >>= 16
      end
      c
    end

    def mean(xs)
      return 0.0 if xs.empty?

      xs.sum(0.0) / xs.length
    end

    def variance(xs)
      n = xs.length
      return 0.0 if n <= 1

      m = mean(xs)
      xs.sum(0.0) { |x| (x - m) * (x - m) } / (n - 1)
    end

    def sd(xs)
      Math.sqrt(variance(xs))
    end

    def se_iid(xs)
      n = xs.length
      return 0.0 if n <= 1

      Math.sqrt(variance(xs) / n)
    end

    def median_mad(xs)
      return [0.0, 0.0] if xs.empty?

      s = xs.sort
      n = s.length
      med = n.odd? ? s[n / 2] : 0.5 * (s[n / 2 - 1] + s[n / 2])
      devs = s.map { |x| (x - med).abs }.sort
      mad = n.odd? ? devs[n / 2] : 0.5 * (devs[n / 2 - 1] + devs[n / 2])
      [med, mad]
    end

    def pearson_corr(xs, ys)
      n = xs.length
      return 0.0 if n < 2

      mx = mean(xs)
      my = mean(ys)
      sxx = 0.0
      syy = 0.0
      sxy = 0.0
      n.times do |i|
        dx = xs[i] - mx
        dy = ys[i] - my
        sxx += dx * dx
        syy += dy * dy
        sxy += dx * dy
      end
      den = Math.sqrt(sxx * syy)
      den > 1e-30 ? (sxy / den) : 0.0
    end

    # Average-tie fractional ranks for Spearman rank correlation.
    def fractional_ranks(xs)
      n = xs.length
      order = (0...n).sort_by { |i| xs[i] }
      ranks = Array.new(n, 0.0)
      i = 0
      while i < n
        j = i
        j += 1 while j + 1 < n && xs[order[j + 1]] == xs[order[i]]
        avg_rank = 0.5 * (i + j) + 1.0
        (i..j).each { |k| ranks[order[k]] = avg_rank }
        i = j + 1
      end
      ranks
    end

    def spearman_corr(xs, ys)
      return 0.0 if xs.length < 2

      pearson_corr(fractional_ranks(xs), fractional_ranks(ys))
    end

    # Shannon entropy (base 2) of a count vector or frequency hash.
    def shannon_entropy(counts)
      total = 0.0
      vals = counts.is_a?(Hash) ? counts.values : counts
      vals.each { |v| total += v.to_f }
      return 0.0 if total <= 0.0

      h = 0.0
      vals.each do |v|
        next if v <= 0

        p = v.to_f / total
        h -= p * Math.log2(p)
      end
      h
    end

    # Circular block entropy H_k (in bits) and normalized H_k / k for a binary bitset row.
    def block_entropy_bits(row, width, k)
      return 0.0 if width <= 0 || k <= 0

      ext = row | ((row & ((1 << k) - 1)) << width)
      mask = (1 << k) - 1
      counts = Hash.new(0)
      width.times do |i|
        counts[(ext >> i) & mask] += 1
      end
      shannon_entropy(counts)
    end

    # Circular block entropy H_k (in bits) for an integer-state array (e.g. 3-color CA).
    def array_block_entropy(row, k, alphabet_size: 3)
      w = row.length
      return 0.0 if w <= 0 || k <= 0

      counts = Hash.new(0)
      w.times do |i|
        code = 0
        k.times do |d|
          code = code * alphabet_size + row[(i + d) % w]
        end
        counts[code] += 1
      end
      shannon_entropy(counts)
    end

    # Pack a spacetime grid (rows of Integer bitsets of width W) into ASCII-8BIT bytes
    # and compress with Zlib::Deflate, returning compression ratio and roundtrip flag.
    def compress_spacetime_zlib(rows, width)
      bytes_per_row = (width + 7) / 8
      raw = +''
      raw.force_encoding(Encoding::ASCII_8BIT)
      rows.each do |row|
        bytes_per_row.times do |b|
          raw << ((row >> (b * 8)) & 0xFF)
        end
      end
      comp = Zlib::Deflate.deflate(raw, Zlib::DEFAULT_COMPRESSION)
      decomp = Zlib::Inflate.inflate(comp)
      exact = (decomp == raw)
      raw_b = raw.bytesize
      comp_b = comp.bytesize
      {
        raw_bytes: raw_b,
        comp_bytes: comp_b,
        ratio: raw_b.positive? ? (comp_b.to_f / raw_b) : 0.0,
        inverse_ratio: comp_b.positive? ? (raw_b.to_f / comp_b) : 0.0,
        exact_roundtrip: exact
      }
    end

    # Pack generic 2D/1D byte arrays (for 3-color or 2D rows) into Zlib and verify roundtrip.
    def compress_bytes_zlib(raw_bytes_str)
      raw = raw_bytes_str.b
      comp = Zlib::Deflate.deflate(raw, Zlib::DEFAULT_COMPRESSION)
      decomp = Zlib::Inflate.inflate(comp)
      raw_b = raw.bytesize
      comp_b = comp.bytesize
      {
        raw_bytes: raw_b,
        comp_bytes: comp_b,
        ratio: raw_b.positive? ? (comp_b.to_f / raw_b) : 0.0,
        exact_roundtrip: (decomp == raw)
      }
    end

    # FNV-1a 64-bit hash over byte sequence.
    def fnv1a_bytes(str, init = FNV_OFFSET)
      h = init
      str.each_byte do |b|
        h = ((h ^ b) * FNV_PRIME) & MASK64
      end
      h
    end

    def fnv1a_hex(str)
      format('%016x', fnv1a_bytes(str))
    end
  end
end
