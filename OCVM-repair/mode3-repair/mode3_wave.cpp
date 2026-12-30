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
std::uint64_t u64(const Bytes& bytes, std::size_t offset) {
    if (offset > bytes.size() || bytes.size() - offset < 8U)
        throw FormatError("truncated Mode 3 Ogg granule position");
    std::uint64_t value = 0;
    for (unsigned i = 0; i < 8; ++i)
        value |= static_cast<std::uint64_t>(bytes[offset + i]) << (8U * i);
    return value;
}
bool four(const Bytes& bytes, std::size_t offset, const char* value) {
    return offset <= bytes.size() && bytes.size() - offset >= 4U &&
        bytes[offset] == static_cast<std::uint8_t>(value[0]) &&
        bytes[offset + 1] == static_cast<std::uint8_t>(value[1]) &&
        bytes[offset + 2] == static_cast<std::uint8_t>(value[2]) &&
        bytes[offset + 3] == static_cast<std::uint8_t>(value[3]);
}
struct AudioPageInfo {
    std::uint32_t serial = 0;
    std::uint64_t terminal_granule = 0;
};
AudioPageInfo validate_audio_pages(const Bytes& data) {
    if (data.empty()) throw FormatError("Mode 3 WAVE data is empty");
    constexpr std::uint32_t padding_serial = 0xffffffffU;
    std::size_t position = 0;
    bool target_found = false;
    bool target_page_seen = false;
    bool packet_open = false;
    bool eos = false;
    std::uint32_t target_serial = 0;
    std::uint32_t expected_sequence = 0;
    AudioPageInfo result;

    while (position < data.size()) {
        if (data.size() - position < 27U || !four(data, position, "OggS"))
            throw FormatError("Mode 3 data contains a truncated or invalid Ogg page");
        if (data[position + 4U] != 0)
            throw FormatError("Mode 3 data contains an unsupported Ogg version");
        const std::uint8_t flags = data[position + 5U];
        if ((flags & 0xf8U) != 0)
            throw FormatError("Mode 3 Ogg page has reserved flags set");
        const std::uint32_t serial = u32(data, position + 14U);
        const std::uint32_t sequence = u32(data, position + 18U);
        const std::uint32_t stored_crc = u32(data, position + 22U);
        const std::size_t segment_count = data[position + 26U];
        if (data.size() - position < 27U + segment_count)
            throw FormatError("Mode 3 Ogg lacing table is truncated");
        std::size_t body_size = 0;
        for (std::size_t i = 0; i < segment_count; ++i)
            body_size += data[position + 27U + i];
        const std::size_t page_size = 27U + segment_count + body_size;
        if (page_size > data.size() - position)
            throw FormatError("Mode 3 Ogg page body is truncated");
        Bytes crc_page(data.begin() + static_cast<std::ptrdiff_t>(position),
                       data.begin() + static_cast<std::ptrdiff_t>(position + page_size));
        for (std::size_t i = 22; i < 26; ++i) crc_page[i] = 0;
        if (ogg_crc(crc_page.data(), crc_page.size()) != stored_crc)
            throw FormatError("Mode 3 Ogg page CRC mismatch");

        if (serial != padding_serial) {
            if (!target_found) {
                target_found = true;
                target_serial = serial;
                expected_sequence = sequence;
                if ((flags & 0x01U) != 0)
                    throw FormatError("first Mode 3 audio page begins with an unresolved continued packet");
                if ((flags & 0x02U) != 0 && sequence != 0U)
                    throw FormatError("Mode 3 Ogg BOS page does not have sequence number zero");
            } else if (serial != target_serial) {
                throw FormatError("Mode 3 WAVE contains multiple non-padding Ogg logical streams");
            }
            if (eos) throw FormatError("Mode 3 Ogg audio pages follow the target EOS page");
            if (sequence != expected_sequence)
                throw FormatError("Mode 3 Ogg audio page sequence is discontinuous");
            expected_sequence = sequence + 1U;
            if (target_page_seen) {
                if ((flags & 0x02U) != 0)
                    throw FormatError("Mode 3 Ogg target stream has an unexpected later BOS page");
                if (((flags & 0x01U) != 0) != packet_open)
                    throw FormatError("Mode 3 Ogg continued-packet flag is inconsistent");
            }
            target_page_seen = true;
            for (std::size_t i = 0; i < segment_count; ++i)
                packet_open = data[position + 27U + i] == 255U;
            if ((flags & 0x04U) != 0) {
                if (packet_open)
                    throw FormatError("Mode 3 Ogg EOS ends with an incomplete packet");
                result.terminal_granule = u64(data, position + 6U);
                if (result.terminal_granule == std::numeric_limits<std::uint64_t>::max())
                    throw FormatError("Mode 3 Ogg EOS has an undefined terminal granule");
                eos = true;
            }
        }
        position += page_size;
    }
    if (!target_found || !eos)
        throw FormatError("Mode 3 WAVE has no complete target Ogg audio stream with EOS");
    result.serial = target_serial;
    return result;
}
}

Mode3WaveInput parse_mode3_wave(const Bytes& bytes) {
    const auto riff = RiffDocument::parse(bytes, "WAVE");
    const auto roots = riff.children_of(static_cast<std::size_t>(-1));
    std::size_t fmt_index = static_cast<std::size_t>(-1);
    std::vector<std::size_t> data_indices;
    std::vector<std::size_t> fact_indices;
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
        }
    }
    if (fmt_index == static_cast<std::size_t>(-1) || data_indices.empty())
        throw FormatError("Mode 3 WAVE is missing fmt or data");
    const auto& fmt = riff.chunks[fmt_index];
    if (fmt.payload_size < 26U)
        throw FormatError("Mode 3 WAVE fmt is shorter than WAVEFORMATEX plus the 8-byte legacy prefix");
    const auto offset = static_cast<std::size_t>(fmt.payload_offset);
    Mode3WaveInput result;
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
        result.average_bytes_per_second == 0U || block_align != 1U ||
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
    const auto audio = validate_audio_pages(result.ogg_data);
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

} // namespace ovcm::repair
