# frozen_string_literal: true

module BocpdChangePoint
  module Bocpd
    module_function

    # Full or pruned (r_max) online BOCPD recursion (Adams & MacKay 2007).
    # Returns { log_evidence:, run_length_posteriors:, log_run_length_posteriors: }.
    def run(xs, model, hazard, r_max: nil)
      t_len = xs.size
      log_joint = [0.0] # r_0 = 0 with prob 1
      states = [model.init_state]

      log_posteriors = Array.new(t_len)
      posteriors = Array.new(t_len)
      log_ev = 0.0

      t_len.times do |t_idx|
        x = xs[t_idx]
        n_prev = log_joint.size
        log_preds = Array.new(n_prev)
        new_states = Array.new(n_prev + 1)
        new_states[0] = model.init_state

        log_growth = Array.new(n_prev)
        log_cp_terms = Array.new(n_prev)

        n_prev.times do |r|
          lp = model.log_predictive(x, states[r])
          log_preds[r] = lp
          lj = log_joint[r] + lp
          log_growth[r] = lj + hazard.log_survival(r)
          log_cp_terms[r] = lj + hazard.log_hazard(r)
          new_states[r + 1] = model.update_state(states[r], x)
        end

        log_cp = Special.log_sum_exp(log_cp_terms)
        new_log_joint = [log_cp]
        new_log_joint.concat(log_growth)

        if r_max && new_log_joint.size > r_max + 1
          new_log_joint = new_log_joint[0..r_max]
          new_states = new_states[0..r_max]
        end

        log_ev = Special.log_sum_exp(new_log_joint)
        lp_vec = new_log_joint.map { |v| v - log_ev }
        p_vec = lp_vec.map { |v| v == -Float::INFINITY ? 0.0 : Math.exp(v) }

        log_posteriors[t_idx] = lp_vec
        posteriors[t_idx] = p_vec
        log_joint = new_log_joint
        states = new_states
      end

      {
        log_evidence: log_ev,
        log_run_length_posteriors: log_posteriors,
        run_length_posteriors: posteriors
      }
    end
  end

  # Fast streaming BOCPD detector for Monte Carlo stopping-time simulation
  class BocpdStream
    def initialize(model, hazard, r_max: 150)
      @model = model
      @hazard = hazard
      @r_max = r_max
      reset
    end

    def reset
      @log_joint = [0.0]
      @states = [@model.init_state]
    end

    # Updates with x and returns P(r_t < k_win | x_{1:t})
    def step_and_cp_prob(x, k_win)
      n_prev = @log_joint.size
      new_states = Array.new(n_prev + 1)
      new_states[0] = @model.init_state
      new_log_joint = Array.new(n_prev + 1)

      log_cp_max = -Float::INFINITY
      log_cp_terms = Array.new(n_prev)

      n_prev.times do |r|
        lp = @model.log_predictive(x, @states[r])
        lj = @log_joint[r] + lp
        new_log_joint[r + 1] = lj + @hazard.log_survival(r)
        cp_term = lj + @hazard.log_hazard(r)
        log_cp_terms[r] = cp_term
        log_cp_max = cp_term if cp_term > log_cp_max
        new_states[r + 1] = @model.update_state(@states[r], x)
      end

      if log_cp_max == -Float::INFINITY
        new_log_joint[0] = -Float::INFINITY
      else
        s = 0.0
        log_cp_terms.each { |v| s += Math.exp(v - log_cp_max) unless v == -Float::INFINITY }
        new_log_joint[0] = log_cp_max + Math.log(s)
      end

      if @r_max && new_log_joint.size > @r_max + 1
        new_log_joint.slice!((@r_max + 1)..)
        new_states.slice!((@r_max + 1)..)
      end

      log_ev = Special.log_sum_exp(new_log_joint)
      # Renormalize to prevent underflow over long streams
      @log_joint = new_log_joint.map { |v| v - log_ev }
      @states = new_states

      lim = [k_win, @log_joint.size].min
      prob = 0.0
      lim.times do |r|
        v = @log_joint[r]
        prob += Math.exp(v) unless v == -Float::INFINITY
      end
      prob
    end
  end
end
