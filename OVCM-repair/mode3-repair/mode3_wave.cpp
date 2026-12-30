#include "mode3_wave.hpp"

#include <limits>
#include <vector>

namespace ovcm::repair {
namespace {
std::uint16_t u16(const Bytes& bytes, std::size_t offset) {
    if (offset > bytes.size() || bytes.size() - offset < 2U)
        throw FormatError("truncated Mode 3 WAVE 16-bit field");
    return static_cast<std::uint16_t>(bytes[offset] |
        (static_cast<std::uint16_t>(bytes[offset + 1]) << 8U));
}
std::uint32_t u32(const Bytes& bytes, std::size_t offset) {
    if (offset > bytes.size() || bytes.size() - offset < 4U)
        throw FormatError("truncated Mode 3 WAVE 32-bit field");
    return static_cast<std::uint32_t>(bytes[offset]) |
        (static_cast<std::uint32_t>(bytes[offset + 1]) << 8U) |
        (static_cast<std::uint32_t>(bytes[offset + 2]) << 16U) |
        (static_cast<std::uint32_t>(bytes[offset + 3]) << 24U);
}
bool four(const Bytes& bytes, std::size_t offset, const char* value) {
    return offset <= bytes.size() && bytes.size() - offset >= 4U &&
        bytes[offset] == static_cast<std::uint8_t>(value[0]) &&
        bytes[offset + 1] == static_cast<std::uint8_t>(value[1]) &&
        bytes[offset + 2] == static_cast<std::uint8_t>(value[2]) &&
        bytes[offset + 3] == static_cast<std::uint8_t>(value[3]);
}

void append_four(Bytes& bytes, const char* value) {
    for (unsigned i = 0; i < 4; ++i)
        bytes.push_back(static_cast<std::uint8_t>(value[i]));
}
void append_u16(Bytes& bytes, std::uint16_t value) {
    bytes.push_back(static_cast<std::uint8_t>(value));
    bytes.push_back(static_cast<std::uint8_t>(value >> 8U));
}
void append_u32(Bytes& bytes, std::uint32_t value) {
    for (unsigned i = 0; i < 4; ++i)
        bytes.push_back(static_cast<std::uint8_t>(value >> (8U * i)));
}
void append_riff_chunk(Bytes& bytes, const char* id, const Bytes& payload) {
    if (payload.size() > std::numeric_limits<std::uint32_t>::max())
        throw FormatError("Mode 2 output chunk exceeds RIFF size limits");
    append_four(bytes, id);
    append_u32(bytes, static_cast<std::uint32_t>(payload.size()));
    bytes.insert(bytes.end(), payload.begin(), payload.end());
    if ((payload.size() & 1U) != 0U) bytes.push_back(0);
}
}

Mode3WaveInput parse_mode3_wave(const Bytes& bytes) {
    const auto riff = RiffDocument::parse(bytes, "WAVE");
    const auto roots = riff.children_of(static_cast<std::size_t>(-1));
    std::size_t fmt_index = static_cast<std::size_t>(-1);
    std::vector<std::size_t> data_indices;
    std::vector<std::size_t> fact_indices;
    Mode3WaveInput result;
    for (const auto index : roots) {
        const auto& chunk = riff.chunks[index];
        if (chunk.id_string() == "fmt ") {
            if (fmt_index != static_cast<std::size_t>(-1))
                throw FormatError("Mode 3 WAVE contains multiple fmt chunks");
            fmt_index = index;
        } else if (chunk.id_string() == "data") {
            data_indices.push_back(index);
        } else if (chunk.id_string() == "fact") {
            fact_indices.push_back(index);
        } else {
            const auto begin = static_cast<std::size_t>(chunk.header_offset);
            const auto end = static_cast<std::size_t>(chunk.padded_end);
            result.ancillary_chunks.emplace_back(
                bytes.begin() + static_cast<std::ptrdiff_t>(begin),
                bytes.begin() + static_cast<std::ptrdiff_t>(end));
        }
    }
    if (fmt_index == static_cast<std::size_t>(-1) || data_indices.empty())
        throw FormatError("Mode 3 WAVE is missing fmt or data");
    const auto& fmt = riff.chunks[fmt_index];
    if (fmt.payload_size < 26U)
        throw FormatError("Mode 3 WAVE fmt is shorter than WAVEFORMATEX plus the 8-byte legacy prefix");
    const auto offset = static_cast<std::size_t>(fmt.payload_offset);
    result.tag = u16(bytes, offset);
    result.channels = u16(bytes, offset + 2U);
    result.sample_rate = u32(bytes, offset + 4U);
    result.average_bytes_per_second = u32(bytes, offset + 8U);
    const auto block_align = u16(bytes, offset + 12U);
    const auto bits_per_sample = u16(bytes, offset + 14U);
    const auto extra_size = u16(bytes, offset + 16U);
    if ((extra_size != 8U && extra_size != 16U) ||
        fmt.payload_size != 18U + extra_size ||
        (result.tag != 0x6751U && result.tag != 0x6771U) ||
        (result.channels != 1U && result.channels != 2U) ||
        !is_supported_mode1_sample_rate(result.sample_rate) ||
        block_align != 1U ||
        bits_per_sample != 16U)
        throw FormatError("unsupported or malformed Mode 3 WAVEFORMATEX");
    result.version_prefix.assign(bytes.begin() + static_cast<std::ptrdiff_t>(offset + 18U),
                                 bytes.begin() + static_cast<std::ptrdiff_t>(offset + 26U));
    if (u32(result.version_prefix, 0) != 0x20020201U ||
        u32(result.version_prefix, 4) != 0x20011231U)
        throw FormatError("Mode 3 WAVE has an unsupported legacy version prefix");
    if (extra_size == 16U) {
        if (!four(bytes, offset + 26U, "OVM3"))
            throw FormatError("Mode 3 WAVE has an unknown 8-byte format extension");
        const auto profile_average = u32(bytes, offset + 30U);
        if (profile_average == 0U)
            throw FormatError("Mode 3 WAVE embedded profile average is zero");
        result.embedded_profile_average_bytes_per_second = profile_average;
    }

    for (const auto index : data_indices) {
        const auto& chunk = riff.chunks[index];
        const auto begin = static_cast<std::size_t>(chunk.payload_offset);
        const auto end = static_cast<std::size_t>(chunk.payload_offset + chunk.payload_size);
        result.ogg_data.insert(result.ogg_data.end(),
            bytes.begin() + static_cast<std::ptrdiff_t>(begin),
            bytes.begin() + static_cast<std::ptrdiff_t>(end));
    }
    const auto audio = validate_ogg_audio_pages(result.ogg_data);
    result.audio_serial = audio.serial;
    result.terminal_granule = audio.terminal_granule;

    if (fact_indices.size() > 1U)
        throw FormatError("Mode 3 WAVE contains multiple fact chunks");
    if (!fact_indices.empty()) {
        const auto& fact = riff.chunks[fact_indices.front()];
        if (fact.payload_size != 4U)
            throw FormatError("Mode 3 WAVE fact chunk must contain one 32-bit sample count");
        result.fact_sample_count = u32(bytes, static_cast<std::size_t>(fact.payload_offset));
        result.fact_matches_terminal_granule =
            result.terminal_granule <= std::numeric_limits<std::uint32_t>::max() &&
            *result.fact_sample_count == static_cast<std::uint32_t>(result.terminal_granule);
    }
    return result;
}


Bytes build_mode2_wave_from_mode3(const Mode3WaveInput& input,
                                  const Mode3ProfileCandidate& candidate) {
    if ((input.tag != 0x6751U && input.tag != 0x6771U) ||
        candidate.sample_rate != input.sample_rate ||
        candidate.channels != input.channels ||
        candidate.nearest_average_bytes_per_second == 0U ||
        input.version_prefix.size() != 8U ||
        u32(input.version_prefix, 0) != 0x20020201U ||
        u32(input.version_prefix, 4) != 0x20011231U)
        throw FormatError("Mode 3 conversion metadata is inconsistent");
    const auto profile = parse_vorbis_headers(candidate.bundle, false);
    if (profile.bundle != candidate.bundle || profile.has_audio_page ||
        profile.has_terminal_granule || profile.sample_rate != input.sample_rate ||
        profile.channels != input.channels)
        throw FormatError("selected Mode 3 profile does not match the input format");
    const auto audio = validate_ogg_audio_pages(input.ogg_data);
    if (audio.serial != input.audio_serial ||
        audio.terminal_granule != input.terminal_granule)
        throw FormatError("Mode 3 audio stream changed after input validation");
    if (candidate.bundle.size() > 65527U)
        throw FormatError("profile bundle is too large for a Mode 2 WAVEFORMATEX extension");

    Bytes extra = input.version_prefix;
    extra.insert(extra.end(), candidate.bundle.begin(), candidate.bundle.end());
    if ((extra.size() & 1U) != 0U) extra.push_back(0);
    if (extra.size() > std::numeric_limits<std::uint16_t>::max())
        throw FormatError("Mode 2 WAVEFORMATEX extension exceeds 16-bit cbSize");

    Bytes fmt;
    append_u16(fmt, input.tag == 0x6751U ? 0x6750U : 0x6770U);
    append_u16(fmt, input.channels);
    append_u32(fmt, input.sample_rate);
    append_u32(fmt, candidate.nearest_average_bytes_per_second);
    append_u16(fmt, 1U);
    append_u16(fmt, 16U);
    append_u16(fmt, static_cast<std::uint16_t>(extra.size()));
    fmt.insert(fmt.end(), extra.begin(), extra.end());

    Bytes output;
    append_four(output, "RIFF");
    append_u32(output, 0U);
    append_four(output, "WAVE");
    append_riff_chunk(output, "fmt ", fmt);
    for (const auto& ancillary : input.ancillary_chunks)
        output.insert(output.end(), ancillary.begin(), ancillary.end());
    if (input.fact_sample_count.has_value() &&
        audio.terminal_granule <= std::numeric_limits<std::uint32_t>::max()) {
        Bytes fact;
        append_u32(fact, static_cast<std::uint32_t>(audio.terminal_granule));
        append_riff_chunk(output, "fact", fact);
    }
    append_riff_chunk(output, "data", input.ogg_data);
    if (output.size() < 8U ||
        output.size() - 8U > std::numeric_limits<std::uint32_t>::max())
        throw FormatError("Mode 2 output exceeds RIFF size limits");
    const auto riff_size = static_cast<std::uint32_t>(output.size() - 8U);
    for (unsigned i = 0; i < 4; ++i)
        output[4U + i] = static_cast<std::uint8_t>(riff_size >> (8U * i));
    validate_mode2_wave(output);
    return output;
}

} // namespace ovcm::repair
