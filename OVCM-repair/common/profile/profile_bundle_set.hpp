#pragma once

#include "types.hpp"

#include <vector>

namespace ovcm::repair {

// Exact byte identity is the only safe key for merging profile-table entries.
// Table provenance and candidate indices remain owned by each caller.
bool contains_profile_bundle(const std::vector<Bytes>& bundles,
                             const Bytes& candidate);

} // namespace ovcm::repair
