# frozen_string_literal: true

module Harmonia
  MASK64 = 0xFFFFFFFFFFFFFFFF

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

  class Xoshiro256PP
    def initialize(seed)
      sm = SplitMix64.new(seed)
      @s = [sm.next_u64, sm.next_u64, sm.next_u64, sm.next_u64]
    end

    def rotl(x, k)
      ((x << k) | (x >> (64 - k))) & MASK64
    end

    def next_u64
      res = (rotl((@s[0] + @s[3]) & MASK64, 23) + @s[0]) & MASK64
      t = (@s[1] << 17) & MASK64
      @s[2] ^= @s[0]
      @s[3] ^= @s[1]
      @s[1] ^= @s[2]
      @s[0] ^= @s[3]
      @s[2] ^= t
      @s[3] = rotl(@s[3], 45)
      res
    end

    def next_uniform
      u = next_u64 >> 11
      (u + 0.5) * (2.0**-53)
    end

    def next_normal
      loop do
        u1 = 2.0 * next_uniform - 1.0
        u2 = 2.0 * next_uniform - 1.0
        r2 = u1 * u1 + u2 * u2
        if r2 > 0.0 && r2 < 1.0
          scale = Math.sqrt(-2.0 * Math.log(r2) / r2)
          return u1 * scale
        end
      end
    end
  end

  def self.derive_seed(base_seed, task_id, rep_id)
    sm = SplitMix64.new((base_seed ^ ((task_id * 0x9E3779B97F4A7C15) & MASK64)) & MASK64)
    h = (sm.next_u64 ^ ((rep_id * 0xBF58476D1CE4E5B9) & MASK64)) & MASK64
    SplitMix64.new(h).next_u64
  end
end
