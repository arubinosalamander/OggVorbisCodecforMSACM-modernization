#include "profile_bundle_set.hpp"

#include <algorithm>

namespace ovcm::repair {

bool contains_profile_bundle(const std::vector<Bytes>& bundles,
                             const Bytes& candidate) {
    return std::find(bundles.begin(), bundles.end(), candidate) != bundles.end();
}

} // namespace ovcm::repair
