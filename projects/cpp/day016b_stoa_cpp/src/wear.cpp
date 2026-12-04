#include "wear.hpp"
#include <algorithm>

namespace stoa {

void WearEngine::reset(double base_lambda, double withdraw_threshold, double preventive_boost, double replacement_rate) {
    base_lambda_ = base_lambda;
    withdraw_threshold_ = withdraw_threshold;
    preventive_boost_ = preventive_boost;
    replacement_rate_ = replacement_rate;
    condition_.fill(0.92);
}

double WearEngine::apply_loan_wear(int32_t tier, double wear_mult, Xoshiro256pp& rng) {
    if (tier < 0 || tier >= NUM_TITLE_TIERS) return 0.0;
    double jitter = 0.85 + 0.30 * rng.uniform_01();
    double lambda_eff = base_lambda_ * wear_mult * jitter;
    double next_c = condition_[static_cast<size_t>(tier)] * det_exp(-lambda_eff);
    condition_[static_cast<size_t>(tier)] = std::clamp(next_c, 0.0, 1.0);
    return condition_[static_cast<size_t>(tier)];
}

bool WearEngine::should_withdraw(int32_t tier) const {
    if (tier < 0 || tier >= NUM_TITLE_TIERS) return false;
    return condition_[static_cast<size_t>(tier)] < withdraw_threshold_;
}

WearStepResult WearEngine::maintain_and_reconcile(
    int32_t step,
    bool preventive_active,
    double extra_loss_prob,
    Xoshiro256pp& rng) {
    WearStepResult res;
    for (int32_t t = 0; t < NUM_TITLE_TIERS; ++t) {
        size_t idx = static_cast<size_t>(t);
        if (preventive_active && (step % 15 == 0) && condition_[idx] < 0.65 && condition_[idx] >= withdraw_threshold_) {
            condition_[idx] = std::min(1.0, condition_[idx] + preventive_boost_);
            ++res.repaired_copies;
        }
        if (rng.uniform_01() < extra_loss_prob) {
            condition_[idx] *= 0.72;
        }
        if (condition_[idx] < withdraw_threshold_) {
            ++res.withdrawn_damaged;
            // Replace withdrawn copy to restore baseline shelf availability
            double replace_cond = 0.85 + 0.10 * replacement_rate_;
            condition_[idx] = std::clamp(replace_cond, 0.80, 0.98);
            ++res.replaced_copies;
        }
    }
    return res;
}

double WearEngine::mean_condition() const {
    double sum = 0.0;
    for (double c : condition_) sum += c;
    return sum / static_cast<double>(NUM_TITLE_TIERS);
}

} // namespace stoa
