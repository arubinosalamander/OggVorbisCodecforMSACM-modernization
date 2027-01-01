#pragma once

#include "profile/header_profile.hpp"

#include <cstdint>
#include <optional>
#include <vector>

namespace ovcm::repair::mode_converter {

struct Mode2ProfileExtraction {
    std::uint16_t format_tag = 0;
    std::uint16_t channels = 0;
    std::uint32_t sample_rate = 0;
    std::uint32_t average_bytes_per_second = 0;
    Bytes version_prefix;
    Bytes profile_bundle;
    Bytes ogg_audio_pages;
    std::vector<Bytes> ancillary_chunks;
    std::optional<std::uint32_t> fact_sample_count;
};

struct Mode2ProfileIdentification {
    Mode2ProfileExtraction input;
    std::vector<profile::HeaderProfileMatch> matches;
};

Mode2ProfileExtraction extract_mode2_profile(const Bytes& mode2_wave);
Mode2ProfileIdentification identify_mode2_header_profile(
    const Bytes& mode2_wave,
    const std::vector<profile::HeaderProfile>& catalog);
void validate_mode2_profile_selection(
    const Mode2ProfileIdentification& identified,
    const profile::HeaderProfile& selected_profile);

} // namespace ovcm::repair::mode_converter
