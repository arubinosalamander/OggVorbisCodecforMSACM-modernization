#include "profile_bundle_set.hpp"

#include <algorithm>

namespace ovcm::repair {

std::optional<std::size_t> find_profile_bundle(
    const std::vector<Bytes>& bundles, const Bytes& candidate) {
    const auto found = std::find(bundles.begin(), bundles.end(), candidate);
    if (found == bundles.end()) return std::nullopt;
    return static_cast<std::size_t>(std::distance(bundles.begin(), found));
}

} // namespace ovcm::repair
