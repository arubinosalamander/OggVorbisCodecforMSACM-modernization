#include "mode3_profile_tables.hpp"
#include "legacy_mode3_headers_generated.h"

#include <cstddef>
#include <cstdint>
#include <utility>

namespace ovcm::repair {
namespace {
template <std::size_t N>
void append_table(Mode3ProfileCatalog& catalog,
                  const vorbis_mf::LegacyMode3HeaderEntry (&entries)[N]) {
    for (const auto& entry : entries) {
        const auto* begin = reinterpret_cast<const std::uint8_t*>(entry.data);
        Bytes bundle(begin, begin + entry.size);
        catalog.add({Mode3ProfileFamily::ProductRc3,
                     static_cast<std::uint32_t>(entry.rate),
                     static_cast<std::uint8_t>(entry.channels),
                     entry.average_bytes_per_second,
                     std::move(bundle)});
    }
}
}

void load_product_rc3_mode3_profiles(Mode3ProfileCatalog& catalog) {
    append_table(catalog, vorbis_mf::legacy_mode3_mode2_entries);
    append_table(catalog, vorbis_mf::legacy_mode3_mode2plus_entries);
}

} // namespace ovcm::repair
