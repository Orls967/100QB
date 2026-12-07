#pragma once

#include "model.hpp"
#include "registry.hpp"

#include <cstddef>
#include <utility>
#include <vector>

namespace clepsydra {

std::pair<std::size_t, std::size_t> check_registry(const Registry& reg);
bool verify_reference_trace(const std::vector<TraceEntry>& traces);
bool verify_hand_fixtures(const Registry& reg);

} // namespace clepsydra
