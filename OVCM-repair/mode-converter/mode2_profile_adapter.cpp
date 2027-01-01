#include "mode2_profile_adapter.hpp"

#include "mode2/mode2.hpp"
#include "riff/riff.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

namespace ovcm::repair::mode_converter {
namespace {

std::uint16_t read_u16(const Bytes& bytes, std::size_t offset) {
    if (offset > bytes.size() || bytes.size() - offset < 2U) {
        throw FormatError("truncated Mode 2 WAVEFORMATEX field");
    }
    return static_cast<std::uint16_t>(bytes[offset]) |
        (static_cast<std::uint16_t>(bytes[offset + 1U]) << 8U);
}

std::uint32_t read_u32(const Bytes& bytes, std::size_t offset) {
    if (offset > bytes.size() || bytes.size() - offset < 4U) {
        throw FormatError("truncated Mode 2 WAVEFORMATEX field");
    }
    return static_cast<std::uint32_t>(bytes[offset]) |
        (static_cast<std::uint32_t>(bytes[offset + 1U]) << 8U) |
        (static_cast<std::uint32_t>(bytes[offset + 2U]) << 16U) |
        (static_cast<std::uint32_t>(bytes[offset + 3U]) << 24U);
}

} // namespace

Mode2ProfileExtraction extract_mode2_profile(const Bytes& mode2_wave) {
    validate_mode2_wave(mode2_wave);
    const RiffDocument riff = RiffDocument::parse(mode2_wave, "WAVE");
    const auto top_level = riff.children_of(static_cast<std::size_t>(-1));
    std::size_t fmt_index = static_cast<std::size_t>(-1);
    std::vector<std::size_t> data_indices;
    std::vector<std::size_t> ancillary_indices;
    for (const std::size_t index : top_level) {
        const std::string id = riff.chunks[index].id_string();
        if (id == "fmt ") {
            fmt_index = index;
        } else if (id == "data") {
            data_indices.push_back(index);
        } else {
            ancillary_indices.push_back(index);
        }
    }
    if (fmt_index == static_cast<std::size_t>(-1) || data_indices.empty()) {
        throw FormatError("Mode 2 WAVE is missing its format or audio data");
    }

    const RiffChunk& fmt = riff.chunks[fmt_index];
    const std::size_t fmt_offset = static_cast<std::size_t>(fmt.payload_offset);
    Mode2ProfileExtraction result;
    result.format_tag = read_u16(mode2_wave, fmt_offset);
    result.channels = read_u16(mode2_wave, fmt_offset + 2U);
    result.sample_rate = read_u32(mode2_wave, fmt_offset + 4U);
    result.average_bytes_per_second = read_u32(mode2_wave, fmt_offset + 8U);

    const std::uint16_t extension_size = read_u16(mode2_wave, fmt_offset + 16U);
    const std::size_t extension_begin = fmt_offset + 26U;
    const std::size_t extension_end = fmt_offset + 18U + extension_size;
    if (extension_end < extension_begin || extension_end > mode2_wave.size()) {
        throw FormatError("Mode 2 profile extension is out of bounds");
    }
    result.version_prefix.assign(
        mode2_wave.begin() + static_cast<std::ptrdiff_t>(fmt_offset + 18U),
        mode2_wave.begin() + static_cast<std::ptrdiff_t>(fmt_offset + 26U));
    Bytes stored_profile(
        mode2_wave.begin() + static_cast<std::ptrdiff_t>(extension_begin),
        mode2_wave.begin() + static_cast<std::ptrdiff_t>(extension_end));
    VorbisHeaders parsed;
    try {
        parsed = parse_vorbis_headers(stored_profile, false);
    } catch (const FormatError&) {
        if (stored_profile.empty() || stored_profile.back() != 0U) {
            throw;
        }
        stored_profile.pop_back();
        parsed = parse_vorbis_headers(stored_profile, false);
    }
    if (parsed.bundle.size() != stored_profile.size() ||
        parsed.bundle != stored_profile || !parsed.audio_pages.empty() ||
        !parsed.data_pages.empty() || parsed.header_packets.size() != 3U) {
        throw FormatError("Mode 2 extension is not a canonical raw three-header profile bundle");
    }
    result.profile_bundle = std::move(parsed.bundle);

    for (const std::size_t index : ancillary_indices) {
        const RiffChunk& chunk = riff.chunks[index];
        const std::size_t begin = static_cast<std::size_t>(chunk.header_offset);
        const std::size_t end = static_cast<std::size_t>(chunk.padded_end);
        result.ancillary_chunks.emplace_back(
            mode2_wave.begin() + static_cast<std::ptrdiff_t>(begin),
            mode2_wave.begin() + static_cast<std::ptrdiff_t>(end));
    }
    for (const std::size_t index : data_indices) {
        const RiffChunk& data = riff.chunks[index];
        const std::size_t begin = static_cast<std::size_t>(data.payload_offset);
        const std::size_t end = begin + static_cast<std::size_t>(data.payload_size);
        result.ogg_audio_pages.insert(result.ogg_audio_pages.end(),
            mode2_wave.begin() + static_cast<std::ptrdiff_t>(begin),
            mode2_wave.begin() + static_cast<std::ptrdiff_t>(end));
    }

    // Strip the historical in-band copy only after proving its packet payloads
    // match the WAVEFORMATEX profile. Headerless normalized inputs remain valid.
    const auto inband = parse_leading_vorbis_headers_if_present(result.ogg_audio_pages);
    if (inband) {
        const VorbisHeaders external = parse_vorbis_headers(result.profile_bundle, false);
        if (inband->sample_rate != result.sample_rate ||
            inband->channels != result.channels ||
            inband->header_packets != external.header_packets)
            throw FormatError("Mode 2 in-band headers do not match the external profile");
        if (inband->bundle.size() > result.ogg_audio_pages.size())
            throw FormatError("Mode 2 in-band header bundle exceeds data");
        result.ogg_audio_pages.erase(
            result.ogg_audio_pages.begin(),
            result.ogg_audio_pages.begin() +
                static_cast<std::ptrdiff_t>(inband->bundle.size()));
    }
    return result;
}

Mode2ProfileIdentification identify_mode2_header_profile(
    const Bytes& mode2_wave,
    const std::vector<profile::HeaderProfile>& catalog) {
    Mode2ProfileIdentification result;
    result.input = extract_mode2_profile(mode2_wave);
    result.matches = profile::identify_header_profile(result.input.profile_bundle, catalog);
    return result;
}

void validate_mode2_profile_selection(
    const Mode2ProfileIdentification& identified,
    const profile::HeaderProfile& selected_profile) {
    const Mode2ProfileExtraction& input = identified.input;
    const bool selected_match = std::any_of(
        identified.matches.begin(), identified.matches.end(),
        [&](const profile::HeaderProfileMatch& match) {
            return match.table_id == selected_profile.table_id &&
                   match.table_index == selected_profile.table_index;
        });
    if (!identified.matches.empty() && !selected_match)
        throw FormatError("selected profile is not one of the exact profile matches");
    if (identified.matches.empty() &&
        selected_profile.bundle != input.profile_bundle)
        throw FormatError("selected profile does not match the embedded Mode 2 profile");
    if (selected_profile.sample_rate != input.sample_rate ||
        selected_profile.channels != input.channels ||
        selected_profile.average_bytes_per_second == 0U)
        throw FormatError("selected profile metadata does not match Mode 2 format");
    if (input.version_prefix.size() != 8U ||
        read_u32(input.version_prefix, 0U) != 0x20020201U ||
        read_u32(input.version_prefix, 4U) != 0x20011231U)
        throw FormatError("Mode 2 legacy version prefix is invalid");
    if (input.format_tag != 0x6750U && input.format_tag != 0x6770U)
        throw FormatError("unsupported Mode 2 format tag");
    if (!input.profile_bundle.empty()) {
        const auto exact_selected = profile::identify_header_profile(
            input.profile_bundle, std::vector<profile::HeaderProfile>{selected_profile});
        if (exact_selected.size() != 1U)
            throw FormatError("selected profile header packets do not match input");
    } else if (!selected_match) {
        throw FormatError("selected profile has no exact Mode 3 profile evidence");
    }
}

} // namespace ovcm::repair::mode_converter
