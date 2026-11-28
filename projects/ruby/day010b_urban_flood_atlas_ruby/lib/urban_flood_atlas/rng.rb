# frozen_string_literal: true

module UrbanFloodAtlas
  # Deterministic SplitMix64 seed derivation and Process.fork parallel worker map.
  module RNG
    MASTER_SEED = 20_261_129_02
    MASK64 = 0xFFFFFFFFFFFFFFFF

    module_function

    def splitmix64(state)
      z = (state + 0x9E3779B97F4A7C15) & MASK64
      z = ((z ^ (z >> 30)) * 0xBF58476D1CE4E5B9) & MASK64
      z = ((z ^ (z >> 27)) * 0x94D049BB133111EB) & MASK64
      (z ^ (z >> 31)) & MASK64
    end

    def derive_seed(stage_id, task_id = 0, master = MASTER_SEED)
      s = (master ^ ((stage_id.to_i + 1) * 0x9E3779B97F4A7C15)) & MASK64
      s = splitmix64(s)
      s = (s ^ ((task_id.to_i + 1) * 0xBF58476D1CE4E5B9)) & MASK64
      splitmix64(s)
    end

    def for_stage(stage_id, task_id = 0, master = MASTER_SEED)
      Random.new(derive_seed(stage_id, task_id, master))
    end

    # Box-Muller standard normal N(0, 1).
    def rand_normal(rng)
      loop do
        u1 = 2.0 * rng.rand - 1.0
        u2 = 2.0 * rng.rand - 1.0
        s = u1 * u1 + u2 * u2
        return u1 * Math.sqrt(-2.0 * Math.log(s) / s) if s > 1e-300 && s < 1.0
      end
    end

    # Deterministic parallel map using Process.fork + IO.pipe (never Ractor).
    # Reassembles worker results strictly by task index so 1/2/4 workers are bitwise identical.
    def parallel_map(tasks, workers: 1)
      n = tasks.length
      return [] if n.zero?

      w = [[workers.to_i, 1].max, n].min
      return tasks.map { |t| yield(t) } if w == 1

      results = Array.new(n)
      slices = (0...n).each_slice((n.to_f / w).ceil).to_a
      children = []

      slices.each do |idx_slice|
        rd, wr = IO.pipe
        pid = Process.fork do
          rd.close
          local = idx_slice.map { |idx| [idx, yield(tasks[idx])] }
          wr.binmode
          wr.write(Marshal.dump(local))
          wr.close
          exit!(0)
        end
        wr.close
        children << [pid, rd]
      end

      children.each do |pid, rd|
        rd.binmode
        payload = rd.read
        rd.close
        Process.waitpid(pid)
        raise "Forked worker #{pid} failed" unless $?.success?

        Marshal.load(payload).each { |idx, val| results[idx] = val }
      end
      results
    end
  end
end
