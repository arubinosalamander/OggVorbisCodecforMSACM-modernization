#include "mode1_wave_adapter.hpp"

#include "ogg/ogg.hpp"
#include "profile/header_generation.hpp"
#include "riff/riff.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <string>
#include <utility>
#include <vector>

namespace ovcm::repair::mode_converter {
namespace {

constexpr std::uint32_t padding_serial = 0xffffffffU;

std::uint32_t read_u32(const Bytes& bytes, std::size_t offset) {
    if (offset > bytes.size() || bytes.size() - offset < 4U)
        throw FormatError("truncated field during Mode 1 construction");
    return static_cast<std::uint32_t>(bytes[offset]) |
        (static_cast<std::uint32_t>(bytes[offset + 1U]) << 8U) |
        (static_cast<std::uint32_t>(bytes[offset + 2U]) << 16U) |
        (static_cast<std::uint32_t>(bytes[offset + 3U]) << 24U);
}
void write_u32(Bytes& bytes, std::size_t offset, std::uint32_t value) {
    if (offset > bytes.size() || bytes.size() - offset < 4U)
        throw FormatError("Ogg page rewrite is out of bounds");
    for (unsigned i = 0; i < 4U; ++i)
        bytes[offset + i] = static_cast<std::uint8_t>(value >> (8U * i));
}
void append_u16(Bytes& bytes, std::uint16_t value) {
    bytes.push_back(static_cast<std::uint8_t>(value));
    bytes.push_back(static_cast<std::uint8_t>(value >> 8U));
}
void append_u32(Bytes& bytes, std::uint32_t value) {
    for (unsigned i = 0; i < 4U; ++i)
        bytes.push_back(static_cast<std::uint8_t>(value >> (8U * i)));
}
void append_fourcc(Bytes& bytes, const char* value) {
    for (unsigned i = 0; i < 4U; ++i)
        bytes.push_back(static_cast<std::uint8_t>(value[i]));
}
void append_riff_chunk(Bytes& output, const char* id, const Bytes& payload) {
    if (payload.size() > std::numeric_limits<std::uint32_t>::max())
        throw FormatError("Mode 1 RIFF chunk exceeds 32-bit size");
    append_fourcc(output, id);
    append_u32(output, static_cast<std::uint32_t>(payload.size()));
    output.insert(output.end(), payload.begin(), payload.end());
    if ((payload.size() & 1U) != 0U) output.push_back(0U);
}

std::size_t ogg_page_size(const Bytes& bytes, std::size_t offset) {
    if (offset > bytes.size() || bytes.size() - offset < 27U ||
        bytes[offset] != static_cast<std::uint8_t>('O') ||
        bytes[offset + 1U] != static_cast<std::uint8_t>('g') ||
        bytes[offset + 2U] != static_cast<std::uint8_t>('g') ||
        bytes[offset + 3U] != static_cast<std::uint8_t>('S') ||
        bytes[offset + 4U] != 0U)
        throw FormatError("invalid Ogg page in Mode 2 audio data");
    const std::size_t segments = bytes[offset + 26U];
    if (segments > bytes.size() - offset - 27U)
        throw FormatError("truncated Ogg lacing table in Mode 2 audio data");
    std::size_t body_size = 0U;
    for (std::size_t i = 0; i < segments; ++i) {
        const std::size_t lace = bytes[offset + 27U + i];
        if (lace > std::numeric_limits<std::size_t>::max() - body_size)
            throw FormatError("Ogg page body size overflow");
        body_size += lace;
    }
    const std::size_t header_size = 27U + segments;
    if (body_size > bytes.size() - offset - header_size)
        throw FormatError("truncated Ogg page body in Mode 2 audio data");
    return header_size + body_size;
}

struct ReboundAudio {
    Bytes pages;
    Bytes target_pages;
    Bytes auxiliary_pages;
};

ReboundAudio rebind_audio_pages(const Bytes& source,
                                std::uint32_t target_serial,
                                std::uint32_t first_sequence) {
    ReboundAudio result;
    std::size_t offset = 0U;
    std::uint64_t next_sequence = first_sequence;
    while (offset < source.size()) {
        const std::size_t size = ogg_page_size(source, offset);
        const std::uint32_t serial = read_u32(source, offset + 14U);
        Bytes page(source.begin() + static_cast<std::ptrdiff_t>(offset),
                   source.begin() + static_cast<std::ptrdiff_t>(offset + size));
        if (serial == target_serial) {
            if (next_sequence > std::numeric_limits<std::uint32_t>::max())
                throw FormatError("Mode 1 Ogg sequence number overflows");
            write_u32(page, 18U, static_cast<std::uint32_t>(next_sequence));
            ++next_sequence;
            write_u32(page, 22U, 0U);
            write_u32(page, 22U, ogg_crc(page.data(), page.size()));
            result.target_pages.insert(result.target_pages.end(), page.begin(), page.end());
        } else if (serial == padding_serial) {
            result.auxiliary_pages.insert(result.auxiliary_pages.end(), page.begin(), page.end());
        } else {
            throw FormatError("Mode 2 audio data contains an unexpected Ogg logical stream");
        }
        result.pages.insert(result.pages.end(), page.begin(), page.end());
        offset += size;
    }
    return result;
}

std::size_t count_ogg_pages(const Bytes& bytes) {
    std::size_t count = 0U;
    std::size_t offset = 0U;
    while (offset < bytes.size()) {
        offset += ogg_page_size(bytes, offset);
        ++count;
    }
    return count;
}

void append_raw_ancillary(Bytes& output, const Bytes& raw) {
    if (raw.size() < 8U)
        throw FormatError("truncated ancillary RIFF chunk in Mode 2 source");
    const std::string id(raw.begin(), raw.begin() + 4);
    if (id == "fmt " || id == "data" || id == "RIFF")
        throw FormatError("Mode 2 ancillary chunk has a reserved RIFF identifier");
    const std::size_t payload_size = read_u32(raw, 4U);
    const std::size_t expected = 8U + payload_size + (payload_size & 1U);
    if (expected != raw.size())
        throw FormatError("Mode 2 ancillary RIFF chunk has an invalid extent");
    output.insert(output.end(), raw.begin(), raw.end());
}

} // namespace

Bytes build_mode1_wave_from_mode2(
    const Mode2ProfileIdentification& identified,
    const profile::HeaderProfile& selected_profile) {
    const Mode2ProfileExtraction& input = identified.input;
    if (identified.matches.empty())
        throw FormatError("Mode 2 header profile was not identified");
    const bool selected_match = std::any_of(
        identified.matches.begin(), identified.matches.end(),
        [&](const profile::HeaderProfileMatch& match) {
            return match.table_id == selected_profile.table_id &&
                   match.table_index == selected_profile.table_index;
        });
    if (!selected_match)
        throw FormatError("selected profile is not one of the Mode 2 exact matches");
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

    const auto exact_selected = profile::identify_header_profile(
        input.profile_bundle, std::vector<profile::HeaderProfile>{selected_profile});
    if (exact_selected.size() != 1U)
        throw FormatError("selected profile header packets do not match Mode 2 input");

    const OggAudioStreamInfo audio_info = validate_ogg_audio_pages(input.ogg_audio_pages);
    const Bytes header_pages = profile::generate_header_pages(
        selected_profile, audio_info.serial, 0U);
    const std::size_t header_page_count = count_ogg_pages(header_pages);
    if (header_page_count == 0U ||
        header_page_count > std::numeric_limits<std::uint32_t>::max())
        throw FormatError("generated Mode 1 header page count is invalid");

    const ReboundAudio rebound = rebind_audio_pages(
        input.ogg_audio_pages, audio_info.serial,
        static_cast<std::uint32_t>(header_page_count));
    Bytes ogg_stream = header_pages;
    ogg_stream.insert(ogg_stream.end(), rebound.pages.begin(), rebound.pages.end());

    const VorbisHeaders verified = parse_vorbis_headers(ogg_stream, true);
    if (verified.bundle != header_pages)
        throw FormatError("constructed Mode 1 stream changed the generated header bundle");
    if (verified.serial != audio_info.serial)
        throw FormatError("constructed Mode 1 stream has the wrong logical-stream serial");
    if (verified.sample_rate != selected_profile.sample_rate ||
        verified.channels != selected_profile.channels)
        throw FormatError("constructed Mode 1 stream has the wrong Vorbis format");
    if (verified.audio_pages != rebound.target_pages)
        throw FormatError("constructed Mode 1 stream changed the primary compressed audio pages");
    if (verified.data_pages != rebound.auxiliary_pages)
        throw FormatError("constructed Mode 1 stream changed auxiliary padding pages (expected " +
            std::to_string(rebound.auxiliary_pages.size()) + " bytes, parsed " +
            std::to_string(verified.data_pages.size()) + " bytes)");
    if (!verified.has_terminal_granule)
        throw FormatError("constructed Mode 1 stream has no terminal granule");

    Bytes fmt;
    const std::uint16_t mode1_tag =
        input.format_tag == 0x6770U ? 0x676fU : 0x674fU;
    append_u16(fmt, mode1_tag);
    append_u16(fmt, input.channels);
    append_u32(fmt, input.sample_rate);
    append_u32(fmt, selected_profile.average_bytes_per_second);
    append_u16(fmt, 1U);
    append_u16(fmt, 16U);
    append_u16(fmt, 8U);
    fmt.insert(fmt.end(), input.version_prefix.begin(), input.version_prefix.end());

    Bytes output;
    append_fourcc(output, "RIFF");
    append_u32(output, 0U);
    append_fourcc(output, "WAVE");
    append_riff_chunk(output, "fmt ", fmt);
    for (const Bytes& raw : input.ancillary_chunks)
        append_raw_ancillary(output, raw);
    append_riff_chunk(output, "data", ogg_stream);

    if (output.size() < 8U ||
        output.size() - 8U > std::numeric_limits<std::uint32_t>::max())
        throw FormatError("Mode 1 output exceeds RIFF size limits");
    write_u32(output, 4U, static_cast<std::uint32_t>(output.size() - 8U));
    (void)RiffDocument::parse(output, "WAVE");
    return output;
}

} // namespace ovcm::repair::mode_converter
