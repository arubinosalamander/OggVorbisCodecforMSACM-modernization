#include "profile/header_generation.hpp"

#include "ogg/ogg.hpp"

#include <algorithm>
#include <limits>

namespace ovcm::repair::profile {
namespace {

std::uint32_t read_u32(const Bytes& bytes, std::size_t offset) {
    if (offset > bytes.size() || bytes.size() - offset < 4U) {
        throw FormatError("truncated Ogg page field in header generation");
    }
    return static_cast<std::uint32_t>(bytes[offset]) |
        (static_cast<std::uint32_t>(bytes[offset + 1U]) << 8U) |
        (static_cast<std::uint32_t>(bytes[offset + 2U]) << 16U) |
        (static_cast<std::uint32_t>(bytes[offset + 3U]) << 24U);
}

void write_u32(Bytes& bytes, std::size_t offset, std::uint32_t value) {
    if (offset > bytes.size() || bytes.size() - offset < 4U) {
        throw FormatError("Ogg page rewrite is out of bounds");
    }
    for (unsigned i = 0; i < 4U; ++i) {
        bytes[offset + i] = static_cast<std::uint8_t>(value >> (8U * i));
    }
}

std::size_t page_size_at(const Bytes& bytes, std::size_t offset) {
    if (offset > bytes.size() || bytes.size() - offset < 27U ||
        bytes[offset] != static_cast<std::uint8_t>('O') ||
        bytes[offset + 1U] != static_cast<std::uint8_t>('g') ||
        bytes[offset + 2U] != static_cast<std::uint8_t>('g') ||
        bytes[offset + 3U] != static_cast<std::uint8_t>('S') ||
        bytes[offset + 4U] != 0U) {
        throw FormatError("invalid Ogg page in header profile");
    }
    const std::size_t segments = bytes[offset + 26U];
    if (segments > bytes.size() - offset - 27U) {
        throw FormatError("truncated Ogg lacing table in header profile");
    }
    std::size_t body_size = 0;
    for (std::size_t i = 0; i < segments; ++i) {
        const std::size_t lace = bytes[offset + 27U + i];
        if (lace > std::numeric_limits<std::size_t>::max() - body_size) {
            throw FormatError("Ogg page body size overflow in header profile");
        }
        body_size += lace;
    }
    const std::size_t header_size = 27U + segments;
    if (body_size > bytes.size() - offset - header_size) {
        throw FormatError("truncated Ogg page body in header profile");
    }
    return header_size + body_size;
}

} // namespace

Bytes generate_header_pages(const HeaderProfile& profile,
                            std::uint32_t target_serial,
                            std::uint32_t first_sequence) {
    if (target_serial == 0xffffffffU) {
        throw FormatError("reserved auxiliary-stream serial cannot identify a Vorbis audio stream");
    }
    const VorbisHeaders parsed = parse_vorbis_headers(profile.bundle, false);
    if (parsed.bundle.size() != profile.bundle.size() ||
        !parsed.audio_pages.empty() || !parsed.data_pages.empty() ||
        parsed.header_packets.size() != 3U) {
        throw FormatError("header generation requires a canonical three-header profile bundle");
    }
    if (parsed.sample_rate != profile.sample_rate ||
        parsed.channels != profile.channels) {
        throw FormatError("header profile metadata does not match its Identification Header");
    }

    Bytes generated;
    std::size_t offset = 0;
    std::uint64_t page_index = 0;
    while (offset < profile.bundle.size()) {
        const std::size_t size = page_size_at(profile.bundle, offset);
        if (page_index > static_cast<std::uint64_t>(
                std::numeric_limits<std::uint32_t>::max() - first_sequence)) {
            throw FormatError("generated Ogg header sequence number overflows");
        }
        Bytes page(profile.bundle.begin() + static_cast<std::ptrdiff_t>(offset),
                   profile.bundle.begin() + static_cast<std::ptrdiff_t>(offset + size));
        const std::uint32_t sequence =
            first_sequence + static_cast<std::uint32_t>(page_index);
        write_u32(page, 14U, target_serial);
        write_u32(page, 18U, sequence);
        write_u32(page, 22U, 0U);
        write_u32(page, 22U, ogg_crc(page.data(), page.size()));
        generated.insert(generated.end(), page.begin(), page.end());
        offset += size;
        ++page_index;
    }
    if (page_index == 0U) {
        throw FormatError("header profile contains no Ogg pages");
    }
    return generated;
}

} // namespace ovcm::repair::profile
