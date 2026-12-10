# frozen_string_literal: true

module Nomos
  module Eval
    VALID_STATUSES = [
      "tercapai",
      "sebagian",
      "belum tercapai",
      "hampa",
      "belum diketahui"
    ].freeze

    module_function

    def check_vacuous(se, se_floor, t_stat, cohen_d)
      return [true, format("se=%.3e < se_floor=%.3e", se, se_floor)] if se < se_floor
      return [true, format("|t_stat|=%.3e > 1e3", t_stat.abs)] if t_stat.abs > 1e3
      return [true, format("|cohen_d|=%.3e > 50", cohen_d.abs)] if cohen_d.abs > 50.0

      [false, ""]
    end

    # Single QNT-11 evaluation function mapping measured & threshold to 5 valid statuses.
    def evaluate_criterion(measured, threshold, cmp = "le", hi_threshold: nil, partial_ok: false, is_vacuous: false)
      return "belum diketahui" if measured.nil? || threshold.nil? || measured.nan? || threshold.nan?
      return "hampa" if is_vacuous

      passed = case cmp
               when "le" then measured <= threshold
               when "ge" then measured >= threshold
               when "eq" then measured == threshold
               when "range"
                 return "belum diketahui" if hi_threshold.nil? || hi_threshold.nan?

                 measured >= threshold && measured <= hi_threshold
               else
                 return "belum diketahui"
               end

      return "tercapai" if passed
      return "sebagian" if partial_ok

      "belum tercapai"
    end

    def summarize_criteria(criteria)
      summary = {
        "total" => criteria.size,
        "tercapai" => 0,
        "sebagian" => 0,
        "belum_tercapai" => 0,
        "hampa" => 0,
        "belum_diketahui" => 0
      }
      key_map = {
        "tercapai" => "tercapai",
        "sebagian" => "sebagian",
        "belum tercapai" => "belum_tercapai",
        "hampa" => "hampa",
        "belum diketahui" => "belum_diketahui"
      }
      criteria.each do |c|
        k = key_map[c["status"]] || "belum_diketahui"
        summary[k] += 1
      end
      summary
    end
  end
end
