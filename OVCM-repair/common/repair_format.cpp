#include "repair_format.hpp"

#include <algorithm>
#include <limits>

namespace ovcm::repair {
namespace {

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
std::uint64_t read_u64(const Bytes& b, std::size_t p) {
    if (p > b.size() || b.size() - p < 8) throw FormatError("truncated 64-bit field");
    std::uint64_t value = 0;
    for (unsigned i = 0; i < 8; ++i)
        value |= static_cast<std::uint64_t>(b[p + i]) << (8U * i);
    return value;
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
std::uint64_t checked_add(std::uint64_t a, std::uint64_t b, const char* what) {
    if (b > std::numeric_limits<std::uint64_t>::max() - a)
        throw FormatError(std::string("integer overflow in ") + what);
    return a + b;
}
bool equal4(const std::uint8_t* p, const char* s) {
    return p[0] == static_cast<std::uint8_t>(s[0]) &&
           p[1] == static_cast<std::uint8_t>(s[1]) &&
           p[2] == static_cast<std::uint8_t>(s[2]) &&
           p[3] == static_cast<std::uint8_t>(s[3]);
}
void parse_chunks(const Bytes& bytes, std::uint64_t begin, std::uint64_t end,
                  std::size_t parent, unsigned depth, RiffDocument& doc) {
    if (depth > 16) throw FormatError("RIFF LIST nesting exceeds 16 levels");
    std::uint64_t pos = begin;
    while (pos < end) {
        if (end - pos < 8) throw FormatError("truncated RIFF chunk header");
        const auto h = static_cast<std::size_t>(pos);
        RiffChunk chunk;
        for (std::size_t i = 0; i < 4; ++i) chunk.id[i] = static_cast<char>(bytes[h + i]);
        const std::uint32_t size = read_u32(bytes, h + 4);
        chunk.header_offset = pos;
        chunk.payload_offset = checked_add(pos, 8, "RIFF payload offset");
        chunk.payload_size = size;
        const std::uint64_t payload_end = checked_add(chunk.payload_offset, size, "RIFF chunk size");
        chunk.padded_end = checked_add(payload_end, size & 1U, "RIFF pad byte");
        if (chunk.padded_end > end) throw FormatError("RIFF chunk exceeds parent boundary");
        chunk.parent = parent;
        if (chunk.is_list()) {
            if (size < 4) throw FormatError("LIST chunk is shorter than its list type");
            const auto p = static_cast<std::size_t>(chunk.payload_offset);
            for (std::size_t i = 0; i < 4; ++i) chunk.list_type[i] = static_cast<char>(bytes[p + i]);
        }
        const std::size_t index = doc.chunks.size();
        doc.chunks.push_back(chunk);
        if (chunk.is_list()) {
            parse_chunks(bytes, chunk.payload_offset + 4, payload_end, index, depth + 1, doc);
        }
        pos = chunk.padded_end;
    }
    if (pos != end) throw FormatError("RIFF chunk traversal did not end on parent boundary");
}

} // namespace

bool RiffChunk::is_list() const noexcept {
    return id == std::array<char, 4>{'L', 'I', 'S', 'T'};
}
std::string RiffChunk::id_string() const { return std::string(id.begin(), id.end()); }
std::string RiffChunk::list_type_string() const { return std::string(list_type.begin(), list_type.end()); }

RiffDocument RiffDocument::parse(const Bytes& bytes, const std::string& expected_form) {
    if (bytes.size() < 12) throw FormatError("file is shorter than RIFF header");
    if (!equal4(bytes.data(), "RIFF")) throw FormatError("not a RIFF file");
    const std::uint64_t end = checked_add(8, read_u32(bytes, 4), "RIFF declared size");
    if (end != bytes.size()) throw FormatError("RIFF declared size does not match file length");
    if (end < 12) throw FormatError("RIFF form header is truncated");
    RiffDocument doc;
    for (std::size_t i = 0; i < 4; ++i) doc.form[i] = static_cast<char>(bytes[8 + i]);
    if (!expected_form.empty() &&
        (expected_form.size() != 4 || std::string(doc.form.begin(), doc.form.end()) != expected_form))
        throw FormatError("unexpected RIFF form type");
    doc.declared_end = end;
    parse_chunks(bytes, 12, end, static_cast<std::size_t>(-1), 0, doc);
    return doc;
}

std::vector<std::size_t> RiffDocument::children_of(std::size_t parent) const {
    std::vector<std::size_t> result;
    for (std::size_t i = 0; i < chunks.size(); ++i)
        if (chunks[i].parent == parent) result.push_back(i);
    return result;
}

bool is_supported_mode1_sample_rate(std::uint32_t sample_rate) noexcept {
    return sample_rate == 11025U || sample_rate == 22050U ||
           sample_rate == 44100U || sample_rate == 48000U;
}

OggAudioStreamInfo validate_ogg_audio_pages(const Bytes& data,
                                            std::uint32_t padding_serial) {
    if (data.empty()) throw FormatError("Ogg audio data is empty");
    std::size_t position = 0;
    bool target_found = false;
    bool target_page_seen = false;
    bool packet_open = false;
    bool eos = false;
    bool padding_started = false;
    bool padding_sequence_exhausted = false;
    std::uint32_t expected_padding_sequence = 0;
    std::uint32_t target_serial = 0;
    std::uint32_t expected_sequence = 0;
    OggAudioStreamInfo result;

    while (position < data.size()) {
        if (data.size() - position < 27U || !equal4(data.data() + position, "OggS"))
            throw FormatError("truncated or invalid Ogg audio page");
        if (data[position + 4U] != 0)
            throw FormatError("unsupported Ogg audio page version");
        const std::uint8_t flags = data[position + 5U];
        if ((flags & 0xf8U) != 0)
            throw FormatError("Ogg audio page has reserved flags set");
        const std::uint32_t serial = read_u32(data, position + 14U);
        const std::uint32_t sequence = read_u32(data, position + 18U);
        const std::uint32_t stored_crc = read_u32(data, position + 22U);
        const std::size_t segment_count = data[position + 26U];
        if (data.size() - position < 27U + segment_count)
            throw FormatError("Ogg audio lacing table is truncated");
        std::size_t body_size = 0;
        for (std::size_t i = 0; i < segment_count; ++i)
            body_size += data[position + 27U + i];
        const std::size_t page_size = 27U + segment_count + body_size;
        if (page_size > data.size() - position)
            throw FormatError("Ogg audio page body is truncated");
        Bytes crc_page(data.begin() + static_cast<std::ptrdiff_t>(position),
                       data.begin() + static_cast<std::ptrdiff_t>(position + page_size));
        std::fill(crc_page.begin() + 22, crc_page.begin() + 26, 0);
        if (ogg_crc(crc_page.data(), crc_page.size()) != stored_crc)
            throw FormatError("Ogg audio page CRC mismatch");

        if (serial == padding_serial) {
            if (segment_count != 1U || data[position + 27U] != 0U ||
                read_u64(data, position + 6U) != 0U)
                throw FormatError("unsupported auxiliary Ogg padding stream page");
            if (!padding_started) {
                if (flags != 0x02U || sequence != 0U)
                    throw FormatError("auxiliary Ogg padding stream has an invalid BOS page");
                padding_started = true;
                expected_padding_sequence = 1U;
            } else {
                if (padding_sequence_exhausted || flags != 0U ||
                    sequence != expected_padding_sequence)
                    throw FormatError("auxiliary Ogg padding stream sequence is discontinuous");
                if (sequence == std::numeric_limits<std::uint32_t>::max())
                    padding_sequence_exhausted = true;
                else
                    expected_padding_sequence = sequence + 1U;
            }
        } else {
            if (!target_found) {
                target_found = true;
                target_serial = serial;
                expected_sequence = sequence;
                if ((flags & 0x01U) != 0)
                    throw FormatError("first Ogg audio page begins with an unresolved continued packet");
                if ((flags & 0x02U) != 0 && sequence != 0U)
                    throw FormatError("Ogg audio BOS page does not have sequence number zero");
            } else if (serial != target_serial) {
                throw FormatError("multiple non-padding Ogg logical streams are unsupported");
            }
            if (eos) throw FormatError("Ogg audio pages follow the target EOS page");
            if (sequence != expected_sequence)
                throw FormatError("Ogg audio page sequence is discontinuous");
            expected_sequence = sequence + 1U;
            if (target_page_seen) {
                if ((flags & 0x02U) != 0)
                    throw FormatError("Ogg target stream has an unexpected later BOS page");
                if (((flags & 0x01U) != 0) != packet_open)
                    throw FormatError("Ogg continued-packet flag is inconsistent");
            }
            target_page_seen = true;
            for (std::size_t i = 0; i < segment_count; ++i)
                packet_open = data[position + 27U + i] == 255U;
            if ((flags & 0x04U) != 0) {
                if (packet_open)
                    throw FormatError("Ogg EOS ends with an incomplete packet");
                result.terminal_granule = read_u64(data, position + 6U);
                if (result.terminal_granule == std::numeric_limits<std::uint64_t>::max())
                    throw FormatError("Ogg EOS has an undefined terminal granule");
                eos = true;
            }
            ++result.page_count;
        }
        position += page_size;
    }
    if (!target_found || !eos)
        throw FormatError("Ogg data has no complete target audio stream with EOS");
    result.serial = target_serial;
    return result;
}

std::uint32_t ogg_crc(const std::uint8_t* data, std::size_t size) {
    std::uint32_t crc = 0;
    for (std::size_t i = 0; i < size; ++i) {
        crc ^= static_cast<std::uint32_t>(data[i]) << 24U;
        for (unsigned bit = 0; bit < 8; ++bit)
            crc = (crc & 0x80000000U) != 0
                ? (crc << 1U) ^ 0x04c11db7U : crc << 1U;
    }
    return crc;
}

VorbisHeaders parse_vorbis_headers(const Bytes& bytes, bool require_audio,
                                   std::size_t maximum_bundle_bytes) {
    if (bytes.empty()) throw FormatError("Ogg input is empty");
    VorbisHeaders result;
    std::size_t pos = 0;
    std::uint32_t expected_sequence = 0;
    bool first_page = true;
    bool packet_open = false;
    bool saw_eos = false;
    bool padding_stream_started = false;
    bool padding_sequence_exhausted = false;
    std::uint32_t expected_padding_sequence = 0;
    Bytes packet;
    unsigned header_packets = 0;
    bool current_page_header = false;
    bool current_page_audio = false;
    std::size_t current_page_start = 0;
    std::size_t current_page_end = 0;
    while (pos < bytes.size()) {
        if (bytes.size() - pos < 27) throw FormatError("truncated Ogg page header");
        if (!equal4(bytes.data() + pos, "OggS")) throw FormatError("invalid Ogg capture pattern");
        if (bytes[pos + 4] != 0) throw FormatError("unsupported Ogg bitstream version");
        const std::uint8_t flags = bytes[pos + 5];
        if ((flags & 0xf8U) != 0) throw FormatError("reserved Ogg header flags are set");
        const std::uint32_t serial = read_u32(bytes, pos + 14);
        const std::uint32_t sequence = read_u32(bytes, pos + 18);
        const std::uint32_t stored_crc = read_u32(bytes, pos + 22);
        const std::uint8_t segment_count = bytes[pos + 26];
        if (bytes.size() - pos < 27U + segment_count)
            throw FormatError("truncated Ogg lacing table");
        std::size_t body_size = 0;
        for (std::size_t i = 0; i < segment_count; ++i)
            body_size += bytes[pos + 27 + i];
        const std::size_t page_size = 27U + segment_count + body_size;
        if (page_size > bytes.size() - pos) throw FormatError("truncated Ogg page body");
        Bytes crc_page(bytes.begin() + static_cast<std::ptrdiff_t>(pos),
                       bytes.begin() + static_cast<std::ptrdiff_t>(pos + page_size));
        std::fill(crc_page.begin() + 22, crc_page.begin() + 26, 0);
        if (ogg_crc(crc_page.data(), crc_page.size()) != stored_crc)
            throw FormatError("Ogg page CRC mismatch");
        if (serial == 0xffffffffU) {
            // The legacy Mode 1+ padding stream consists of zero-length packets,
            // one per page. Its BOS page is sequence 0; following pages are
            // sequential and carry no BOS/continuation/EOS flags.
            if (first_page || header_packets != 3U ||
                segment_count != 1U || bytes[pos + 27U] != 0U ||
                read_u64(bytes, pos + 6U) != 0U)
                throw FormatError("unsupported auxiliary Ogg padding stream page");
            if (!padding_stream_started) {
                if (flags != 0x02U || sequence != 0U)
                    throw FormatError("auxiliary Ogg padding stream has an invalid BOS page");
                padding_stream_started = true;
                expected_padding_sequence = 1U;
            } else {
                if (padding_sequence_exhausted || flags != 0U ||
                    sequence != expected_padding_sequence)
                    throw FormatError("auxiliary Ogg padding stream sequence is discontinuous");
                if (sequence == std::numeric_limits<std::uint32_t>::max())
                    padding_sequence_exhausted = true;
                else
                    expected_padding_sequence = sequence + 1U;
            }
            result.data_pages.insert(result.data_pages.end(),
                bytes.begin() + static_cast<std::ptrdiff_t>(pos),
                bytes.begin() + static_cast<std::ptrdiff_t>(pos + page_size));
            pos += page_size;
            continue;
        }
        if (saw_eos)
            throw FormatError("primary Ogg pages follow the target EOS page");
        if (first_page) {
            if ((flags & 0x02U) == 0 || (flags & 0x01U) != 0 || sequence != 0)
                throw FormatError("first Ogg page is not a valid BOS page");
            result.serial = serial;
            first_page = false;
        } else {
            if (serial != result.serial) throw FormatError("multiplexed or changing Ogg serial is unsupported");
            if (sequence != expected_sequence) throw FormatError("Ogg page sequence is discontinuous");
            if ((flags & 0x02U) != 0) throw FormatError("unexpected BOS flag after first Ogg page");
            if (((flags & 0x01U) != 0) != packet_open)
                throw FormatError("Ogg continued-packet flag is inconsistent");
        }
        if (sequence != expected_sequence) throw FormatError("unexpected initial Ogg page sequence");
        expected_sequence = sequence + 1U;
        if ((flags & 0x04U) != 0) {
            saw_eos = true;
            result.terminal_granule = read_u64(bytes, pos + 6);
            if (result.terminal_granule == std::numeric_limits<std::uint64_t>::max())
                throw FormatError("Ogg EOS page has an undefined terminal granule position");
            result.has_terminal_granule = true;
        }
        current_page_start = pos;
        current_page_end = pos + page_size;
        current_page_header = false;
        current_page_audio = header_packets >= 3U;
        std::size_t body_pos = pos + 27U + segment_count;
        for (std::size_t i = 0; i < segment_count; ++i) {
            if (header_packets < 3U) current_page_header = true;
            const std::size_t lace = bytes[pos + 27U + i];
            if (lace > bytes.size() - body_pos) throw FormatError("Ogg lacing exceeds page body");
            packet.insert(packet.end(),
                          bytes.begin() + static_cast<std::ptrdiff_t>(body_pos),
                          bytes.begin() + static_cast<std::ptrdiff_t>(body_pos + lace));
            body_pos += lace;
            packet_open = lace == 255U;
            if (!packet_open) {
                if (header_packets < 3U) {
                    const std::uint8_t expected_type = header_packets == 0U ? 1U :
                                                       header_packets == 1U ? 3U : 5U;
                    if (packet.size() < 7 || packet[0] != expected_type ||
                        !std::equal(packet.begin() + 1, packet.begin() + 7,
                                    std::array<std::uint8_t, 6>{'v','o','r','b','i','s'}.begin()))
                        throw FormatError("Vorbis header packet order or signature is invalid");
                    current_page_header = true;
                    if (header_packets == 0U) {
                        if (packet.size() < 30U) throw FormatError("Vorbis Identification Header is truncated");
                        result.channels = packet[11];
                        result.sample_rate = static_cast<std::uint32_t>(packet[12]) |
                            (static_cast<std::uint32_t>(packet[13]) << 8U) |
                            (static_cast<std::uint32_t>(packet[14]) << 16U) |
                            (static_cast<std::uint32_t>(packet[15]) << 24U);
                        if (result.channels == 0 || result.sample_rate == 0 ||
                            packet[7] != 0 || packet[8] != 0 || packet[9] != 0 || packet[10] != 0 ||
                            (packet[29] & 1U) == 0)
                            throw FormatError("Vorbis Identification Header has invalid stream format or framing");
                    }
                    ++header_packets;
                } else {
                    current_page_audio = true;
                    result.has_audio_page = true;
                }
                packet.clear();
            }
        }
        if (header_packets < 3U && !current_page_header)
            throw FormatError("Ogg page before the third Vorbis header carries no header packet");
        if (current_page_header && current_page_audio)
            throw FormatError("Ogg page mixes Vorbis headers and audio packets");
        if (current_page_header) {
            result.bundle.insert(result.bundle.end(),
                bytes.begin() + static_cast<std::ptrdiff_t>(current_page_start),
                bytes.begin() + static_cast<std::ptrdiff_t>(current_page_end));
            ++result.header_page_count;
            if (result.bundle.size() > maximum_bundle_bytes)
                throw FormatError("Vorbis header bundle exceeds configured limit");
        } else if (current_page_audio) {
            if (result.audio_offset == 0U) result.audio_offset = current_page_start;
            result.audio_pages.insert(result.audio_pages.end(),
                bytes.begin() + static_cast<std::ptrdiff_t>(current_page_start),
                bytes.begin() + static_cast<std::ptrdiff_t>(current_page_end));
            result.data_pages.insert(result.data_pages.end(),
                bytes.begin() + static_cast<std::ptrdiff_t>(current_page_start),
                bytes.begin() + static_cast<std::ptrdiff_t>(current_page_end));
        }
        pos = current_page_end;
    }
    if (first_page || header_packets != 3U || packet_open)
        throw FormatError("Ogg stream does not contain exactly three complete leading Vorbis headers");
    if (require_audio && !result.has_audio_page)
        throw FormatError("Ogg stream has no audio page after Vorbis headers");
    if (result.bundle.empty()) throw FormatError("Vorbis header pages were not captured");
    return result;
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
