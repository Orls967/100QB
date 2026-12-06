# frozen_string_literal: true

module EranosCredibility
  module Selftest
    def self.run_all
      r1 = RNG::Xoshiro256PlusPlus.new(12_345)
      r2 = RNG::Xoshiro256PlusPlus.new(12_345)
      32.times do
        raise 'PRNG mismatch' unless r1.next_u64 == r2.next_u64
      end

      anc = Anchors.run_all
      %i[a1 a2 a3 a4 a5 a6 a7].each do |k|
        raise "Anchor #{k} failed: #{anc[k]}" unless anc[k][:pass]
      end

      pl = MC.run_placebo(reps: 200)
      raise 'Placebo non-finite' unless pl[:mean_a_raw].finite? && pl[:t_a_raw].finite?

      cells = Grid.build_cells.first(12)
      res1 = MC.run_grid_parallel(cells, 10, workers: 1)
      res4 = MC.run_grid_parallel(cells, 10, workers: 4)
      c1 = MC.checksum_results(res1)
      c4 = MC.checksum_results(res4)
      raise "Worker parity mismatch #{c1} != #{c4}" unless c1 == c4

      { anchors: anc, placebo: pl, parity_checksum: c1 }
    end
  end
end
