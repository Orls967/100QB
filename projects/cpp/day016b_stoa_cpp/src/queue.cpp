#include "queue.hpp"

namespace stoa {

void HoldQueue::reset(QueueRuleId rule) {
    rule_ = rule;
    count_ = 0;
}

bool HoldQueue::enqueue_request(int32_t tier, int32_t priority, int32_t max_wait, bool is_interlib) {
    if (count_ >= MAX_QUEUE_SLOTS) {
        return false;
    }
    HoldEntry e;
    e.tier = tier;
    e.priority = priority;
    e.age_steps = 0;
    e.max_wait = (max_wait < 1) ? 1 : max_wait;
    e.is_interlibrary = is_interlib ? 1 : 0;
    slots_[static_cast<size_t>(count_)] = e;
    ++count_;
    return true;
}

int32_t HoldQueue::select_best_index() const {
    if (count_ <= 0) return -1;
    int32_t best = 0;
    for (int32_t i = 1; i < count_; ++i) {
        const HoldEntry& cand = slots_[static_cast<size_t>(i)];
        const HoldEntry& cur = slots_[static_cast<size_t>(best)];
        bool better = false;
        switch (rule_) {
            case QueueRuleId::R0_FIFO:
                better = (cand.age_steps > cur.age_steps);
                break;
            case QueueRuleId::R1_ShortestWait:
                better = ((cand.max_wait - cand.age_steps) < (cur.max_wait - cur.age_steps));
                break;
            case QueueRuleId::R2_LocalFirst:
                better = (cand.is_interlibrary < cur.is_interlibrary) ||
                         (cand.is_interlibrary == cur.is_interlibrary && cand.age_steps > cur.age_steps);
                break;
            case QueueRuleId::R3_RarityPriority:
                better = (cand.tier > cur.tier) ||
                         (cand.tier == cur.tier && cand.priority > cur.priority);
                break;
            case QueueRuleId::R4_SchoolCommunityBatch:
                better = (cand.priority > cur.priority) ||
                         (cand.priority == cur.priority && cand.age_steps > cur.age_steps);
                break;
            case QueueRuleId::R5_AdaptiveInterlibrary:
                better = (cand.priority + cand.age_steps > cur.priority + cur.age_steps);
                break;
        }
        if (better) {
            best = i;
        }
    }
    return best;
}

void HoldQueue::remove_at(int32_t idx) {
    if (idx < 0 || idx >= count_) return;
    for (int32_t i = idx; i + 1 < count_; ++i) {
        slots_[static_cast<size_t>(i)] = slots_[static_cast<size_t>(i + 1)];
    }
    --count_;
}

QueueDispatchResult HoldQueue::advance_and_dispatch(int32_t local_slots, int32_t interlib_slots) {
    QueueDispatchResult res;
    // Age entries and expire those past max_wait
    int32_t i = 0;
    while (i < count_) {
        slots_[static_cast<size_t>(i)].age_steps += 1;
        if (slots_[static_cast<size_t>(i)].age_steps > slots_[static_cast<size_t>(i)].max_wait) {
            ++res.expired_rejected;
            remove_at(i);
        } else {
            ++i;
        }
    }

    int32_t rem_local = local_slots;
    int32_t rem_inter = interlib_slots;
    while (count_ > 0 && (rem_local > 0 || rem_inter > 0)) {
        int32_t idx = select_best_index();
        if (idx < 0) break;
        const HoldEntry chosen = slots_[static_cast<size_t>(idx)];
        if (chosen.is_interlibrary) {
            if (rem_inter > 0) {
                --rem_inter;
                ++res.dispatched_interlib;
                res.wait_steps_accum += chosen.age_steps;
                ++res.wait_count;
                remove_at(idx);
            } else {
                // Temporarily cannot dispatch interlib if interlib slots exhausted; break to preserve order
                break;
            }
        } else {
            if (rem_local > 0) {
                --rem_local;
                ++res.dispatched_local;
                res.wait_steps_accum += chosen.age_steps;
                ++res.wait_count;
                remove_at(idx);
            } else if (rem_inter > 0) {
                --rem_inter;
                ++res.dispatched_interlib;
                res.wait_steps_accum += chosen.age_steps;
                ++res.wait_count;
                remove_at(idx);
            } else {
                break;
            }
        }
    }
    return res;
}

} // namespace stoa
