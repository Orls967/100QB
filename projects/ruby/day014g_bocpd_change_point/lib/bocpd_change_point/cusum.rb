# frozen_string_literal: true

module BocpdChangePoint
  class CusumDetector
    attr_reader :k, :h_c

    def initialize(k: 0.5, h_c: 4.5)
      @k = k.to_f
      @h_c = h_c.to_f
      reset
    end

    def reset
      @s_pos = 0.0
      @s_neg = 0.0
    end

    def step_and_alarm?(x)
      @s_pos = [0.0, @s_pos + x - @k].max
      @s_neg = [0.0, @s_neg - x - @k].max
      @s_pos > @h_c || @s_neg > @h_c
    end
  end

  class OneSidedCusumDetector
    attr_reader :k, :h_c

    def initialize(k: 0.5, h_c: 4.5)
      @k = k.to_f
      @h_c = h_c.to_f
      reset
    end

    def reset
      @s_pos = 0.0
    end

    def step_and_alarm?(x)
      @s_pos = [0.0, @s_pos + x - @k].max
      @s_pos > @h_c
    end
  end

  # Optional GLR-CUSUM comparator for unknown mean shift
  class GlrCusumDetector
    attr_reader :h_glr, :window

    def initialize(h_glr: 12.0, window: 100)
      @h_glr = h_glr.to_f
      @window = window.to_i
      reset
    end

    def reset
      @prefix = [0.0]
    end

    def step_and_alarm?(x)
      @prefix << (@prefix.last + x)
      t = @prefix.size - 1
      j_start = [0, t - @window].max
      max_stat = 0.0
      pt = @prefix[t]
      (j_start...t).each do |j|
        diff = pt - @prefix[j]
        stat = 0.5 * diff * diff / (t - j)
        max_stat = stat if stat > max_stat
      end
      max_stat > @h_glr
    end
  end
end
