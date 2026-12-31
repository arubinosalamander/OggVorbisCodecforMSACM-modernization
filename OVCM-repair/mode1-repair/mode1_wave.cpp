#include "mode1_wave.hpp"
#include <algorithm>
#include <limits>
namespace ovcm::repair { namespace {
std::uint16_t read_u16(const Bytes& b, std::size_t p) {
    if (p > b.size() || b.size() - p < 2) throw FormatError("truncated 16-bit field");
    return static_cast<std::uint16_t>(
        static_cast<std::uint16_t>(b[p]) |
        static_cast<std::uint16_t>(static_cast<std::uint16_t>(b[p + 1]) << 8U));
}
std::uint32_t read_u32(const Bytes& b, std::size_t p) {
    if (p > b.size() || b.size() - p < 4) throw FormatError("truncated 32-bit field");
    return static_cast<std::uint32_t>(b[p]) |
           (static_cast<std::uint32_t>(b[p + 1]) << 8U) |
           (static_cast<std::uint32_t>(b[p + 2]) << 16U) |
           (static_cast<std::uint32_t>(b[p + 3]) << 24U);
}
void put_u16(Bytes& b, std::uint16_t v) {
    b.push_back(static_cast<std::uint8_t>(v));
    b.push_back(static_cast<std::uint8_t>(v >> 8U));
}
void put_u32(Bytes& b, std::uint32_t v) {
    for (unsigned i = 0; i < 4; ++i)
        b.push_back(static_cast<std::uint8_t>(v >> (8U * i)));
}
void append_four(Bytes& b, const char* s) {
    for (unsigned i = 0; i < 4; ++i) b.push_back(static_cast<std::uint8_t>(s[i]));
}
void append_chunk(Bytes& out, const char* id, const Bytes& payload) {
    if (payload.size() > std::numeric_limits<std::uint32_t>::max())
        throw FormatError("WAVE chunk exceeds RIFF 32-bit size");
    append_four(out, id);
    put_u32(out, static_cast<std::uint32_t>(payload.size()));
    out.insert(out.end(), payload.begin(), payload.end());
    if ((payload.size() & 1U) != 0) out.push_back(0);
}
bool equal4(const std::uint8_t* p, const char* s) {
    return p[0] == static_cast<std::uint8_t>(s[0]) &&
           p[1] == static_cast<std::uint8_t>(s[1]) &&
           p[2] == static_cast<std::uint8_t>(s[2]) &&
           p[3] == static_cast<std::uint8_t>(s[3]);
}
} // namespace
bool is_supported_mode1_sample_rate(std::uint32_t sample_rate) noexcept {
    return sample_rate == 11025U || sample_rate == 22050U ||
           sample_rate == 44100U || sample_rate == 48000U;
}
Mode1Wave parse_mode1_wave(const Bytes& bytes) {
    const RiffDocument riff = RiffDocument::parse(bytes, "WAVE");
    const std::size_t no_parent = static_cast<std::size_t>(-1);
    std::size_t fmt_index = static_cast<std::size_t>(-1);
    std::vector<std::size_t> data_indices;
    std::vector<std::size_t> fact_indices;
    std::vector<std::size_t> top_indices;
    for (std::size_t i = 0; i < riff.chunks.size(); ++i) {
        const auto& chunk = riff.chunks[i];
        if (chunk.parent != no_parent) continue;
        top_indices.push_back(i);
        if (chunk.id_string() == "fmt ") {
            if (fmt_index != static_cast<std::size_t>(-1))
                throw FormatError("WAVE contains multiple fmt chunks");
            fmt_index = i;
        } else if (chunk.id_string() == "data") {
            data_indices.push_back(i);
        } else if (chunk.id_string() == "fact") {
            fact_indices.push_back(i);
        }
    }
    if (fmt_index == static_cast<std::size_t>(-1) || data_indices.empty())
        throw FormatError("WAVE is missing fmt or data chunk");
    const auto& fmt = riff.chunks[fmt_index];
    if (fmt.payload_size != 26U)
        throw FormatError("Mode 1 WAVE fmt chunk must contain WAVEFORMATEX and the 8-byte version prefix");
    const auto fp = static_cast<std::size_t>(fmt.payload_offset);
    Mode1Wave result;
    result.tag = read_u16(bytes, fp);
    result.channels = read_u16(bytes, fp + 2);
    result.sample_rate = read_u32(bytes, fp + 4);
    result.average_bytes_per_second = read_u32(bytes, fp + 8);
    result.block_align = read_u16(bytes, fp + 12);
    result.bits_per_sample = read_u16(bytes, fp + 14);
    const std::uint16_t cb_size = read_u16(bytes, fp + 16);
    if ((result.tag != 0x674fU && result.tag != 0x676fU) ||
        result.channels == 0 || result.channels > 2 ||
        !is_supported_mode1_sample_rate(result.sample_rate) ||
        result.average_bytes_per_second == 0 || result.block_align != 1 ||
        result.bits_per_sample != 16 || cb_size != 8)
        throw FormatError("unsupported or malformed Mode 1 WAVEFORMATEX");
    result.version_prefix.assign(bytes.begin() + static_cast<std::ptrdiff_t>(fp + 18),
                                 bytes.begin() + static_cast<std::ptrdiff_t>(fp + 26));
    if (read_u32(result.version_prefix, 0) != 0x20020201U ||
        read_u32(result.version_prefix, 4) != 0x20011231U)
        throw FormatError("unsupported legacy WAVEFORMATEX version prefix");

    Bytes ogg;
    for (const std::size_t index : data_indices) {
        const auto& data = riff.chunks[index];
        const auto begin = static_cast<std::size_t>(data.payload_offset);
        const auto end = static_cast<std::size_t>(data.payload_offset + data.payload_size);
        ogg.insert(ogg.end(), bytes.begin() + static_cast<std::ptrdiff_t>(begin),
                   bytes.begin() + static_cast<std::ptrdiff_t>(end));
    }
    const VorbisHeaders headers = parse_vorbis_headers(ogg, true);
    if (!headers.has_terminal_granule)
        throw FormatError("Mode 1 WAVE Ogg stream has no terminal EOS page");
    if (headers.sample_rate != result.sample_rate || headers.channels != result.channels)
        throw FormatError("Mode 1 WAVEFORMATEX does not match in-band Vorbis Identification Header");
    result.profile_bundle = headers.bundle;
    result.audio_pages = headers.audio_pages;
    result.data_pages = headers.data_pages;

    if (fact_indices.size() > 1U)
        throw FormatError("WAVE contains multiple fact chunks");
    if (!fact_indices.empty()) {
        const auto& fact = riff.chunks[fact_indices.front()];
        if (fact.payload_size != 4U || !headers.has_terminal_granule)
            throw FormatError("WAVE fact chunk is structurally invalid");
        const auto fact_count = read_u32(bytes, static_cast<std::size_t>(fact.payload_offset));
        if (result.tag != 0x676fU &&
            (headers.terminal_granule > std::numeric_limits<std::uint32_t>::max() ||
             fact_count != static_cast<std::uint32_t>(headers.terminal_granule)))
            throw FormatError("Mode 1 WAVE fact sample count does not match Ogg EOS granule");
        // Mode 1+ corpus files carry a legacy constant fact count. It is
        // advisory; the primary Ogg EOS granule is the authoritative duration.
    }
    for (const std::size_t index : top_indices) {
        if (index == fmt_index ||
            std::find(data_indices.begin(), data_indices.end(), index) != data_indices.end())
            continue;
        const auto& chunk = riff.chunks[index];
        const auto begin = static_cast<std::size_t>(chunk.header_offset);
        const auto end = static_cast<std::size_t>(chunk.padded_end);
        result.ancillary_chunks.emplace_back(
            bytes.begin() + static_cast<std::ptrdiff_t>(begin),
            bytes.begin() + static_cast<std::ptrdiff_t>(end));
    }
    return result;
}
Bytes build_mode2_wave(const Mode1Wave& source) {
    if (source.tag != 0x674fU && source.tag != 0x676fU)
        throw FormatError("Mode 2 writer received a non-Mode 1 source");
    if (source.version_prefix.size() != 8U || source.profile_bundle.empty() ||
        source.profile_bundle.size() > 65527U || source.audio_pages.empty())
        throw FormatError("Mode 1 source is incomplete or exceeds Mode 2 WAVEFORMATEX limits");
    if (read_u32(source.version_prefix, 0) != 0x20020201U ||
        read_u32(source.version_prefix, 4) != 0x20011231U)
        throw FormatError("Mode 2 writer received an unsupported version prefix");
    const Bytes& data_pages = source.data_pages.empty() ? source.audio_pages : source.data_pages;
    Bytes complete_stream = source.profile_bundle;
    complete_stream.insert(complete_stream.end(), data_pages.begin(), data_pages.end());
    const VorbisHeaders verified = parse_vorbis_headers(complete_stream, true);
    if (!verified.has_terminal_granule || verified.bundle != source.profile_bundle ||
        verified.sample_rate != source.sample_rate || verified.channels != source.channels)
        throw FormatError("Mode 2 writer rejected inconsistent headers or audio pages");
    Bytes extra = source.version_prefix;
    extra.insert(extra.end(), source.profile_bundle.begin(), source.profile_bundle.end());
    if ((extra.size() & 1U) != 0) extra.push_back(0);
    if (extra.size() > std::numeric_limits<std::uint16_t>::max())
        throw FormatError("Mode 2 WAVEFORMATEX extension exceeds 65535 bytes");

    Bytes fmt;
    put_u16(fmt, source.tag == 0x674fU ? 0x6750U : 0x6770U);
    put_u16(fmt, source.channels);
    put_u32(fmt, source.sample_rate);
    put_u32(fmt, source.average_bytes_per_second);
    put_u16(fmt, source.block_align);
    put_u16(fmt, source.bits_per_sample);
    put_u16(fmt, static_cast<std::uint16_t>(extra.size()));
    fmt.insert(fmt.end(), extra.begin(), extra.end());

    Bytes out;
    append_four(out, "RIFF");
    put_u32(out, 0);
    append_four(out, "WAVE");
    append_chunk(out, "fmt ", fmt);
    for (const auto& raw : source.ancillary_chunks) {
        if (raw.size() >= 12U && equal4(raw.data(), "fact") &&
            read_u32(raw, 4U) == 4U) {
            // Normalize a legacy/stale fact count to the authoritative
            // primary-stream EOS granule in the Mode 2 output.
            Bytes normalized = raw;
            if (verified.terminal_granule <= std::numeric_limits<std::uint32_t>::max()) {
                const auto count = static_cast<std::uint32_t>(verified.terminal_granule);
                for (unsigned i = 0; i < 4U; ++i)
                    normalized[8U + i] = static_cast<std::uint8_t>(count >> (8U * i));
                out.insert(out.end(), normalized.begin(), normalized.end());
            }
            // If the granule cannot be represented by WAVE fact, omit the
            // optional chunk rather than writing a truncated value.
        } else {
            out.insert(out.end(), raw.begin(), raw.end());
        }
    }
    append_chunk(out, "data", data_pages);
    if (out.size() < 8U || out.size() - 8U > std::numeric_limits<std::uint32_t>::max())
        throw FormatError("Mode 2 WAVE output exceeds RIFF 32-bit size");
    const auto riff_size = static_cast<std::uint32_t>(out.size() - 8U);
    for (unsigned i = 0; i < 4; ++i)
        out[4 + i] = static_cast<std::uint8_t>(riff_size >> (8U * i));
    return out;
}
} // namespace ovcm::repair
