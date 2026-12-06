# frozen_string_literal: true

module EranosCredibility
  module RNG
    MASK64 = 0xFFFF_FFFF_FFFF_FFFF
    FNV_OFFSET = 14_695_981_039_346_656_037
    FNV_PRIME = 1_099_511_628_211

    def self.fnv1a_64(str)
      h = FNV_OFFSET
      str.each_byte do |b|
        h ^= b
        h = (h * FNV_PRIME) & MASK64
      end
      format('0x%016x', h)
    end

    class SplitMix64
      def initialize(seed)
        @state = seed & MASK64
      end

      def next_u64
        @state = (@state + 0x9E37_79B9_7F4A_7C15) & MASK64
        z = @state
        z = ((z ^ (z >> 30)) * 0xBF58_476D_1CE4_E5B9) & MASK64
        z = ((z ^ (z >> 27)) * 0x94D0_49BB_1331_11EB) & MASK64
        (z ^ (z >> 31)) & MASK64
      end
    end

    # xoshiro256++ PRNG seeded via SplitMix64 with 64-bit masked arithmetic
    class Xoshiro256PlusPlus
      def initialize(seed)
        sm = SplitMix64.new(seed ^ 0x4552_414E_4F53_3336)
        @s0 = sm.next_u64
        @s1 = sm.next_u64
        @s2 = sm.next_u64
        @s3 = sm.next_u64
        @has_spare = false
        @spare = 0.0
      end

      def next_u64
        sum = (@s0 + @s3) & MASK64
        rot = ((sum << 23) | (sum >> 41)) & MASK64
        res = (rot + @s0) & MASK64
        t = (@s1 << 17) & MASK64

        @s2 ^= @s0
        @s3 ^= @s1
        @s1 ^= @s2
        @s0 ^= @s3
        @s2 ^= t
        @s3 = ((@s3 << 45) | (@s3 >> 19)) & MASK64
        res
      end

      def next_f64
        (next_u64 >> 11) * (1.0 / (1 << 53))
      end

      def next_open01
        u = next_f64
        return 1e-12 if u < 1e-12
        return 1.0 - 1e-12 if u > 1.0 - 1e-12

        u
      end

      def normal(mean = 0.0, std = 1.0)
        if @has_spare
          @has_spare = false
          return mean + std * @spare
        end
        u1 = next_open01
        u2 = next_f64
        mag = Math.sqrt(-2.0 * Math.log(u1))
        ang = 2.0 * Math::PI * u2
        @spare = mag * Math.sin(ang)
        @has_spare = true
        mean + std * (mag * Math.cos(ang))
      end

      def lognormal(mu, sigma)
        Math.exp(normal(mu, sigma))
      end

      def gamma(shape, scale)
        if shape < 1.0
          u = next_open01
          return gamma(shape + 1.0, scale) * (u**(1.0 / shape))
        end
        d = shape - (1.0 / 3.0)
        c = 1.0 / Math.sqrt(9.0 * d)
        loop do
          x = normal(0.0, 1.0)
          v_base = 1.0 + c * x
          next if v_base <= 0.0

          v = v_base * v_base * v_base
          u = next_open01
          x2 = x * x
          return d * v * scale if u < 1.0 - 0.0331 * x2 * x2
          return d * v * scale if Math.log(u) < 0.5 * x2 + d * (1.0 - v + Math.log(v))
        end
      end

      def poisson(lambda)
        return 0 if lambda <= 0.0

        if lambda < 30.0
          l = Math.exp(-lambda)
          k = 0
          p = 1.0
          loop do
            k += 1
            p *= next_f64
            return k - 1 if p <= l
          end
        else
          # Ahrens-Dieter / normal approximation with exact rejection fallback for moderate lambda
          c = 0.767 - 3.36 / lambda
          beta = Math::PI / Math.sqrt(3.0 * lambda)
          alpha = beta * lambda
          k_const = Math.log(c) - lambda - Math.log(beta)
          loop do
            u = next_open01
            x = (alpha - Math.log((1.0 - u) / u)) / beta
            n = (x + 0.5).floor
            next if n < 0

            v = next_open01
            y = alpha - beta * x
            lhs = y + Math.log(v / ((1.0 + Math.exp(y))**2))
            rhs = k_const + n * Math.log(lambda) - Math.lgamma(n + 1).first
            return n if lhs <= rhs
          end
        end
      end
    end
  end
end
