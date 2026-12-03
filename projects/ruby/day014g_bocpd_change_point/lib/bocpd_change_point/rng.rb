# frozen_string_literal: true

module BocpdChangePoint
  # Deterministic 64-bit PRNG: SplitMix64 seeding -> xoshiro256++
  class Rng
    MASK64 = 0xFFFF_FFFF_FFFF_FFFF
    INV_2_53 = 1.0 / (1 << 53)

    def self.splitmix64(state)
      z = (state + 0x9E37_79B9_7F4A_7C15) & MASK64
      z = ((z ^ (z >> 30)) * 0xBF58_476D_1CE4_E5B9) & MASK64
      z = ((z ^ (z >> 27)) * 0x94D0_49BB_1331_11EB) & MASK64
      [z, (z ^ (z >> 31)) & MASK64]
    end

    def self.fnv1a_64(bytes)
      h = 0xCBF2_9CE4_8422_2325
      bytes.each_byte do |b|
        h = ((h ^ b) * 0x0100_0000_01B3) & MASK64
      end
      h
    end

    def self.seed_for(base_seed, cell_index, rep_index = 0)
      payload = [base_seed, cell_index, rep_index].pack('Q<Q<Q<')
      fnv1a_64(payload)
    end

    def initialize(seed)
      sm = seed & MASK64
      @s0 = 0
      @s1 = 0
      @s2 = 0
      @s3 = 0
      sm, @s0 = Rng.splitmix64(sm)
      sm, @s1 = Rng.splitmix64(sm)
      sm, @s2 = Rng.splitmix64(sm)
      _, @s3 = Rng.splitmix64(sm)
      @s0 = 1 if (@s0 | @s1 | @s2 | @s3).zero?
      @has_spare = false
      @spare = 0.0
    end

    def next_u64
      sum = (@s0 + @s3) & MASK64
      rot = ((sum << 23) | (sum >> 41)) & MASK64
      result = (rot + @s0) & MASK64

      t = (@s1 << 17) & MASK64
      @s2 ^= @s0
      @s3 ^= @s1
      @s1 ^= @s2
      @s0 ^= @s3
      @s2 ^= t
      @s3 = ((@s3 << 45) | (@s3 >> 19)) & MASK64
      result
    end

    def uniform01
      (next_u64 >> 11) * INV_2_53
    end

    def uniform_open01
      u = uniform01
      u.zero? ? INV_2_53 : u
    end

    def rand_index(n)
      raise ArgumentError, 'n must be positive' if n <= 0

      (uniform01 * n).to_i % n
    end

    def normal
      if @has_spare
        @has_spare = false
        return @spare
      end
      u1 = uniform_open01
      u2 = uniform01
      r = Math.sqrt(-2.0 * Math.log(u1))
      theta = 2.0 * Math::PI * u2
      @spare = r * Math.sin(theta)
      @has_spare = true
      r * Math.cos(theta)
    end

    # Marsaglia & Tsang (2000) Gamma(shape, scale)
    def gamma(shape, scale = 1.0)
      if shape < 1.0
        u = uniform_open01
        return gamma(shape + 1.0, scale) * (u**(1.0 / shape))
      end
      d = shape - (1.0 / 3.0)
      c = 1.0 / Math.sqrt(9.0 * d)
      loop do
        x = normal
        v = 1.0 + c * x
        next if v <= 0.0

        v = v * v * v
        u = uniform_open01
        x2 = x * x
        return d * v * scale if u < 1.0 - 0.0331 * x2 * x2
        return d * v * scale if Math.log(u) < 0.5 * x2 + d * (1.0 - v + Math.log(v))
      end
    end

    def chi2(df)
      gamma(0.5 * df, 2.0)
    end

    def student_t(df)
      z = normal
      v = chi2(df)
      z / Math.sqrt(v / df)
    end
  end
end
