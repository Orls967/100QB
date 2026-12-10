# frozen_string_literal: true

module Nomos
  MASK64 = 0xFFFFFFFFFFFFFFFF

  # 64-bit SplitMix64 generator used to seed Xoshiro256PP.
  class SplitMix64
    def initialize(seed)
      @state = seed & MASK64
    end

    def next_u64
      @state = (@state + 0x9E3779B97F4A7C15) & MASK64
      z = @state
      z = ((z ^ (z >> 30)) * 0xBF58476D1CE4E5B9) & MASK64
      z = ((z ^ (z >> 27)) * 0x94D049BB133111EB) & MASK64
      (z ^ (z >> 31)) & MASK64
    end
  end

  # Per-replication deterministic xoshiro256++ PRNG (RB-05).
  class Xoshiro256PP
    def initialize(seed)
      sm = SplitMix64.new(seed)
      @s0 = sm.next_u64
      @s1 = sm.next_u64
      @s2 = sm.next_u64
      @s3 = sm.next_u64
      @has_spare = false
      @spare = 0.0
    end

    def rotl(x, k)
      ((x << k) | (x >> (64 - k))) & MASK64
    end

    def next_u64
      sum = (@s0 + @s3) & MASK64
      result = (rotl(sum, 23) + @s0) & MASK64
      t = (@s1 << 17) & MASK64

      @s2 ^= @s0
      @s3 ^= @s1
      @s1 ^= @s2
      @s0 ^= @s3

      @s2 ^= t
      @s3 = rotl(@s3, 45)
      result
    end

    def next_uniform
      u = next_u64 >> 11
      (u + 0.5) * (2.0**-53)
    end

    # Marsaglia polar method for standard normal variates.
    def next_normal
      if @has_spare
        @has_spare = false
        return @spare
      end
      loop do
        u = 2.0 * next_uniform - 1.0
        v = 2.0 * next_uniform - 1.0
        s = u * u + v * v
        next if s >= 1.0 || s <= 0.0

        mul = Math.sqrt(-2.0 * Math.log(s) / s)
        @spare = v * mul
        @has_spare = true
        return u * mul
      end
    end
  end
end
