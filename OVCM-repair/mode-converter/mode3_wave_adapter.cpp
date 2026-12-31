#include "mode3_wave_adapter.hpp"

#include "ogg/ogg.hpp"
#include "riff/riff.hpp"

#include <cstddef>
#include <cstdint>
#include <limits>
#include <string>
#include <utility>

namespace ovcm::repair::mode_converter {
namespace {

std::uint32_t read_u32(const Bytes& bytes, std::size_t offset) {
    if (offset > bytes.size() || bytes.size() - offset < 4U)
        throw FormatError("truncated field during Mode 3 construction");
    return static_cast<std::uint32_t>(bytes[offset]) |
        (static_cast<std::uint32_t>(bytes[offset + 1U]) << 8U) |
        (static_cast<std::uint32_t>(bytes[offset + 2U]) << 16U) |
        (static_cast<std::uint32_t>(bytes[offset + 3U]) << 24U);
}
void write_u32(Bytes& bytes, std::size_t offset, std::uint32_t value) {
    if (offset > bytes.size() || bytes.size() - offset < 4U)
        throw FormatError("Mode 3 RIFF size field is out of bounds");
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
        throw FormatError("Mode 3 RIFF chunk exceeds 32-bit size");
    append_fourcc(output, id);
    append_u32(output, static_cast<std::uint32_t>(payload.size()));
    output.insert(output.end(), payload.begin(), payload.end());
    if ((payload.size() & 1U) != 0U) output.push_back(0U);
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

Bytes build_mode3_wave_from_mode2(
    const Mode2ProfileIdentification& identified,
    const profile::HeaderProfile& selected_profile) {
    validate_mode2_profile_selection(identified, selected_profile);
    const Mode2ProfileExtraction& input = identified.input;
    (void)validate_ogg_audio_pages(input.ogg_audio_pages);

    Bytes fmt;
    const std::uint16_t mode3_tag =
        input.format_tag == 0x6770U ? 0x6771U : 0x6751U;
    append_u16(fmt, mode3_tag);
    append_u16(fmt, input.channels);
    append_u32(fmt, input.sample_rate);
    append_u32(fmt, selected_profile.average_bytes_per_second);
    append_u16(fmt, 1U);
    append_u16(fmt, 16U);
    // Keep the legacy Mode 3 extension at eight bytes; the raw profile is stripped.
    append_u16(fmt, 8U);
    fmt.insert(fmt.end(), input.version_prefix.begin(), input.version_prefix.end());

    Bytes output;
    append_fourcc(output, "RIFF");
    append_u32(output, 0U);
    append_fourcc(output, "WAVE");
    append_riff_chunk(output, "fmt ", fmt);
    for (const Bytes& raw : input.ancillary_chunks)
        append_raw_ancillary(output, raw);
    append_riff_chunk(output, "data", input.ogg_audio_pages);

    if (output.size() < 8U ||
        output.size() - 8U > std::numeric_limits<std::uint32_t>::max())
        throw FormatError("Mode 3 output exceeds RIFF size limits");
    write_u32(output, 4U, static_cast<std::uint32_t>(output.size() - 8U));
    (void)RiffDocument::parse(output, "WAVE");
    (void)validate_ogg_audio_pages(input.ogg_audio_pages);
    return output;
}

} // namespace ovcm::repair::mode_converter
