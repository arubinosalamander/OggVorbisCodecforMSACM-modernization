#include "ogg.hpp"
#include <algorithm>
#include <limits>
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
OggAudioStreamInfo validate_ogg_audio_pages(const Bytes& data,
                                            std::uint32_t padding_serial,
                                            bool allow_container_termination) {
    if (data.empty()) throw FormatError("Ogg audio data is empty");
    std::size_t position = 0;
    bool target_found = false;
    bool target_page_seen = false;
    bool packet_open = false;
    bool eos = false;
    std::uint64_t last_granule = std::numeric_limits<std::uint64_t>::max();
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

        if (serial != padding_serial) {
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
            last_granule = read_u64(data, position + 6U);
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
    if (!target_found || (!eos && !allow_container_termination))
        throw FormatError("Ogg data has no complete target audio stream with EOS");
    if (!eos) {
        if (packet_open)
            throw FormatError("container-terminated Ogg audio ends with an incomplete packet");
        if (last_granule == std::numeric_limits<std::uint64_t>::max())
            throw FormatError("container-terminated Ogg audio has no final primary granule");
        result.terminal_granule = last_granule;
    }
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
} // namespace ovcm::repair
