#include "mode1_wave_adapter.hpp"
#include "mode2/mode2.hpp"
#include "mode2_profile_adapter.hpp"
#include "mode3_input_adapter.hpp"
#include "mode3_wave_adapter.hpp"
#include "profile_catalog_adapter.hpp"

#include <algorithm>
#include <cstdint>
#include <iostream>

namespace {
using ovcm::repair::Bytes;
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
    const auto from_mode3=identify_mode3_wave_with_profile(mode3,it->bundle,catalog);
    const Bytes rebuilt_mode2=build_mode2_wave_from_mode3(from_mode3,*it);
    validate_mode2_wave(rebuilt_mode2);
    const Bytes rebuilt_mode1=build_mode1_wave_from_mode2(from_mode3,*it);
    if(parse_vorbis_headers(it->bundle,false).header_packets.size()!=3U ||
       rebuilt_mode1.empty()) return 2;
    std::cout<<"Mode 3 sidecar-backed Mode 1/Mode 2 adapters passed\n";
    return 0;
}
