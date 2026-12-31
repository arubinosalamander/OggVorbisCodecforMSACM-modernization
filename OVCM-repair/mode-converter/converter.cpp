#include "converter.hpp"

#include "../../common/repair_io.hpp"

#include <algorithm>
#include <array>
#include <limits>
#include <system_error>

namespace ovcm::repair::experimental {
namespace {

std::uint16_t read_u16(const Bytes& bytes, std::size_t offset) {
    if (offset > bytes.size() || bytes.size() - offset < 2U)
        throw FormatError("truncated WAVE field");
    return static_cast<std::uint16_t>(bytes[offset]) |
        static_cast<std::uint16_t>(static_cast<std::uint16_t>(bytes[offset + 1U]) << 8U);
}
std::uint32_t read_u32(const Bytes& bytes, std::size_t offset) {
    if (offset > bytes.size() || bytes.size() - offset < 4U)
        throw FormatError("truncated WAVE field");
    return static_cast<std::uint32_t>(bytes[offset]) |
        (static_cast<std::uint32_t>(bytes[offset + 1U]) << 8U) |
        (static_cast<std::uint32_t>(bytes[offset + 2U]) << 16U) |
        (static_cast<std::uint32_t>(bytes[offset + 3U]) << 24U);
}
void write_u16(Bytes& bytes, std::uint16_t value) {
    bytes.push_back(static_cast<std::uint8_t>(value));
    bytes.push_back(static_cast<std::uint8_t>(value >> 8U));
}
void write_u32(Bytes& bytes, std::uint32_t value) {
    for (unsigned i = 0; i < 4U; ++i)
        bytes.push_back(static_cast<std::uint8_t>(value >> (8U * i)));
}
void overwrite_u32(Bytes& bytes, std::size_t offset, std::uint32_t value) {
    if (offset > bytes.size() || bytes.size() - offset < 4U)
        throw FormatError("internal RIFF size patch is out of bounds");
    for (unsigned i = 0; i < 4U; ++i)
        bytes[offset + i] = static_cast<std::uint8_t>(value >> (8U * i));
}
void write_four(Bytes& bytes, const char* value) {
    for (unsigned i = 0; i < 4U; ++i)
        bytes.push_back(static_cast<std::uint8_t>(value[i]));
}
bool four(const Bytes& bytes, std::size_t offset, const char* value) {
    if (offset > bytes.size() || bytes.size() - offset < 4U) return false;
    return bytes[offset] == static_cast<std::uint8_t>(value[0]) &&
        bytes[offset + 1U] == static_cast<std::uint8_t>(value[1]) &&
        bytes[offset + 2U] == static_cast<std::uint8_t>(value[2]) &&
        bytes[offset + 3U] == static_cast<std::uint8_t>(value[3]);
}
void append_chunk(Bytes& bytes, const char* id, const Bytes& payload) {
    if (payload.size() > std::numeric_limits<std::uint32_t>::max())
        throw FormatError("experimental converter chunk exceeds RIFF limits");
    write_four(bytes, id);
    write_u32(bytes, static_cast<std::uint32_t>(payload.size()));
    bytes.insert(bytes.end(), payload.begin(), payload.end());
    if ((payload.size() & 1U) != 0U) bytes.push_back(0);
}

struct Mode2Input {
    std::uint16_t tag = 0;
    std::uint16_t channels = 0;
    std::uint32_t sample_rate = 0;
    std::uint32_t average_bytes_per_second = 0;
    std::uint16_t block_align = 0;
    std::uint16_t bits_per_sample = 0;
    Bytes version_prefix;
    Bytes profile_bundle;
    Bytes audio_pages;
    std::vector<Bytes> ancillary_chunks;
};

struct OggPage {
    std::size_t size = 0;
    std::uint32_t serial = 0;
    std::uint32_t sequence = 0;
    std::uint8_t flags = 0;
};
OggPage inspect_page(const Bytes& bytes, std::size_t offset) {
    if (offset > bytes.size() || bytes.size() - offset < 27U ||
        !four(bytes, offset, "OggS") || bytes[offset + 4U] != 0U)
        throw FormatError("invalid Ogg page in experimental conversion");
    const std::size_t segments = bytes[offset + 26U];
    if (segments > bytes.size() - offset - 27U)
        throw FormatError("truncated Ogg lacing table");
    std::size_t body_size = 0;
    for (std::size_t i = 0; i < segments; ++i) {
        const std::size_t lace = bytes[offset + 27U + i];
        if (lace > std::numeric_limits<std::size_t>::max() - body_size)
            throw FormatError("Ogg page body size overflow");
        body_size += lace;
    }
    const std::size_t header_size = 27U + segments;
    if (body_size > bytes.size() - offset - header_size)
        throw FormatError("truncated Ogg page body");
    OggPage page;
    page.size = header_size + body_size;
    page.flags = bytes[offset + 5U];
    page.serial = read_u32(bytes, offset + 14U);
    page.sequence = read_u32(bytes, offset + 18U);
    return page;
}
void append_rewritten_page(const Bytes& source, std::size_t offset,
                           const OggPage& page, std::uint32_t serial,
                           std::uint32_t sequence, Bytes& output) {
    Bytes rewritten(source.begin() + static_cast<std::ptrdiff_t>(offset),
                    source.begin() + static_cast<std::ptrdiff_t>(offset + page.size));
    overwrite_u32(rewritten, 14U, serial);
    overwrite_u32(rewritten, 18U, sequence);
    overwrite_u32(rewritten, 22U, 0U);
    const std::uint32_t crc = ogg_crc(rewritten.data(), rewritten.size());
    overwrite_u32(rewritten, 22U, crc);
    output.insert(output.end(), rewritten.begin(), rewritten.end());
}
Bytes rebind_header_pages(const Bytes& bundle, std::uint32_t target_serial,
                          std::size_t expected_pages) {
    Bytes output;
    std::size_t offset = 0;
    std::size_t page_index = 0;
    std::uint32_t source_serial = 0;
    while (offset < bundle.size()) {
        const OggPage page = inspect_page(bundle, offset);
        if (page_index == 0U) source_serial = page.serial;
        if (page.serial != source_serial || page.sequence != page_index)
            throw FormatError("profile bundle page serial/sequence is not contiguous");
        if (page_index == 0U) {
            if ((page.flags & 0x02U) == 0U)
                throw FormatError("profile bundle does not begin with BOS");
        } else if ((page.flags & 0x02U) != 0U) {
            throw FormatError("unexpected BOS flag in profile bundle");
        }
        if ((page.flags & 0x04U) != 0U)
            throw FormatError("profile bundle unexpectedly contains EOS");
        if (page_index > std::numeric_limits<std::uint32_t>::max())
            throw FormatError("profile bundle has too many pages");
        append_rewritten_page(bundle, offset, page, target_serial,
                              static_cast<std::uint32_t>(page_index), output);
        offset += page.size;
        ++page_index;
    }
    if (page_index != expected_pages)
        throw FormatError("profile bundle page count changed during rebinding");
    return output;
}
Bytes rebind_audio_pages(const Bytes& audio, std::uint32_t target_serial,
                         std::uint32_t first_sequence, std::size_t expected_pages) {
    Bytes output;
    std::size_t offset = 0;
    std::size_t target_page_index = 0;
    while (offset < audio.size()) {
        const OggPage page = inspect_page(audio, offset);
        if (page.serial != 0xffffffffU) {
            if (page.serial != target_serial)
                throw FormatError("unexpected logical stream in Mode 2 audio data");
            if ((page.flags & 0x02U) != 0U)
                throw FormatError("Mode 2 audio data unexpectedly contains BOS");
            if (target_page_index == 0U && (page.flags & 0x01U) != 0U)
                throw FormatError("Mode 2 audio begins with a continued packet");
            if (target_page_index >
                static_cast<std::size_t>(std::numeric_limits<std::uint32_t>::max() - first_sequence))
                throw FormatError("audio page sequence number overflow");
            const auto sequence = first_sequence + static_cast<std::uint32_t>(target_page_index);
            append_rewritten_page(audio, offset, page, target_serial, sequence, output);
            ++target_page_index;
        }
        offset += page.size;
    }
    if (target_page_index != expected_pages)
        throw FormatError("audio page count changed during rebinding");
    return output;
}

Mode2Input parse_mode2(const Bytes& bytes) {
    validate_mode2_wave(bytes);
    const RiffDocument riff = RiffDocument::parse(bytes, "WAVE");
    const auto root = riff.children_of(static_cast<std::size_t>(-1));
    std::size_t fmt_index = static_cast<std::size_t>(-1);
    std::vector<std::size_t> data_indices;
    Mode2Input result;
    for (const auto index : root) {
        const auto& chunk = riff.chunks[index];
        if (chunk.id_string() == "fmt ") {
            if (fmt_index != static_cast<std::size_t>(-1))
                throw FormatError("Mode 2 WAVE contains multiple fmt chunks");
            fmt_index = index;
        } else if (chunk.id_string() == "data") {
            data_indices.push_back(index);
        } else {
            const auto begin = static_cast<std::size_t>(chunk.header_offset);
            const auto end = static_cast<std::size_t>(chunk.padded_end);
            result.ancillary_chunks.emplace_back(
                bytes.begin() + static_cast<std::ptrdiff_t>(begin),
                bytes.begin() + static_cast<std::ptrdiff_t>(end));
        }
    }
    if (fmt_index == static_cast<std::size_t>(-1) || data_indices.empty())
        throw FormatError("Mode 2 WAVE is missing fmt or data");
    const auto& fmt = riff.chunks[fmt_index];
    const auto fp = static_cast<std::size_t>(fmt.payload_offset);
    result.tag = read_u16(bytes, fp);
    result.channels = read_u16(bytes, fp + 2U);
    result.sample_rate = read_u32(bytes, fp + 4U);
    result.average_bytes_per_second = read_u32(bytes, fp + 8U);
    result.block_align = read_u16(bytes, fp + 12U);
    result.bits_per_sample = read_u16(bytes, fp + 14U);
    const std::size_t cb = read_u16(bytes, fp + 16U);
    result.version_prefix.assign(bytes.begin() + static_cast<std::ptrdiff_t>(fp + 18U),
                                  bytes.begin() + static_cast<std::ptrdiff_t>(fp + 26U));
    const std::size_t bundle_begin = fp + 26U;
    const std::size_t extra_end = fp + 18U + cb;
    if (extra_end < bundle_begin || extra_end > bytes.size())
        throw FormatError("Mode 2 profile extension is out of bounds");
    result.profile_bundle.assign(
        bytes.begin() + static_cast<std::ptrdiff_t>(bundle_begin),
        bytes.begin() + static_cast<std::ptrdiff_t>(extra_end));
    try {
        (void)parse_vorbis_headers(result.profile_bundle, false);
    } catch (const FormatError&) {
        if (result.profile_bundle.empty() || result.profile_bundle.back() != 0U)
            throw;
        result.profile_bundle.pop_back();
        (void)parse_vorbis_headers(result.profile_bundle, false);
    }
    for (const auto index : data_indices) {
        const auto& chunk = riff.chunks[index];
        const auto begin = static_cast<std::size_t>(chunk.payload_offset);
        const auto end = begin + static_cast<std::size_t>(chunk.payload_size);
        result.audio_pages.insert(result.audio_pages.end(),
            bytes.begin() + static_cast<std::ptrdiff_t>(begin),
            bytes.begin() + static_cast<std::ptrdiff_t>(end));
    }
    return result;
}

Bytes build_mode1(const Mode2Input& source, const Bytes& header_bundle,
                  const Bytes& audio_pages) {
    Bytes bytes;
    write_four(bytes, "RIFF");
    write_u32(bytes, 0U);
    write_four(bytes, "WAVE");

    Bytes fmt;
    write_u16(fmt, source.tag == 0x6750U ? 0x674fU : 0x676fU);
    write_u16(fmt, source.channels);
    write_u32(fmt, source.sample_rate);
    write_u32(fmt, source.average_bytes_per_second);
    write_u16(fmt, source.block_align);
    write_u16(fmt, source.bits_per_sample);
    write_u16(fmt, 8U);
    fmt.insert(fmt.end(), source.version_prefix.begin(), source.version_prefix.end());
    append_chunk(bytes, "fmt ", fmt);

    for (const auto& chunk : source.ancillary_chunks)
        bytes.insert(bytes.end(), chunk.begin(), chunk.end());

    Bytes data = header_bundle;
    data.insert(data.end(), audio_pages.begin(), audio_pages.end());
    append_chunk(bytes, "data", data);
    if (bytes.size() < 8U ||
        bytes.size() - 8U > std::numeric_limits<std::uint32_t>::max())
        throw FormatError("experimental Mode 1 WAVE exceeds RIFF size limits");
    overwrite_u32(bytes, 4U, static_cast<std::uint32_t>(bytes.size() - 8U));
    (void)parse_mode1_wave(bytes);
    return bytes;
}

void ensure_distinct_paths(const std::filesystem::path& input,
                           const std::filesystem::path& output) {
    std::error_code ec;
    if (std::filesystem::equivalent(input, output, ec) && !ec)
        throw FormatError("experimental converter input and output refer to the same file");
    ec.clear();
    const auto in = std::filesystem::weakly_canonical(input, ec);
    if (ec) throw FormatError("cannot canonicalize converter input path");
    ec.clear();
    const auto out = std::filesystem::weakly_canonical(output, ec);
    if (ec) throw FormatError("cannot canonicalize converter output path");
    if (in == out)
        throw FormatError("experimental converter input and output paths must differ");
}

} // namespace

Bytes convert_mode2_to_mode1_wave(const Bytes& mode2_wave) {
    const Mode2Input source = parse_mode2(mode2_wave);
    const auto header_info = parse_vorbis_headers(source.profile_bundle, false);
    const auto audio_info = validate_ogg_audio_pages(source.audio_pages);
    if (header_info.sample_rate != source.sample_rate ||
        header_info.channels != source.channels)
        throw FormatError("Mode 2 profile format does not match WAVE metadata");
    const Bytes rebound_headers = rebind_header_pages(
        source.profile_bundle, audio_info.serial, header_info.header_page_count);
    const Bytes rebound_audio = rebind_audio_pages(
        source.audio_pages, audio_info.serial,
        static_cast<std::uint32_t>(header_info.header_page_count),
        audio_info.page_count);
    Bytes complete = rebound_headers;
    complete.insert(complete.end(), rebound_audio.begin(), rebound_audio.end());
    const auto combined = parse_vorbis_headers(complete, true);
    if (!combined.has_terminal_granule ||
        combined.terminal_granule != audio_info.terminal_granule)
        throw FormatError("rebound Mode 1 stream terminal granule changed");
    return build_mode1(source, rebound_headers, rebound_audio);
}

void convert_mode2_to_mode1_file(const std::filesystem::path& input,
                                  const std::filesystem::path& output) {
    ensure_distinct_paths(input, output);
    const Bytes source = read_wave_file(input);
    const Bytes converted = convert_mode2_to_mode1_wave(source);
    write_mode1_wave_file(output, converted);
}

} // namespace ovcm::repair::experimental
