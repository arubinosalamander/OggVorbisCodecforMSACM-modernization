#include "mode3_wave_adapter.hpp"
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

void append_u32(Bytes& bytes, std::uint32_t value) {
    for (unsigned i = 0; i < 4U; ++i)
        bytes.push_back(static_cast<std::uint8_t>(value >> (8U * i)));
}
void overwrite_u32(Bytes& bytes, std::size_t offset, std::uint32_t value) {
    for (unsigned i = 0; i < 4U; ++i)
        bytes[offset + i] = static_cast<std::uint8_t>(value >> (8U * i));
}
Bytes make_audio_page() {
    Bytes page{'O','g','g','S',0U,0x04U};
    for (unsigned i = 0; i < 8U; ++i) page.push_back(0U);
    append_u32(page, 0x10203040U);
    append_u32(page, 77U);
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
    page.push_back(0U);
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
    const Bytes padding_next = make_padding_page(0U, 1U);
    Bytes audio_data = padding_bos;
    audio_data.insert(audio_data.end(), padding_next.begin(), padding_next.end());
    const Bytes audio_page = make_audio_page();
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

    const Bytes mode3_wave = build_mode3_wave_from_mode2(identified, selected);
    const RiffDocument riff = RiffDocument::parse(mode3_wave, "WAVE");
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
        else if (id == "JUNK") saw_junk = true;
    }
    failures += check(fmt != nullptr && data != nullptr, "Mode 3 WAVE contains fmt and data chunks") ? 0U : 1U;
    failures += check(saw_fact && saw_junk, "Mode 3 WAVE preserves fact and ancillary chunks") ? 0U : 1U;
    if (fmt == nullptr || data == nullptr) return 1;

    const std::size_t fp = static_cast<std::size_t>(fmt->payload_offset);
    failures += check(read_u16(mode3_wave, fp) == 0x6771U,
                      "Mode 2+ maps to Mode 3+ format tag") ? 0U : 1U;
    failures += check(read_u32(mode3_wave, fp + 4U) == selected.sample_rate &&
                      read_u32(mode3_wave, fp + 8U) == selected.average_bytes_per_second,
                      "Mode 3 format metadata comes from the selected profile") ? 0U : 1U;
    failures += check(read_u16(mode3_wave, fp + 16U) == 8U &&
                      Bytes(mode3_wave.begin() + static_cast<std::ptrdiff_t>(fp + 18U),
                            mode3_wave.begin() + static_cast<std::ptrdiff_t>(fp + 26U)) ==
                          spec.version_prefix,
                      "Mode 3 retains only the legacy version prefix, not the raw profile bundle") ? 0U : 1U;

    const std::size_t db = static_cast<std::size_t>(data->payload_offset);
    const std::size_t de = db + static_cast<std::size_t>(data->payload_size);
    const Bytes output_audio(mode3_wave.begin() + static_cast<std::ptrdiff_t>(db),
                             mode3_wave.begin() + static_cast<std::ptrdiff_t>(de));
    failures += check(output_audio == audio_data,
                      "Mode 3 strips the header profile and preserves compressed/auxiliary Ogg pages byte-for-byte") ? 0U : 1U;
    const OggAudioStreamInfo audio_info = validate_ogg_audio_pages(output_audio);
    failures += check(audio_info.serial == 0x10203040U,
                      "Mode 3 audio stream remains structurally valid") ? 0U : 1U;

    if (failures != 0U) {
        std::cerr << failures << " Mode 3 output adapter test(s) failed\n";
        return 1;
    }
    std::cout << "All Mode 3 output adapter tests passed\n";
    return 0;
}
