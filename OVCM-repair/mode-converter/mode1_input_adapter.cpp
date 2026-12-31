#include "mode1_input_adapter.hpp"

#include "riff/riff.hpp"

#include <cstddef>
#include <cstdint>
#include <limits>
#include <string>
#include <vector>

namespace ovcm::repair::mode_converter {
namespace {

std::uint16_t read_u16(const Bytes& bytes, std::size_t offset) {
    if (offset > bytes.size() || bytes.size() - offset < 2U)
        throw FormatError("truncated Mode 1 WAVEFORMATEX field");
    return static_cast<std::uint16_t>(bytes[offset]) |
        (static_cast<std::uint16_t>(bytes[offset + 1U]) << 8U);
}

std::uint32_t read_u32(const Bytes& bytes, std::size_t offset) {
    if (offset > bytes.size() || bytes.size() - offset < 4U)
        throw FormatError("truncated Mode 1 WAVEFORMATEX field");
    return static_cast<std::uint32_t>(bytes[offset]) |
        (static_cast<std::uint32_t>(bytes[offset + 1U]) << 8U) |
        (static_cast<std::uint32_t>(bytes[offset + 2U]) << 16U) |
        (static_cast<std::uint32_t>(bytes[offset + 3U]) << 24U);
}

} // namespace

Mode1WaveExtraction extract_mode1_wave(const Bytes& mode1_wave) {
    const RiffDocument riff = RiffDocument::parse(mode1_wave, "WAVE");
    const auto roots = riff.children_of(static_cast<std::size_t>(-1));
    std::size_t fmt_index = static_cast<std::size_t>(-1);
    std::vector<std::size_t> data_indices;
    std::vector<std::size_t> ancillary_indices;
    for (const std::size_t index : roots) {
        const RiffChunk& chunk = riff.chunks[index];
        if (chunk.id_string() == "fmt ") {
            if (fmt_index != static_cast<std::size_t>(-1))
                throw FormatError("Mode 1 WAVE contains multiple fmt chunks");
            fmt_index = index;
        } else if (chunk.id_string() == "data") {
            data_indices.push_back(index);
        } else {
            ancillary_indices.push_back(index);
        }
    }
    if (fmt_index == static_cast<std::size_t>(-1) || data_indices.empty())
        throw FormatError("Mode 1 WAVE is missing fmt or data");
    const RiffChunk& fmt = riff.chunks[fmt_index];
    if (fmt.payload_size != 26U)
        throw FormatError("Mode 1 fmt chunk must contain the 8-byte legacy version prefix");
    const std::size_t fp = static_cast<std::size_t>(fmt.payload_offset);

    Mode1WaveExtraction result;
    result.format_tag = read_u16(mode1_wave, fp);
    result.channels = read_u16(mode1_wave, fp + 2U);
    result.sample_rate = read_u32(mode1_wave, fp + 4U);
    result.average_bytes_per_second = read_u32(mode1_wave, fp + 8U);
    result.block_align = read_u16(mode1_wave, fp + 12U);
    result.bits_per_sample = read_u16(mode1_wave, fp + 14U);
    if ((result.format_tag != 0x674fU && result.format_tag != 0x676fU) ||
        result.channels == 0U || result.channels > 2U ||
        !is_supported_mode1_sample_rate(result.sample_rate) ||
        result.average_bytes_per_second == 0U || result.block_align != 1U ||
        result.bits_per_sample != 16U || read_u16(mode1_wave, fp + 16U) != 8U)
        throw FormatError("unsupported or malformed Mode 1 WAVEFORMATEX");

    result.version_prefix.assign(
        mode1_wave.begin() + static_cast<std::ptrdiff_t>(fp + 18U),
        mode1_wave.begin() + static_cast<std::ptrdiff_t>(fp + 26U));
    if (read_u32(result.version_prefix, 0U) != 0x20020201U ||
        read_u32(result.version_prefix, 4U) != 0x20011231U)
        throw FormatError("unsupported Mode 1 legacy version prefix");

    Bytes source_ogg;
    for (const std::size_t index : data_indices) {
        const RiffChunk& data = riff.chunks[index];
        const std::size_t begin = static_cast<std::size_t>(data.payload_offset);
        const std::size_t end = begin + static_cast<std::size_t>(data.payload_size);
        source_ogg.insert(source_ogg.end(),
            mode1_wave.begin() + static_cast<std::ptrdiff_t>(begin),
            mode1_wave.begin() + static_cast<std::ptrdiff_t>(end));
    }
    const VorbisHeaders headers = parse_vorbis_headers(source_ogg, true);
    if (!headers.has_terminal_granule ||
        headers.sample_rate != result.sample_rate ||
        headers.channels != result.channels)
        throw FormatError("Mode 1 WAVE metadata does not match its in-band Vorbis stream");
    result.profile_bundle = headers.bundle;
    if (headers.bundle.size() > source_ogg.size())
        throw FormatError("Mode 1 header bundle exceeds its WAVE data chunk");
    result.ogg_data.assign(
        source_ogg.begin() + static_cast<std::ptrdiff_t>(headers.bundle.size()),
        source_ogg.end());
    (void)validate_ogg_audio_pages(result.ogg_data);

    for (const std::size_t index : ancillary_indices) {
        const RiffChunk& chunk = riff.chunks[index];
        const std::size_t begin = static_cast<std::size_t>(chunk.header_offset);
        const std::size_t end = static_cast<std::size_t>(chunk.padded_end);
        result.ancillary_chunks.emplace_back(
            mode1_wave.begin() + static_cast<std::ptrdiff_t>(begin),
            mode1_wave.begin() + static_cast<std::ptrdiff_t>(end));
    }
    return result;
}

Bytes build_mode2_wave_from_mode1(const Mode1WaveExtraction& input) {
    if (input.format_tag != 0x674fU && input.format_tag != 0x676fU)
        throw FormatError("Mode 2 construction requires a Mode 1 source");
    Mode2WaveSpec spec;
    spec.output_tag = input.format_tag == 0x674fU ? 0x6750U : 0x6770U;
    spec.channels = input.channels;
    spec.sample_rate = input.sample_rate;
    spec.average_bytes_per_second = input.average_bytes_per_second;
    spec.block_align = input.block_align;
    spec.bits_per_sample = input.bits_per_sample;
    spec.version_prefix = input.version_prefix;
    spec.profile_bundle = input.profile_bundle;
    spec.ogg_data = input.ogg_data;
    spec.ancillary_chunks = input.ancillary_chunks;
    return build_mode2_wave_common(spec);
}

Mode2ProfileIdentification identify_mode1_wave(
    const Bytes& mode1_wave,
    const std::vector<profile::HeaderProfile>& catalog) {
    const Mode1WaveExtraction extracted = extract_mode1_wave(mode1_wave);
    Mode2ProfileIdentification result;
    result.input.format_tag = extracted.format_tag == 0x674fU ? 0x6750U : 0x6770U;
    result.input.channels = extracted.channels;
    result.input.sample_rate = extracted.sample_rate;
    result.input.average_bytes_per_second = extracted.average_bytes_per_second;
    result.input.version_prefix = extracted.version_prefix;
    result.input.profile_bundle = extracted.profile_bundle;
    result.input.ogg_audio_pages = extracted.ogg_data;
    result.input.ancillary_chunks = extracted.ancillary_chunks;
    result.matches = profile::identify_header_profile(extracted.profile_bundle, catalog);
    if (result.matches.empty())
        throw FormatError("Mode 1 in-band header bundle does not match an enabled profile table");
    return result;
}

} // namespace ovcm::repair::mode_converter
