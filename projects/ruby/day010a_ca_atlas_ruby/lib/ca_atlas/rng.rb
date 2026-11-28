# frozen_string_literal: true

module CAAtlas
  # Deterministic SplitMix64 seed derivation and Process.fork parallel execution.
  module RNG
    MASTER_SEED = 20_261_129
    MASK64 = 0xFFFFFFFFFFFFFFFF

    module_function

    # Mix 64-bit integer state using SplitMix64 bijection.
    def splitmix64(state)
      z = (state + 0x9E3779B97F4A7C15) & MASK64
      z = ((z ^ (z >> 30)) * 0xBF58476D1CE4E5B9) & MASK64
      z = ((z ^ (z >> 27)) * 0x94D049BB133111EB) & MASK64
      (z ^ (z >> 31)) & MASK64
    end

    # Derive an independent 64-bit seed from master seed, stage ID, and task ID.
    def derive_seed(stage_id, task_id = 0, master = MASTER_SEED)
      s = (master ^ ((stage_id.to_i + 1) * 0x9E3779B97F4A7C15)) & MASK64
      s = splitmix64(s)
      s = (s ^ ((task_id.to_i + 1) * 0xBF58476D1CE4E5B9)) & MASK64
      splitmix64(s)
    end

    # Return a Ruby Random instance seeded deterministically for (stage_id, task_id).
    def for_stage(stage_id, task_id = 0, master = MASTER_SEED)
      Random.new(derive_seed(stage_id, task_id, master))
    end

    # Generate a random W-bit integer mask with independent Bernoulli(p) bits.
    def random_bits(width, density, rng)
      return 0 if density <= 0.0
      return (1 << width) - 1 if density >= 1.0

      bits = 0
      if (density - 0.5).abs < 1e-12
        full_chunks = width / 32
        rem = width % 32
        full_chunks.times do |i|
          bits |= (rng.rand(0x1_0000_0000) << (i * 32))
        end
        bits |= (rng.rand(1 << rem) << (full_chunks * 32)) if rem.positive?
        return bits
      end

      width.times do |i|
        bits |= (1 << i) if rng.rand < density
      end
      bits
    end

    # Generate a random W-bit integer with exact k ones via Fisher-Yates partial shuffle.
    def random_fixed_weight_bits(width, k, rng)
      return 0 if k <= 0
      return (1 << width) - 1 if k >= width

      idx = (0...width).to_a
      k.times do |i|
        j = i + rng.rand(width - i)
        idx[i], idx[j] = idx[j], idx[i]
      end
      bits = 0
      k.times { |i| bits |= (1 << idx[i]) }
      bits
    end

    # Deterministic parallel map using Process.fork + IO.pipe (never Ractor).
    # Merges worker payloads in strict task-index order so 1/2/4 processes match bitwise.
    def parallel_map(tasks, workers: 1)
      n = tasks.length
      return [] if n.zero?

      w = workers.to_i
      w = 1 if w < 1
      w = n if w > n

      if w == 1
        return tasks.each_with_index.map { |task, idx| yield(task, idx) }
      end

      results = Array.new(n)
      slices = (0...n).each_slice((n.to_f / w).ceil).to_a
      children = []

      slices.each do |idx_slice|
        rd, wr = IO.pipe
        pid = Process.fork do
          rd.close
          local = idx_slice.map { |idx| [idx, yield(tasks[idx], idx)] }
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

        Marshal.load(payload).each do |idx, val|
          results[idx] = val
        end
      end

      results
    end
  end
end
