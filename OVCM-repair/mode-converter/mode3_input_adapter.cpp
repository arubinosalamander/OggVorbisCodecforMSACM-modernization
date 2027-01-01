#include "mode3_input_adapter.hpp"

#include "mode2/mode2.hpp"
#include "riff/riff.hpp"

#include <cstddef>
#include <cstdint>
#include <string>
#include <optional>
#include <vector>

namespace ovcm::repair::mode_converter {
namespace {
std::uint16_t read_u16(const Bytes& b, std::size_t p) {
    if (p > b.size() || b.size() - p < 2U) throw FormatError("truncated Mode 3 field");
    return static_cast<std::uint16_t>(b[p]) |
        (static_cast<std::uint16_t>(b[p + 1U]) << 8U);
}
std::uint32_t read_u32(const Bytes& b, std::size_t p) {
    if (p > b.size() || b.size() - p < 4U) throw FormatError("truncated Mode 3 field");
    return static_cast<std::uint32_t>(b[p]) |
        (static_cast<std::uint32_t>(b[p + 1U]) << 8U) |
        (static_cast<std::uint32_t>(b[p + 2U]) << 16U) |
        (static_cast<std::uint32_t>(b[p + 3U]) << 24U);
}
}

Mode2ProfileIdentification identify_mode3_wave_with_profile(
    const Bytes& mode3_wave, const Bytes& profile_bundle,
    const std::vector<profile::HeaderProfile>& catalog) {
    const RiffDocument riff = RiffDocument::parse(mode3_wave, "WAVE");
    const auto roots = riff.children_of(static_cast<std::size_t>(-1));
    std::size_t fmt_index = static_cast<std::size_t>(-1);
    std::vector<std::size_t> data_indices;
    Mode2ProfileIdentification result;
    for (const auto index : roots) {
        const RiffChunk& chunk = riff.chunks[index];
        if (chunk.id_string() == "fmt ") {
            if (fmt_index != static_cast<std::size_t>(-1))
                throw FormatError("Mode 3 WAVE contains multiple fmt chunks");
            fmt_index = index;
        } else if (chunk.id_string() == "data") {
            data_indices.push_back(index);
        } else {
            const std::size_t begin = static_cast<std::size_t>(chunk.header_offset);
            const std::size_t end = static_cast<std::size_t>(chunk.padded_end);
            result.input.ancillary_chunks.emplace_back(
                mode3_wave.begin() + static_cast<std::ptrdiff_t>(begin),
                mode3_wave.begin() + static_cast<std::ptrdiff_t>(end));
        }
    }
    if (fmt_index == static_cast<std::size_t>(-1) || data_indices.empty())
        throw FormatError("Mode 3 WAVE is missing fmt or data");
    const RiffChunk& fmt = riff.chunks[fmt_index];
    if (fmt.payload_size < 26U)
        throw FormatError("Mode 3 fmt chunk is shorter than WAVEFORMATEX and version prefix");
    const std::size_t fp = static_cast<std::size_t>(fmt.payload_offset);
    const std::uint16_t tag = read_u16(mode3_wave, fp);
    result.input.format_tag = tag == 0x6751U ? 0x6750U :
        tag == 0x6771U ? 0x6770U : 0U;
    result.input.channels = read_u16(mode3_wave, fp + 2U);
    result.input.sample_rate = read_u32(mode3_wave, fp + 4U);
    result.input.average_bytes_per_second = read_u32(mode3_wave, fp + 8U);
    if (result.input.format_tag == 0U || result.input.average_bytes_per_second == 0U ||
        (result.input.channels != 1U && result.input.channels != 2U) ||
        !is_supported_mode1_sample_rate(result.input.sample_rate) ||
        read_u16(mode3_wave, fp + 12U) != 1U ||
        read_u16(mode3_wave, fp + 14U) != 16U)
        throw FormatError("unsupported or malformed Mode 3 WAVEFORMATEX");
    const std::uint16_t extra = read_u16(mode3_wave, fp + 16U);
    if (extra != 8U || fmt.payload_size != 18U + extra)
        throw FormatError("unsupported Mode 3 WAVEFORMATEX extension");
    result.input.version_prefix.assign(
        mode3_wave.begin() + static_cast<std::ptrdiff_t>(fp + 18U),
        mode3_wave.begin() + static_cast<std::ptrdiff_t>(fp + 26U));
    if (read_u32(result.input.version_prefix, 0U) != 0x20020201U ||
        read_u32(result.input.version_prefix, 4U) != 0x20011231U)
        throw FormatError("unsupported Mode 3 legacy version prefix");

    for (const std::size_t index : data_indices) {
        const RiffChunk& data = riff.chunks[index];
        const std::size_t begin = static_cast<std::size_t>(data.payload_offset);
        const std::size_t end = begin + static_cast<std::size_t>(data.payload_size);
        result.input.ogg_audio_pages.insert(result.input.ogg_audio_pages.end(),
            mode3_wave.begin() + static_cast<std::ptrdiff_t>(begin),
            mode3_wave.begin() + static_cast<std::ptrdiff_t>(end));
    }
    const auto inband_headers =
        parse_leading_vorbis_headers_if_present(result.input.ogg_audio_pages);

    if (!profile_bundle.empty()) {
        const VorbisHeaders profile_headers = parse_vorbis_headers(profile_bundle, false);
        if (profile_headers.bundle != profile_bundle ||
            !profile_headers.audio_pages.empty() || !profile_headers.data_pages.empty() ||
            profile_headers.header_packets.size() != 3U ||
            profile_headers.sample_rate != result.input.sample_rate ||
            profile_headers.channels != result.input.channels)
            throw FormatError("sidecar is not a compatible canonical three-header profile");
        if (inband_headers) {
            if (inband_headers->sample_rate != result.input.sample_rate ||
                inband_headers->channels != result.input.channels ||
                inband_headers->header_packets != profile_headers.header_packets)
                throw FormatError("Mode 3 in-band headers do not match the supplied profile sidecar");
            if (inband_headers->bundle.size() > result.input.ogg_audio_pages.size())
                throw FormatError("Mode 3 in-band header bundle exceeds data");
            result.input.ogg_audio_pages.erase(
                result.input.ogg_audio_pages.begin(),
                result.input.ogg_audio_pages.begin() +
                    static_cast<std::ptrdiff_t>(inband_headers->bundle.size()));
        }
        result.input.profile_bundle = profile_bundle;
        result.matches = profile::identify_header_profile(profile_bundle, catalog);
        if (result.matches.empty())
            throw FormatError("sidecar profile does not match an enabled profile table");
    } else if (inband_headers) {
        if (inband_headers->sample_rate != result.input.sample_rate ||
            inband_headers->channels != result.input.channels)
            throw FormatError("Mode 3 in-band headers do not match WAVE format metadata");
        result.input.profile_bundle = inband_headers->bundle;
        result.matches = profile::identify_header_profile(inband_headers->bundle, catalog);
        if (inband_headers->bundle.size() > result.input.ogg_audio_pages.size())
            throw FormatError("Mode 3 in-band header bundle exceeds data");
        result.input.ogg_audio_pages.erase(
            result.input.ogg_audio_pages.begin(),
            result.input.ogg_audio_pages.begin() +
                static_cast<std::ptrdiff_t>(inband_headers->bundle.size()));
    } else {
        // Legacy Mode 3 stores the profile selector in nAvgBytesPerSec.
        // Resolve that exact selector against the enabled profile tables.
        for (const auto& candidate : catalog) {
            if (candidate.sample_rate == result.input.sample_rate &&
                candidate.channels == result.input.channels &&
                candidate.average_bytes_per_second ==
                    result.input.average_bytes_per_second) {
                result.matches.push_back(profile::HeaderProfileMatch{
                    candidate.table_id, candidate.table_index,
                    candidate.sample_rate, candidate.channels,
                    candidate.average_bytes_per_second});
            }
        }
    }

    (void)validate_ogg_audio_pages(result.input.ogg_audio_pages);
    if (result.matches.empty())
        throw FormatError("Mode 3 profile could not be resolved from headers or legacy average-byte-rate selector");
    return result;
}

Bytes build_mode2_wave_from_mode3(
    const Mode2ProfileIdentification& identified,
    const profile::HeaderProfile& selected_profile) {
    validate_mode2_profile_selection(identified, selected_profile);
    const auto audio = validate_ogg_audio_pages(identified.input.ogg_audio_pages);
    (void)audio;
    Mode2WaveSpec spec;
    spec.output_tag = identified.input.format_tag;
    spec.channels = identified.input.channels;
    spec.sample_rate = identified.input.sample_rate;
    spec.average_bytes_per_second = selected_profile.average_bytes_per_second;
    spec.version_prefix = identified.input.version_prefix;
    spec.profile_bundle = selected_profile.bundle;
    spec.ogg_data = identified.input.ogg_audio_pages;
    spec.ancillary_chunks = identified.input.ancillary_chunks;
    return build_mode2_wave_common(spec);
}
} // namespace ovcm::repair::mode_converter
