# frozen_string_literal: true

module Harmonia
  module Metrics
    module_function

    def mean(arr)
      arr.sum.to_f / arr.length
    end

    def std_dev(arr)
      return 0.0 if arr.length < 2

      mu = mean(arr)
      sq = arr.sum { |x| (x - mu)**2 }
      Math.sqrt(sq / (arr.length - 1))
    end

    def se(arr)
      return 0.0 if arr.empty?

      std_dev(arr) / Math.sqrt(arr.length)
    end

    def one_sample_t_test(arr, mu0 = 0.0)
      diff = arr.map { |x| x - mu0 }
      n = diff.length
      mu = mean(diff)
      sd = std_dev(diff)
      se_val = sd / Math.sqrt(n)
      t_val = se_val > 0.0 ? (mu / se_val) : 0.0
      d_val = sd > 0.0 ? (mu / sd) : 0.0
      { mean_diff: mu, se: se_val, t_stat: t_val, cohen_d: d_val }
    end

    def paired_t_test(a, b)
      diff = a.each_index.map { |i| a[i] - b[i] }
      one_sample_t_test(diff, 0.0)
    end
  end
end
