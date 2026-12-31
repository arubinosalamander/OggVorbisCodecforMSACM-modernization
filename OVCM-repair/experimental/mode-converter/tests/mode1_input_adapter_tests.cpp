#include "mode1_input_adapter.hpp"
#include "mode1_wave_adapter.hpp"
#include "mode2/mode2.hpp"
#include "profile_catalog_adapter.hpp"

#include <algorithm>
#include <cstdint>
#include <iostream>
#include <string>

namespace {
using ovcm::repair::Bytes;
void append_u32(Bytes& b, std::uint32_t v) {
    for (unsigned i = 0; i < 4U; ++i) b.push_back(static_cast<std::uint8_t>(v >> (8U * i)));
}
void overwrite_u32(Bytes& b, std::size_t p, std::uint32_t v) {
    for (unsigned i = 0; i < 4U; ++i) b[p + i] = static_cast<std::uint8_t>(v >> (8U * i));
}
Bytes audio_page() {
    Bytes p{'O','g','g','S',0U,0x04U};
    for (unsigned i = 0; i < 8U; ++i) p.push_back(0U);
    append_u32(p, 0x12345678U);
    append_u32(p, 0U);
    append_u32(p, 0U);
    p.push_back(1U); p.push_back(1U); p.push_back(0U);
    overwrite_u32(p, 22U, ovcm::repair::ogg_crc(p.data(), p.size()));
    return p;
}
Bytes padding_page(std::uint8_t flags, std::uint32_t sequence) {
    Bytes p{'O','g','g','S',0U,flags};
    for (unsigned i = 0; i < 8U; ++i) p.push_back(0U);
    append_u32(p, 0xffffffffU);
    append_u32(p, sequence);
    append_u32(p, 0U);
    p.push_back(1U); p.push_back(0U); p.push_back(0U);
    overwrite_u32(p, 22U, ovcm::repair::ogg_crc(p.data(), p.size()));
    return p;
}
}
int main() {
    using namespace ovcm::repair;
    using namespace ovcm::repair::mode_converter;
    const auto catalog = load_header_profile_catalog();
    const auto selected = std::find_if(catalog.begin(), catalog.end(),
        [](const profile::HeaderProfile& p) { return p.table_id == "ACM/V1"; });
    if (selected == catalog.end()) return 1;

    Mode2WaveSpec spec;
    spec.output_tag = 0x6750U;
    spec.channels = selected->channels;
    spec.sample_rate = selected->sample_rate;
    spec.average_bytes_per_second = selected->average_bytes_per_second;
    spec.version_prefix = {1U,2U,2U,0x20U,0x31U,0x12U,1U,0x20U};
    spec.profile_bundle = selected->bundle;
    spec.ogg_data = audio_page();
    const Bytes mode2 = build_mode2_wave_common(spec);
    const auto identified = identify_mode2_header_profile(mode2, catalog);
    const Bytes mode1 = build_mode1_wave_from_mode2(identified, *selected);

    const Mode1WaveExtraction extracted = extract_mode1_wave(mode1);
    const auto extracted_matches = profile::identify_header_profile(extracted.profile_bundle, catalog);
    const bool extracted_profile_matches = std::any_of(
        extracted_matches.begin(), extracted_matches.end(), [&](const auto& match) {
            return match.table_id == selected->table_id &&
                   match.table_index == selected->table_index;
        });
    if (!extracted_profile_matches || extracted.sample_rate != selected->sample_rate ||
        extracted.channels != selected->channels)
        return 2;
    const Bytes rebuilt = build_mode2_wave_from_mode1(extracted);
    validate_mode2_wave(rebuilt);
    const Mode1WaveExtraction roundtrip = extract_mode1_wave(
        build_mode1_wave_from_mode2(identify_mode2_header_profile(rebuilt, catalog), *selected));
    const auto roundtrip_matches = profile::identify_header_profile(roundtrip.profile_bundle, catalog);
    const bool roundtrip_profile_matches = std::any_of(
        roundtrip_matches.begin(), roundtrip_matches.end(), [&](const auto& match) {
            return match.table_id == selected->table_id &&
                   match.table_index == selected->table_index;
        });
    if (!roundtrip_profile_matches || roundtrip.ogg_data != extracted.ogg_data)
        return 3;
    Mode2WaveSpec plus_spec = spec;
    plus_spec.output_tag = 0x6770U;
    plus_spec.ogg_data = padding_page(0x02U, 0U);
    const Bytes padding_next = padding_page(0U, 1U);
    plus_spec.ogg_data.insert(plus_spec.ogg_data.end(), padding_next.begin(), padding_next.end());
    const Bytes plus_audio = audio_page();
    plus_spec.ogg_data.insert(plus_spec.ogg_data.end(), plus_audio.begin(), plus_audio.end());
    const Bytes plus_mode2 = build_mode2_wave_common(plus_spec);
    const auto plus_identified = identify_mode2_header_profile(plus_mode2, catalog);
    const Bytes plus_mode1 = build_mode1_wave_from_mode2(plus_identified, *selected);
    const auto plus_extracted = extract_mode1_wave(plus_mode1);
    const Bytes plus_rebuilt = build_mode2_wave_from_mode1(plus_extracted);
    validate_mode2_wave(plus_rebuilt);
    const auto plus_mode2_extracted = extract_mode2_profile(plus_rebuilt);
    if (plus_mode2_extracted.ogg_audio_pages != plus_extracted.ogg_data ||
        plus_mode2_extracted.ogg_audio_pages.size() <= plus_audio.size())
        return 4;
    std::cout << "Mode 1 -> Mode 2 adapter round-trip, including auxiliary pages, passed\n";

    return 0;
}
