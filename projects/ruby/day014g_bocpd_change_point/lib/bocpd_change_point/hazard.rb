# frozen_string_literal: true

module BocpdChangePoint
  class ConstantHazard
    attr_reader :h, :log_h, :log_1m_h

    def initialize(h)
      raise ArgumentError, "h must be in [0, 1], got #{h}" if h < 0.0 || h > 1.0

      @h = h.to_f
      @log_h = @h.zero? ? -Float::INFINITY : Math.log(@h)
      @log_1m_h = @h == 1.0 ? -Float::INFINITY : Math.log1p(-@h)
    end

    def hazard(_r)
      @h
    end

    def log_hazard(_r)
      @log_h
    end

    def log_survival(_r)
      @log_1m_h
    end

    # Exact prior probability of segment of length len (>= 1) followed by a changepoint (if not final)
    # Wait: for a segment of length len, there are (len - 1) survivals and 1 changepoint at the end.
    def log_segment_prior(len, is_last: false)
      surv = (len - 1) * @log_1m_h
      is_last ? surv : surv + @log_h
    end
  end

  # Discrete Weibull run-length dependent hazard:
  # H(r) = 1 - exp(-((r + 1) / lambda_w)^k + (r / lambda_w)^k)
  # Reduces to constant hazard h = 1 - exp(-1/lambda_w) when k = 1.
  class WeibullHazard
    attr_reader :lambda_w, :k

    def initialize(lambda_w:, k: 1.5)
      @lambda_w = lambda_w.to_f
      @k = k.to_f
    end

    def log_survival(r)
      a = ((r + 1.0) / @lambda_w)**@k
      b = (r.to_f / @lambda_w)**@k
      -(a - b)
    end

    def hazard(r)
      -Math.expm1(log_survival(r))
    end

    def log_hazard(r)
      s = log_survival(r)
      return -Float::INFINITY if s.zero?

      Math.log(-Math.expm1(s))
    end

    def log_segment_prior(len, is_last: false)
      # Sum of log_survival(0..len-2) + (is_last ? 0 : log_hazard(len-1))
      surv = -((len - 1.0) / @lambda_w)**@k
      is_last ? surv : surv + log_hazard(len - 1)
    end
  end
end
