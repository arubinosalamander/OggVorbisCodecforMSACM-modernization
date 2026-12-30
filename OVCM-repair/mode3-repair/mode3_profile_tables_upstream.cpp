#include "mode3_profile_tables.hpp"
#include "mode3_upstream_headers.generated.h"

#include <utility>

namespace ovcm::repair {

void load_upstream_mode3_profiles(Mode3ProfileCatalog& catalog) {
    for (const auto& profile : vorbis_mf::mode3_header_profiles) {
        auto bundle = vorbis_mf::mode3_headers_for_profile(
            profile.rate, profile.channels, profile.average_bytes_per_second);
        catalog.add({Mode3ProfileFamily::UpstreamLibvorbis,
                     static_cast<std::uint32_t>(profile.rate),
                     static_cast<std::uint8_t>(profile.channels),
                     profile.average_bytes_per_second,
                     std::move(bundle)});
    }
}

const char* upstream_mode3_profile_table_version() noexcept {
    return vorbis_mf::mode3_header_vorbis_version;
}

} // namespace ovcm::repair
