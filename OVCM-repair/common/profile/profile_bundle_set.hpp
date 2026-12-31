#pragma once

#include "types.hpp"

#include <cstddef>
#include <optional>
#include <vector>

namespace ovcm::repair {

// Returns the index of an exact byte-identical profile bundle, if present.
// Callers retain ownership of table provenance and any per-candidate metadata.
std::optional<std::size_t> find_profile_bundle(
    const std::vector<Bytes>& bundles, const Bytes& candidate);

} // namespace ovcm::repair
