#pragma once

#include "vorbis/vorbis.hpp"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace ovcm::repair::profile {

// A profile is a table entry plus its canonical three-header Ogg-page bundle.
// The table identity is descriptive metadata; it is not encoded into the bundle.
struct HeaderProfile {
    std::string table_id;
    std::size_t table_index = 0;
    std::uint32_t sample_rate = 0;
    std::uint8_t channels = 0;
    std::uint32_t average_bytes_per_second = 0;
    Bytes bundle;
};

struct HeaderProfileMatch {
    std::string table_id;
    std::size_t table_index = 0;
    std::uint32_t sample_rate = 0;
    std::uint8_t channels = 0;
    std::uint32_t average_bytes_per_second = 0;
};

// Returns every exact packet-header match. Zero matches means unknown profile;
// multiple matches remain ambiguous and must not be silently collapsed.
std::vector<HeaderProfileMatch> identify_header_profile(
    const Bytes& candidate_bundle,
    const std::vector<HeaderProfile>& catalog);

} // namespace ovcm::repair::profile
