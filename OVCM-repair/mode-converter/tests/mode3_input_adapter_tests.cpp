#include "mode1_wave_adapter.hpp"
#include "mode2/mode2.hpp"
#include "mode2_profile_adapter.hpp"
#include "mode3_input_adapter.hpp"
#include "mode3_wave_adapter.hpp"
#include "profile_catalog_adapter.hpp"
#include "profile/header_generation.hpp"
#include "riff/riff.hpp"

#include <algorithm>
#include <cstdint>
#include <iostream>
#include <stdexcept>

namespace {
using ovcm::repair::Bytes;
using ovcm::repair::RiffDocument;
void append_u32(Bytes& b, std::uint32_t v) {
    for (unsigned i=0;i<4U;++i) b.push_back(static_cast<std::uint8_t>(v>>(8U*i)));
}
void patch_u32(Bytes& b,std::size_t p,std::uint32_t v) {
    for(unsigned i=0;i<4U;++i) b[p+i]=static_cast<std::uint8_t>(v>>(8U*i));
}
Bytes audio_page() {
    Bytes p{'O','g','g','S',0U,0x04U};
    for(unsigned i=0;i<8U;++i) p.push_back(0U);
    append_u32(p,0x31415926U); append_u32(p,0U); append_u32(p,0U);
    p.push_back(1U); p.push_back(1U); p.push_back(0U);
    patch_u32(p,22U,ovcm::repair::ogg_crc(p.data(),p.size()));
    return p;
}

Bytes replace_mode3_data(const Bytes& wave, const Bytes& data) {
    const auto riff = RiffDocument::parse(wave, "WAVE");
    for (const auto index : riff.children_of(static_cast<std::size_t>(-1))) {
        const auto& chunk = riff.chunks[index];
        if (chunk.id_string() != "data") continue;
        Bytes output(wave.begin(),
            wave.begin() + static_cast<std::ptrdiff_t>(chunk.header_offset));
        output.insert(output.end(), {'d','a','t','a'});
        append_u32(output, static_cast<std::uint32_t>(data.size()));
        output.insert(output.end(), data.begin(), data.end());
        if ((data.size() & 1U) != 0U) output.push_back(0U);
        output.insert(output.end(),
            wave.begin() + static_cast<std::ptrdiff_t>(chunk.padded_end), wave.end());
        patch_u32(output, 4U, static_cast<std::uint32_t>(output.size() - 8U));
        return output;
    }
    throw std::runtime_error("Mode 3 fixture has no data chunk");
}
}
int main() {
    using namespace ovcm::repair;
    using namespace ovcm::repair::mode_converter;
    const auto catalog=load_header_profile_catalog();
    const auto it=std::find_if(catalog.begin(),catalog.end(),
        [](const profile::HeaderProfile& p){return p.table_id=="ACM/V1";});
    if(it==catalog.end()) return 1;
    Mode2WaveSpec spec;
    spec.output_tag=0x6750U; spec.channels=it->channels;
    spec.sample_rate=it->sample_rate;
    spec.average_bytes_per_second=it->average_bytes_per_second;
    spec.version_prefix={1U,2U,2U,0x20U,0x31U,0x12U,1U,0x20U};
    spec.profile_bundle=it->bundle; spec.ogg_data=audio_page();
    const Bytes mode2=build_mode2_wave_common(spec);
    const auto identified=identify_mode2_header_profile(mode2,catalog);
    const Bytes mode3=build_mode3_wave_from_mode2(identified,*it);
    const auto from_mode3=identify_mode3_wave_with_profile(mode3,Bytes{},catalog);
    if (from_mode3.input.profile_bundle.size() != 0U)
        throw std::runtime_error("sidecar-free Mode 3 input unexpectedly acquired an embedded profile");
    const Bytes rebuilt_mode2=build_mode2_wave_from_mode3(from_mode3,*it);
    validate_mode2_wave(rebuilt_mode2);
    const Bytes rebuilt_mode1=build_mode1_wave_from_mode2(from_mode3,*it);
    if(parse_vorbis_headers(it->bundle,false).header_packets.size()!=3U ||
       rebuilt_mode1.empty()) return 2;

    // Historical Mode 3 data may also contain the three header pages in-band.
    Bytes inband = profile::generate_header_pages(*it, 0x31415926U);
    const auto inband_info = parse_vorbis_headers(inband, false);
    Bytes inband_audio = audio_page();
    patch_u32(inband_audio, 18U,
              static_cast<std::uint32_t>(inband_info.header_page_count));
    patch_u32(inband_audio, 22U, 0U);
    patch_u32(inband_audio, 22U, ogg_crc(inband_audio.data(), inband_audio.size()));
    inband.insert(inband.end(), inband_audio.begin(), inband_audio.end());
    const Bytes original_mode3 = replace_mode3_data(mode3, inband);
    const auto original_riff = RiffDocument::parse(original_mode3, "WAVE");
    bool fixture_starts_with_ogg = false;
    for (const auto index : original_riff.children_of(static_cast<std::size_t>(-1))) {
        const auto& chunk = original_riff.chunks[index];
        if (chunk.id_string() == "data") {
            const auto begin = static_cast<std::size_t>(chunk.payload_offset);
            fixture_starts_with_ogg = original_mode3.size() - begin >= 4U &&
                original_mode3[begin] == 'O' && original_mode3[begin + 1U] == 'g' &&
                original_mode3[begin + 2U] == 'g' && original_mode3[begin + 3U] == 'S';
        }
    }
    if (!fixture_starts_with_ogg)
        throw std::runtime_error("in-band Mode 3 fixture does not begin with an Ogg page");
    Mode2ProfileIdentification original_identified;
    try {
        original_identified = identify_mode3_wave_with_profile(original_mode3, it->bundle, catalog);
    } catch (const std::exception& error) {
        throw std::runtime_error(std::string("identifying original in-band Mode 3 input failed: ") +
                                 error.what());
    }
    if (original_identified.input.ogg_audio_pages != inband_audio) return 3;
    const auto conflicting = std::find_if(catalog.begin(), catalog.end(),
        [&](const profile::HeaderProfile& item) {
            return item.sample_rate == it->sample_rate &&
                   item.channels == it->channels && item.bundle != it->bundle;
        });
    if (conflicting != catalog.end()) {
        bool mismatch_rejected = false;
        try {
            (void)identify_mode3_wave_with_profile(original_mode3, conflicting->bundle, catalog);
        } catch (const FormatError&) {
            mismatch_rejected = true;
        }
        if (!mismatch_rejected) return 5;
    }
    Bytes original_rebuilt_mode1;
    try {
        original_rebuilt_mode1 = build_mode1_wave_from_mode2(original_identified, *it);
    } catch (const std::exception& error) {
        throw std::runtime_error(std::string("rebuilding original in-band Mode 3 input failed: ") +
                                 error.what());
    }
    const auto original_mode1_riff = RiffDocument::parse(original_rebuilt_mode1, "WAVE");
    bool original_mode1_matches = false;
    for (const auto index : original_mode1_riff.children_of(static_cast<std::size_t>(-1))) {
        const auto& chunk = original_mode1_riff.chunks[index];
        if (chunk.id_string() != "data") continue;
        const auto begin = static_cast<std::size_t>(chunk.payload_offset);
        const auto end = begin + static_cast<std::size_t>(chunk.payload_size);
        const Bytes output_ogg(
            original_rebuilt_mode1.begin() + static_cast<std::ptrdiff_t>(begin),
            original_rebuilt_mode1.begin() + static_cast<std::ptrdiff_t>(end));
        const auto original_mode1_headers = parse_vorbis_headers(output_ogg, true);
        original_mode1_matches =
            original_mode1_headers.header_packets == inband_info.header_packets &&
            original_mode1_headers.audio_pages == inband_audio;
    }
    if (!original_mode1_matches) return 4;
    std::cout<<"Mode 3 sidecar-free and sidecar-backed Mode 1/Mode 2 adapters passed\n";
    return 0;
}
