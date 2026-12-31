#include "mode1_wave_adapter.hpp"
#include "profile/header_generation.hpp"
#include "profile_catalog_adapter.hpp"

#include "mode2/mode2.hpp"
#include "ogg/ogg.hpp"
#include "riff/riff.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

namespace {
using ovcm::repair::Bytes;

void append_u16(Bytes& bytes, std::uint16_t value) {
    bytes.push_back(static_cast<std::uint8_t>(value));
    bytes.push_back(static_cast<std::uint8_t>(value >> 8U));
}
void append_u32(Bytes& bytes, std::uint32_t value) {
    for (unsigned i = 0; i < 4U; ++i)
        bytes.push_back(static_cast<std::uint8_t>(value >> (8U * i)));
}
void overwrite_u32(Bytes& bytes, std::size_t offset, std::uint32_t value) {
    for (unsigned i = 0; i < 4U; ++i)
        bytes[offset + i] = static_cast<std::uint8_t>(value >> (8U * i));
}
Bytes make_ogg_page(std::uint8_t flags, std::uint32_t serial,
                    std::uint32_t sequence) {
    Bytes page{'O','g','g','S',0U,flags};
    for (unsigned i = 0; i < 8U; ++i) page.push_back(0U);
    append_u32(page, serial);
    append_u32(page, sequence);
    append_u32(page, 0U);
    page.push_back(1U);
    page.push_back(1U);
    page.push_back(0U);
    overwrite_u32(page, 22U, ovcm::repair::ogg_crc(page.data(), page.size()));
    return page;
}
Bytes make_padding_page(std::uint8_t flags, std::uint32_t sequence) {
    Bytes page{'O','g','g','S',0U,flags};
    for (unsigned i = 0; i < 8U; ++i) page.push_back(0U);
    append_u32(page, 0xffffffffU);
    append_u32(page, sequence);
    append_u32(page, 0U);
    page.push_back(1U);
    page.push_back(0U); // one zero-length packet
    overwrite_u32(page, 22U, ovcm::repair::ogg_crc(page.data(), page.size()));
    return page;
}
Bytes make_junk_chunk() {
    Bytes chunk{'J','U','N','K'};
    append_u32(chunk, 3U);
    chunk.insert(chunk.end(), {0x11U,0x22U,0x33U,0U});
    return chunk;
}
std::uint16_t read_u16(const Bytes& bytes, std::size_t offset) {
    return static_cast<std::uint16_t>(bytes[offset]) |
        (static_cast<std::uint16_t>(bytes[offset + 1U]) << 8U);
}
std::uint32_t read_u32(const Bytes& bytes, std::size_t offset) {
    return static_cast<std::uint32_t>(bytes[offset]) |
        (static_cast<std::uint32_t>(bytes[offset + 1U]) << 8U) |
        (static_cast<std::uint32_t>(bytes[offset + 2U]) << 16U) |
        (static_cast<std::uint32_t>(bytes[offset + 3U]) << 24U);
}
bool check(bool condition, const std::string& message) {
    if (!condition) std::cerr << "FAIL: " << message << '\n';
    return condition;
}
} // namespace

int main() {
    using namespace ovcm::repair;
    using namespace ovcm::repair::mode_converter;
    unsigned failures = 0U;

    const auto catalog = load_header_profile_catalog();
    const auto selected_it = std::find_if(catalog.begin(), catalog.end(),
        [](const profile::HeaderProfile& entry) {
            return entry.table_id == "ACM/V1";
        });
    if (selected_it == catalog.end()) {
        std::cerr << "ACM/V1 profile table is empty\n";
        return 1;
    }
    const profile::HeaderProfile selected = *selected_it;

    const Bytes padding_bos = make_padding_page(0x02U, 0U);
    const Bytes padding_continuation = make_padding_page(0U, 1U);
    Bytes padding_pages = padding_bos;
    padding_pages.insert(padding_pages.end(), padding_continuation.begin(), padding_continuation.end());
    const Bytes audio_page = make_ogg_page(0x04U, 0x10203040U, 77U);
    Bytes audio_data = padding_pages;
    audio_data.insert(audio_data.end(), audio_page.begin(), audio_page.end());

    Mode2WaveSpec spec;
    spec.output_tag = 0x6770U;
    spec.channels = selected.channels;
    spec.sample_rate = selected.sample_rate;
    spec.average_bytes_per_second = selected.average_bytes_per_second;
    spec.version_prefix = {0x01U,0x02U,0x02U,0x20U,0x31U,0x12U,0x01U,0x20U};
    spec.profile_bundle = selected.bundle;
    spec.ogg_data = audio_data;
    spec.ancillary_chunks.push_back(make_junk_chunk());
    spec.add_fact_if_missing = true;
    const Bytes mode2_wave = build_mode2_wave_common(spec);
    const Mode2ProfileIdentification identified =
        identify_mode2_header_profile(mode2_wave, catalog);

    const Bytes mode1_wave = build_mode1_wave_from_mode2(identified, selected);
    const RiffDocument riff = RiffDocument::parse(mode1_wave, "WAVE");
    const auto top = riff.children_of(static_cast<std::size_t>(-1));
    const RiffChunk* fmt = nullptr;
    const RiffChunk* data = nullptr;
    bool saw_fact = false;
    bool saw_junk = false;
    for (const std::size_t index : top) {
        const RiffChunk& chunk = riff.chunks[index];
        const std::string id = chunk.id_string();
        if (id == "fmt ") fmt = &chunk;
        else if (id == "data") data = &chunk;
        else if (id == "fact") saw_fact = true;
        else if (id == "JUNK") {
            saw_junk = true;
            const std::size_t begin = static_cast<std::size_t>(chunk.header_offset);
            const std::size_t end = static_cast<std::size_t>(chunk.padded_end);
            failures += check(Bytes(mode1_wave.begin() + static_cast<std::ptrdiff_t>(begin),
                                    mode1_wave.begin() + static_cast<std::ptrdiff_t>(end)) ==
                              make_junk_chunk(),
                              "ancillary JUNK chunk is preserved byte-for-byte") ? 0U : 1U;
        }
    }
    failures += check(fmt != nullptr && data != nullptr, "Mode 1 WAVE contains fmt and data chunks") ? 0U : 1U;
    failures += check(saw_fact && saw_junk, "Mode 1 WAVE preserves fact and ancillary chunks") ? 0U : 1U;
    if (fmt == nullptr || data == nullptr) return 1;

    const std::size_t fp = static_cast<std::size_t>(fmt->payload_offset);
    failures += check(read_u16(mode1_wave, fp) == 0x676fU,
                      "Mode 2+ maps to Mode 1+ format tag") ? 0U : 1U;
    failures += check(read_u32(mode1_wave, fp + 4U) == selected.sample_rate &&
                      read_u32(mode1_wave, fp + 8U) == selected.average_bytes_per_second,
                      "Mode 1 format metadata comes from the selected profile") ? 0U : 1U;
    failures += check(read_u16(mode1_wave, fp + 16U) == 8U &&
                      Bytes(mode1_wave.begin() + static_cast<std::ptrdiff_t>(fp + 18U),
                            mode1_wave.begin() + static_cast<std::ptrdiff_t>(fp + 26U)) ==
                          spec.version_prefix,
                      "Mode 1 legacy version prefix is preserved") ? 0U : 1U;

    const std::size_t db = static_cast<std::size_t>(data->payload_offset);
    const std::size_t de = db + static_cast<std::size_t>(data->payload_size);
    const Bytes output_ogg(mode1_wave.begin() + static_cast<std::ptrdiff_t>(db),
                           mode1_wave.begin() + static_cast<std::ptrdiff_t>(de));
    const VorbisHeaders parsed = parse_vorbis_headers(output_ogg, true);
    const Bytes expected_headers = profile::generate_header_pages(selected, 0x10203040U);
    failures += check(parsed.bundle == expected_headers,
                      "Mode 1 output begins with generated profile header pages") ? 0U : 1U;
    const std::uint32_t first_audio_sequence = static_cast<std::uint32_t>(
        parse_vorbis_headers(expected_headers, false).header_page_count);
    const Bytes rebound_audio_page = make_ogg_page(0x04U, 0x10203040U, first_audio_sequence);
    Bytes expected_data_pages = padding_pages;
    expected_data_pages.insert(expected_data_pages.end(),
        rebound_audio_page.begin(), rebound_audio_page.end());
    failures += check(parsed.audio_pages == rebound_audio_page &&
                      parsed.data_pages == expected_data_pages,
                      "audio pages are sequence-rebound while auxiliary padding pages remain intact") ? 0U : 1U;
    if (parsed.audio_pages.size() == audio_page.size()) {
        for (std::size_t i = 0; i < audio_page.size(); ++i) {
            if ((i >= 18U && i < 26U)) continue; // sequence and CRC are intentionally rewritten
            if (parsed.audio_pages[i] != audio_page[i]) {
                failures += 1U;
                std::cerr << "FAIL: compressed audio page bytes changed outside sequence/CRC fields\n";
                break;
            }
        }
    }

    if (failures != 0U) {
        std::cerr << failures << " Mode 1 output adapter test(s) failed\n";
        return 1;
    }
    std::cout << "All Mode 1 output adapter tests passed\n";
    return 0;
}
