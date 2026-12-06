# frozen_string_literal: true

module EranosCredibility
  module Grid
    FAMILIES = %i[f1 f2 f3].freeze
    CV_WS = [0.0, 0.5, 1.5].freeze
    KAPPAS = [0.5, 2.0, 8.0].freeze
    I_COUNTS = [10, 50, 200].freeze
    N_PERIODS = [3, 10].freeze
    C_MULTS = [0.50, 0.75, 0.90, 1.00, 1.10, 1.25, 1.50].freeze

    def self.build_cells
      cells = []
      idx = 0
      FAMILIES.each do |fam|
        CV_WS.each do |cv|
          KAPPAS.each do |kap|
            I_COUNTS.each do |ic|
              N_PERIODS.each do |np|
                cells << {
                  cell_id: idx,
                  family: fam,
                  cv_w: cv,
                  kappa: kap,
                  i_cnt: ic,
                  n_per: np,
                  seed: cell_seed(idx)
                }
                idx += 1
              end
            end
          end
        end
      end
      cells
    end

    def self.cell_seed(cell_id)
      base = (cell_id + 1) * 0x9E37_79B9_7F4A_7C15
      (base ^ 0x4552_414E_4F53_3031) & RNG::MASK64
    end
  end
end
