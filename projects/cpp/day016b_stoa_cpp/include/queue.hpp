#pragma once

#include "types.hpp"
#include <array>
#include <cstdint>

namespace stoa {

struct HoldEntry {
    int32_t tier = 0;
    int32_t priority = 0;
    int32_t age_steps = 0;
    int32_t max_wait = 18;
    int32_t is_interlibrary = 0;
};

struct QueueDispatchResult {
    int64_t dispatched_local = 0;
    int64_t dispatched_interlib = 0;
    int64_t expired_rejected = 0;
    int64_t wait_steps_accum = 0;
    int64_t wait_count = 0;
};

class HoldQueue {
public:
    static constexpr int32_t MAX_QUEUE_SLOTS = 256;

    void reset(QueueRuleId rule);
    bool enqueue_request(int32_t tier, int32_t priority, int32_t max_wait, bool is_interlib);
    QueueDispatchResult advance_and_dispatch(int32_t local_slots, int32_t interlib_slots);
    int32_t size() const { return count_; }

private:
    QueueRuleId rule_ = QueueRuleId::R0_FIFO;
    std::array<HoldEntry, MAX_QUEUE_SLOTS> slots_{};
    int32_t count_ = 0;

    int32_t select_best_index() const;
    void remove_at(int32_t idx);
};

} // namespace stoa
