# frozen_string_literal: true

module BocpdChangePoint
  module Detectors
    NOISE_SPECS = %i[gaussian_iid student_t_nu3 student_t_nu5 garch_1_1 ar1].freeze
    JUMP_TYPES = %i[mean_0_5 mean_1_0 mean_2_0 var_2x var_4x mixed_unknown].freeze
    DETECTOR_NAMES = %i[cusum bocpd_gaussian bocpd_student_t].freeze
    ARL0_TARGETS = [100, 500, 2000].freeze

    # Fast flat-buffer streaming BOCPD (NIG or Student-t robust) with tail absorption at r_max
    class FastBocpdStream
      def initialize(kind:, h: 0.005, r_max: 60, mu0: 0.0, kappa0: 0.1, alpha0: 2.0, beta0: 2.0, nu_r: 4.0)
        @kind = kind
        @h = h
        @log_h = Math.log(h)
        @log_1m_h = Math.log1p(-h)
        @r_max = r_max
        @mu0 = mu0
        @kappa0 = kappa0
        @alpha0 = alpha0
        @beta0 = beta0
        @nu_r = nu_r

        cap = r_max + 2
        @log_j = Array.new(cap, -Float::INFINITY)
        @mu = Array.new(cap, mu0)
        @kappa = Array.new(cap, kappa0)
        @alpha = Array.new(cap, alpha0)
        @beta = Array.new(cap, beta0)

        @n_log_j = Array.new(cap, -Float::INFINITY)
        @n_mu = Array.new(cap, mu0)
        @n_kappa = Array.new(cap, kappa0)
        @n_alpha = Array.new(cap, alpha0)
        @n_beta = Array.new(cap, beta0)
        @cp_buf = Array.new(cap, -Float::INFINITY)

        @t_const_nig = Array.new(cap) do |r|
          df = 2.0 * (alpha0 + 0.5 * r)
          Special.lgamma(0.5 * (df + 1.0)) - Special.lgamma(0.5 * df) - 0.5 * Math.log(df * Math::PI)
        end
        @t_const_rob = Special.lgamma(0.5 * (nu_r + 1.0)) - Special.lgamma(0.5 * nu_r) -
                       0.5 * Math.log(nu_r * Math::PI)

        reset
      end

      def reset
        @size = 1
        @t_step = 0
        @log_j[0] = 0.0
        @mu[0] = @mu0
        @kappa[0] = @kappa0
        @alpha[0] = @alpha0
        @beta[0] = @beta0
      end

      def step_and_cp_prob(x, k_win)
        @t_step += 1
        n = @size
        log_cp_max = -Float::INFINITY
        max_total = -Float::INFINITY
        new_size = n < @r_max + 1 ? n + 1 : @r_max + 1

        @n_mu[0] = @mu0
        @n_kappa[0] = @kappa0
        @n_alpha[0] = @alpha0
        @n_beta[0] = @beta0

        rob = (@kind == :bocpd_student_t)
        nu_r = @nu_r
        tail_r = @r_max

        r = 0
        while r < n
          mu = @mu[r]
          kappa = @kappa[r]
          alpha = @alpha[r]
          beta = @beta[r]
          dx = x - mu
          dx2 = dx * dx
          scale_sq = (beta * (kappa + 1.0)) / (alpha * kappa)

          if rob
            lp = @t_const_rob - 0.5 * Math.log(scale_sq) -
                 0.5 * (nu_r + 1.0) * Math.log1p(dx2 / (nu_r * scale_sq))
            s2 = beta / alpha
            w = (nu_r + 1.0) / (nu_r + dx2 / s2)
            k_new = kappa + w
            m_new = (kappa * mu + w * x) / k_new
            a_new = alpha + 0.5
            b_new = beta + 0.5 * (kappa * w / k_new) * dx2
          else
            df = 2.0 * alpha
            lp = @t_const_nig[r] - 0.5 * Math.log(scale_sq) -
                 0.5 * (df + 1.0) * Math.log1p(dx2 / (df * scale_sq))
            k_new = kappa + 1.0
            m_new = (kappa * mu + x) / k_new
            a_new = alpha + 0.5
            b_new = beta + 0.5 * (kappa / k_new) * dx2
          end

          lj = @log_j[r] + lp
          cp_t = lj + @log_h
          @cp_buf[r] = cp_t
          log_cp_max = cp_t if cp_t > log_cp_max

          gr_t = lj + @log_1m_h
          dest = r + 1
          if dest < @r_max
            @n_log_j[dest] = gr_t
            @n_mu[dest] = m_new
            @n_kappa[dest] = k_new
            @n_alpha[dest] = a_new
            @n_beta[dest] = b_new
            max_total = gr_t if gr_t > max_total
          elsif dest == @r_max
            @n_log_j[tail_r] = gr_t
            @n_mu[tail_r] = m_new
            @n_kappa[tail_r] = k_new
            @n_alpha[tail_r] = a_new
            @n_beta[tail_r] = b_new
            max_total = gr_t if gr_t > max_total
          else
            prev = @n_log_j[tail_r]
            comb = prev >= gr_t ? prev + Math.log1p(Math.exp(gr_t - prev)) : gr_t + Math.log1p(Math.exp(prev - gr_t))
            @n_log_j[tail_r] = comb
            max_total = comb if comb > max_total
          end

          r += 1
        end

        if log_cp_max == -Float::INFINITY
          @n_log_j[0] = -Float::INFINITY
        else
          s = 0.0
          r = 0
          while r < n
            v = @cp_buf[r]
            s += Math.exp(v - log_cp_max) unless v == -Float::INFINITY
            r += 1
          end
          cp_val = log_cp_max + Math.log(s)
          @n_log_j[0] = cp_val
          max_total = cp_val if cp_val > max_total
        end

        # Normalize
        sum_exp = 0.0
        r = 0
        while r < new_size
          v = @n_log_j[r]
          sum_exp += Math.exp(v - max_total) unless v == -Float::INFINITY
          r += 1
        end
        log_ev = max_total + Math.log(sum_exp)

        prob = 0.0
        max_r = @t_step < k_win ? @t_step : k_win
        lim = max_r < new_size ? max_r : new_size
        r = 0
        while r < lim
          v = @n_log_j[r] - log_ev
          @n_log_j[r] = v
          prob += Math.exp(v) if v > -700.0
          r += 1
        end
        while r < new_size
          @n_log_j[r] -= log_ev
          r += 1
        end

        # Swap buffers
        @log_j, @n_log_j = @n_log_j, @log_j
        @mu, @n_mu = @n_mu, @mu
        @kappa, @n_kappa = @n_kappa, @kappa
        @alpha, @n_alpha = @n_alpha, @alpha
        @beta, @n_beta = @n_beta, @beta
        @size = new_size

        prob
      end
    end

    # Stateful stream generator for stationary noise + optional changepoint at t0
    class StreamGenerator
      T_NU3_SCALE = 1.0 / Math.sqrt(3.0)
      T_NU5_SCALE = 1.0 / Math.sqrt(5.0 / 3.0)
      AR1_PHI = 0.5
      AR1_INNOV_SD = Math.sqrt(1.0 - AR1_PHI * AR1_PHI)
      GARCH_OMEGA = 0.05
      GARCH_ALPHA = 0.10
      GARCH_BETA = 0.85

      def initialize(noise_spec, rng)
        @noise_spec = noise_spec
        @rng = rng
        @h_garch = 1.0
        @prev_z = 0.0
        @prev_x = rng.normal
      end

      def next_unit_noise
        case @noise_spec
        when :gaussian_iid
          @rng.normal
        when :student_t_nu3
          @rng.student_t(3.0) * T_NU3_SCALE
        when :student_t_nu5
          @rng.student_t(5.0) * T_NU5_SCALE
        when :garch_1_1
          @h_garch = GARCH_OMEGA + GARCH_ALPHA * (@prev_z * @prev_z) + GARCH_BETA * @h_garch
          eps = @rng.normal
          x = Math.sqrt(@h_garch) * eps
          @prev_z = x
          x
        when :ar1
          @prev_x = AR1_PHI * @prev_x + AR1_INNOV_SD * @rng.normal
          @prev_x
        else
          raise ArgumentError, "Unknown noise_spec: #{@noise_spec}"
        end
      end

      def self.resolve_jump(jump_type, rng)
        return jump_type unless jump_type == :mixed_unknown

        idx = rng.rand_index(5)
        %i[mean_0_5 mean_1_0 mean_2_0 var_2x var_4x][idx]
      end

      def self.apply_jump(x, actual_jump)
        case actual_jump
        when :mean_0_5 then x + 0.5
        when :mean_1_0 then x + 1.0
        when :mean_2_0 then x + 2.0
        when :var_2x   then x * Math.sqrt(2.0)
        when :var_4x   then x * 2.0
        when :none     then x
        else raise ArgumentError, "Unknown jump: #{actual_jump}"
        end
      end
    end
  end
end
