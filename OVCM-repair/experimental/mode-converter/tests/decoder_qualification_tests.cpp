#include "mode1_input_adapter.hpp"
#include "mode1_wave_adapter.hpp"
#include "mode2/mode2.hpp"
#include "mode2_profile_adapter.hpp"
#include "mode3_input_adapter.hpp"
#include "mode3_wave_adapter.hpp"
#include "profile_catalog_adapter.hpp"

#include "decoder.h"
#include "encoder.h"
#include "riff/riff.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {
using ovcm::repair::Bytes;
using ovcm::repair::RiffDocument;

Bytes wave_data(const Bytes& wave) {
    const auto riff=RiffDocument::parse(wave,"WAVE");
    Bytes data;
    for(const auto index:riff.children_of(static_cast<std::size_t>(-1))) {
        const auto& chunk=riff.chunks[index];
        if(chunk.id_string()!="data") continue;
        const auto begin=static_cast<std::size_t>(chunk.payload_offset);
        const auto end=begin+static_cast<std::size_t>(chunk.payload_size);
        data.insert(data.end(),wave.begin()+static_cast<std::ptrdiff_t>(begin),
                    wave.begin()+static_cast<std::ptrdiff_t>(end));
    }
    return data;
}

void decode_and_check(const std::string& label,const Bytes& wave,bool mode1,
                      const ovcm::repair::profile::HeaderProfile& profile) {
    Bytes ogg=wave_data(wave);
    std::uint64_t terminal=0;
    if(mode1) {
        const auto parsed=ovcm::repair::parse_vorbis_headers(ogg,true);
        terminal=parsed.terminal_granule;
        ogg=parsed.audio_pages;
    } else {
        terminal=ovcm::repair::validate_ogg_audio_pages(ogg).terminal_granule;
    }
    vorbis_mf::Decoder decoder(profile.sample_rate,profile.channels,profile.bundle);
    Bytes pcm;
    for(std::size_t offset=0;offset<ogg.size();) {
        const std::size_t count=std::min<std::size_t>(16384U,ogg.size()-offset);
        const Bytes part=decoder.push(ogg.data()+offset,count);
        pcm.insert(pcm.end(),part.begin(),part.end());
        offset+=count;
    }
    decoder.finish();
    const std::size_t frame_bytes=static_cast<std::size_t>(profile.channels)*2U;
    if(pcm.empty()||pcm.size()%frame_bytes!=0U)
        throw std::runtime_error(label+": decoder returned no complete PCM frames");
    const auto frames=static_cast<std::uint64_t>(pcm.size()/frame_bytes);
    if(frames!=terminal)
        throw std::runtime_error(label+": decoded PCM frame count differs from terminal granule");
}
}

int main() {
    using namespace ovcm::repair;
    using namespace ovcm::repair::mode_converter;
    try {
        const auto catalog=load_header_profile_catalog();
        const auto selected_it=std::find_if(catalog.begin(),catalog.end(),
            [](const profile::HeaderProfile& p) {
                return p.table_id=="upstream V2" && p.sample_rate==44100U &&
                       p.channels==2U;
            });
        if(selected_it==catalog.end())
            throw std::runtime_error("no upstream V2 44.1-kHz stereo profile is available");
        const profile::HeaderProfile selected=*selected_it;
        const auto* mode=vorbis_mf::find_mode(0x6751U);
        if(mode==nullptr) throw std::runtime_error("upstream Mode 3 encoder mode is unavailable");
        vorbis_mf::Encoder encoder(selected.sample_rate,selected.channels,
                                   selected.average_bytes_per_second,*mode);
        if(encoder.headers!=selected.bundle)
            throw std::runtime_error("upstream profile table does not match encoder header generation");

        constexpr unsigned frame_count=16384U;
        Bytes pcm;
        pcm.reserve(static_cast<std::size_t>(frame_count)*selected.channels*2U);
        for(unsigned i=0;i<frame_count;++i) {
            const double phase=2.0*3.14159265358979323846*440.0*
                static_cast<double>(i)/selected.sample_rate;
            const auto sample=static_cast<std::int16_t>(12000.0*std::sin(phase));
            const auto value=static_cast<std::uint16_t>(sample);
            for(unsigned ch=0;ch<selected.channels;++ch) {
                pcm.push_back(static_cast<std::uint8_t>(value));
                pcm.push_back(static_cast<std::uint8_t>(value>>8U));
            }
        }
        const Bytes compressed=encoder.push(pcm.data(),pcm.size(),true);
        if(compressed.empty()) throw std::runtime_error("encoder produced no compressed audio");

        Mode2WaveSpec spec;
        spec.output_tag=0x6750U;
        spec.channels=selected.channels;
        spec.sample_rate=selected.sample_rate;
        spec.average_bytes_per_second=selected.average_bytes_per_second;
        spec.version_prefix={1U,2U,2U,0x20U,0x31U,0x12U,1U,0x20U};
        spec.profile_bundle=selected.bundle;
        spec.ogg_data=compressed;
        const Bytes mode2=build_mode2_wave_common(spec);
        const auto mode2_identified=identify_mode2_header_profile(mode2,catalog);
        const Bytes mode1=build_mode1_wave_from_mode2(mode2_identified,selected);
        const Bytes mode3=build_mode3_wave_from_mode2(mode2_identified,selected);

        const auto mode1_extracted=extract_mode1_wave(mode1);
        const Bytes mode2_from_mode1=build_mode2_wave_from_mode1(mode1_extracted);
        const auto mode1_identified=identify_mode1_wave(mode1,catalog);
        const Bytes mode3_from_mode1=build_mode3_wave_from_mode2(mode1_identified,selected);

        const auto mode3_identified=identify_mode3_wave_with_profile(mode3,selected.bundle,catalog);
        const Bytes mode1_from_mode3=build_mode1_wave_from_mode2(mode3_identified,selected);
        const Bytes mode2_from_mode3=build_mode2_wave_from_mode3(mode3_identified,selected);

        decode_and_check("Mode 2 input",mode2,false,selected);
        decode_and_check("Mode 2 -> Mode 1",mode1,true,selected);
        decode_and_check("Mode 2 -> Mode 3",mode3,false,selected);
        decode_and_check("Mode 1 -> Mode 2",mode2_from_mode1,false,selected);
        decode_and_check("Mode 1 -> Mode 3",mode3_from_mode1,false,selected);
        decode_and_check("Mode 3 -> Mode 1",mode1_from_mode3,true,selected);
        decode_and_check("Mode 3 -> Mode 2",mode2_from_mode3,false,selected);

        if(wave_data(mode2_from_mode1)!=mode1_extracted.ogg_data ||
           wave_data(mode3_from_mode1)!=mode1_extracted.ogg_data ||
           wave_data(mode2_from_mode3)!=wave_data(mode3))
            throw std::runtime_error("a conversion changed compressed Ogg page bytes");
        std::cout<<"All six directed conversions decoded to the terminal PCM granule.\n";
        return 0;
    } catch(const std::exception& error) {
        std::cerr<<"Mode converter decoder qualification failed: "<<error.what()<<'\n';
        return 1;
    }
}
