#pragma once

#include "rng.hpp"
#include "types.hpp"
#include <array>
#include <cstdint>

namespace stoa {

struct WearStepResult {
    int64_t withdrawn_damaged = 0;
    int64_t repaired_copies = 0;
    int64_t replaced_copies = 0;
};

class WearEngine {
public:
    void reset(double base_lambda, double withdraw_threshold, double preventive_boost, double replacement_rate);
    double apply_loan_wear(int32_t tier, double wear_mult, Xoshiro256pp& rng);
    bool should_withdraw(int32_t tier) const;
    WearStepResult maintain_and_reconcile(int32_t step, bool preventive_active, double extra_loss_prob, Xoshiro256pp& rng);

    double condition(int32_t tier) const { return condition_[static_cast<size_t>(tier)]; }
    double mean_condition() const;

private:
    double base_lambda_ = 0.03;
    double withdraw_threshold_ = 0.24;
    double preventive_boost_ = 0.0;
    double replacement_rate_ = 0.0;
    std::array<double, NUM_TITLE_TIERS> condition_{};
};

} // namespace stoa
