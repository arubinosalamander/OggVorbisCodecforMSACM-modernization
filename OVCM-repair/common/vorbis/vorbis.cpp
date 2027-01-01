#include "vorbis.hpp"
#include <array>
#include <algorithm>
#include <limits>
#include <cstddef>
namespace ovcm::repair {
namespace {
std::uint32_t read_u32(const Bytes& b, std::size_t p) {
 if (p > b.size() || b.size()-p < 4) throw FormatError("truncated 32-bit field");
 return static_cast<std::uint32_t>(b[p]) | (static_cast<std::uint32_t>(b[p+1])<<8U) | (static_cast<std::uint32_t>(b[p+2])<<16U) | (static_cast<std::uint32_t>(b[p+3])<<24U);
}
std::uint64_t read_u64(const Bytes& b, std::size_t p) {
 if (p > b.size() || b.size()-p < 8) throw FormatError("truncated 64-bit field");
 std::uint64_t v=0; for(unsigned i=0;i<8;++i) v |= static_cast<std::uint64_t>(b[p+i]) << (8U*i); return v;
}
bool equal4(const std::uint8_t* p,const char* s) { return p[0]==static_cast<std::uint8_t>(s[0]) && p[1]==static_cast<std::uint8_t>(s[1]) && p[2]==static_cast<std::uint8_t>(s[2]) && p[3]==static_cast<std::uint8_t>(s[3]); }

}
VorbisHeaders parse_vorbis_headers(const Bytes& bytes, bool require_audio,
                                   std::size_t maximum_bundle_bytes,
                                   bool allow_container_terminated_stream) {
    if (bytes.empty()) throw FormatError("Ogg input is empty");
    VorbisHeaders result;
    std::size_t pos = 0;
    std::uint32_t expected_sequence = 0;
    bool first_page = true;
    bool packet_open = false;
    bool saw_eos = false;
    std::uint64_t last_primary_granule = std::numeric_limits<std::uint64_t>::max();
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
            // Ogg multiplexing permits either logical stream's BOS page
            // to appear first. Preserve the auxiliary stream independently;
            // the primary stream still validates its own BOS and sequence.
            if (segment_count != 1U)
                throw FormatError("auxiliary Ogg padding page has an unexpected segment count");
            if (bytes[pos + 27U] != 0U)
                throw FormatError("auxiliary Ogg padding page is not a zero-length packet");
            if (read_u64(bytes, pos + 6U) != 0U)
                throw FormatError("auxiliary Ogg padding page has a non-zero granule position");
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
        last_primary_granule = read_u64(bytes, pos + 6U);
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
                    result.header_packets.push_back(packet);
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
    // Classic AVI muxers can terminate the indexed audio chunk sequence
    // without writing an Ogg EOS flag. In that container-specific case the
    // final primary page granule is the stream's terminal sample landmark.
    if (allow_container_terminated_stream && !result.has_terminal_granule) {
        if (last_primary_granule == std::numeric_limits<std::uint64_t>::max())
            throw FormatError("container-terminated Ogg stream has no final primary granule");
        result.terminal_granule = last_primary_granule;
        result.has_terminal_granule = true;
    }
    if (require_audio && !result.has_audio_page)
        throw FormatError("Ogg stream has no audio page after Vorbis headers");
    if (result.bundle.empty()) throw FormatError("Vorbis header pages were not captured");
    return result;
}

std::optional<VorbisHeaders> parse_leading_vorbis_headers_if_present(
    const Bytes& bytes, std::size_t maximum_bundle_bytes) {
    // Inspect only enough of the first packet to distinguish a Vorbis
    // Identification Header from a headerless audio stream. Full framing,
    // CRC, packet order and packet completeness are checked by the parser.
    Bytes first_packet_prefix;
    std::size_t offset = 0U;
    bool packet_complete = false;
    while (offset < bytes.size() && !packet_complete &&
           first_packet_prefix.size() < 7U) {
        if (bytes.size() - offset < 27U ||
            !equal4(bytes.data() + offset, "OggS") || bytes[offset + 4U] != 0U)
            return std::nullopt;
        const std::size_t segment_count = bytes[offset + 26U];
        if (segment_count > bytes.size() - offset - 27U)
            return std::nullopt;
        std::size_t body_size = 0U;
        for (std::size_t i = 0; i < segment_count; ++i) {
            const std::size_t lace = bytes[offset + 27U + i];
            if (lace > bytes.size() - offset - 27U - segment_count - body_size)
                return std::nullopt;
            body_size += lace;
        }
        const std::size_t page_size = 27U + segment_count + body_size;
        if (page_size > bytes.size() - offset) return std::nullopt;
        std::size_t body = offset + 27U + segment_count;
        for (std::size_t i = 0; i < segment_count &&
             first_packet_prefix.size() < 7U; ++i) {
            const std::size_t lace = bytes[offset + 27U + i];
            const std::size_t take = std::min<std::size_t>(
                lace, 7U - first_packet_prefix.size());
            first_packet_prefix.insert(first_packet_prefix.end(),
                bytes.begin() + static_cast<std::ptrdiff_t>(body),
                bytes.begin() + static_cast<std::ptrdiff_t>(body + take));
            body += lace;
            if (lace < 255U) {
                packet_complete = true;
                break;
            }
        }
        offset += page_size;
    }
    static constexpr std::array<std::uint8_t, 7> signature{
        0x01U, 'v', 'o', 'r', 'b', 'i', 's'};
    if (first_packet_prefix.empty()) return std::nullopt;
    const bool header_packet_type = first_packet_prefix[0] == 0x01U ||
        first_packet_prefix[0] == 0x03U || first_packet_prefix[0] == 0x05U;
    if (!header_packet_type) return std::nullopt;
    if (first_packet_prefix.size() != signature.size() ||
        !std::equal(first_packet_prefix.begin(), first_packet_prefix.end(),
                    signature.begin()))
        throw FormatError("in-band Vorbis header packet has an invalid signature");
    return parse_vorbis_headers(bytes, true, maximum_bundle_bytes);
}

} // namespace ovcm::repair
