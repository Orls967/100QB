#pragma once
#include "model.hpp"
#include "registry.hpp"
#include <utility>
#include <vector>

namespace agora {

std::pair<std::size_t, std::size_t> CheckRegistry(const Registry& reg);
bool VerifyReferenceTrace(const std::vector<TraceEntry>& traces);
bool VerifyHandFixtures(const Registry& reg);

} // namespace agora
