#include "mortality.hpp"

#include <algorithm>

namespace transhumance {

void step_population_dynamics(
    Xoshiro256Pp& g,
    std::size_t tick,
    std::vector<EcoCorridorState>& states) {
    if (tick % 10 != 0) return;

    for (auto& st : states) {
        std::int64_t rec = g.next_poisson(1.2);
        std::int64_t imm = (tick % 30 == 0) ? 1 : 0;
        st.animals += rec + imm;
        st.recruited += rec;
        st.immigrated += imm;

        std::int64_t nat_death = std::min<std::int64_t>(st.animals / 40, st.animals);
        std::int64_t emig = (tick % 30 == 0 && st.animals > 2) ? 1 : 0;
        st.animals -= (nat_death + emig);
        st.natural_mortality += nat_death;
        st.emigrated += emig;
    }
}

} // namespace transhumance
