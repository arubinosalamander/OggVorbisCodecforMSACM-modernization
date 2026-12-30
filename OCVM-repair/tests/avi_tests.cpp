#include "avi_repair.hpp"

#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace ovcm::repair;

namespace {
void check(bool v,const char*m){if(!v)throw std::runtime_error(m);}
void four(Bytes&b,const char*s){for(int i=0;i<4;++i)b.push_back(static_cast<std::uint8_t>(s[i]));}
void u16(Bytes&b,std::uint16_t v){b.push_back(static_cast<std::uint8_t>(v));b.push_back(static_cast<std::uint8_t>(v>>8U));}
void u32(Bytes&b,std::uint32_t v){for(unsigned i=0;i<4;++i)b.push_back(static_cast<std::uint8_t>(v>>(8U*i)));}
std::size_t chunk(Bytes&b,const char*id,const Bytes&p){
 const auto pos=b.size();four(b,id);u32(b,static_cast<std::uint32_t>(p.size()));
 b.insert(b.end(),p.begin(),p.end());if(p.size()&1U)b.push_back(0);return pos;
}
Bytes packet(std::uint8_t type){
 Bytes p{type,'v','o','r','b','i','s'};
 p.resize(type==1?30U:type==3?16U:8U,0);
 if(type==1){p[11]=2;p[12]=0x44;p[13]=0xac;p[29]=1;}
 if(type==3)p[15]=1;
 return p;
}
Bytes page(const std::vector<Bytes>&packets,std::uint8_t flags,std::uint32_t seq,
           std::uint32_t serial=0x44332211U,std::uint64_t granule=0){
 Bytes b;four(b,"OggS");b.push_back(0);b.push_back(flags);
 for(unsigned i=0;i<8;++i)b.push_back(static_cast<std::uint8_t>(granule>>(8U*i)));
 u32(b,serial);u32(b,seq);u32(b,0);
 std::size_t segs=0;for(const auto&p:packets){if(p.size()>=255)throw std::runtime_error("test packet too large");++segs;}
 b.push_back(static_cast<std::uint8_t>(segs));
 for(const auto&p:packets)b.push_back(static_cast<std::uint8_t>(p.size()));
 for(const auto&p:packets)b.insert(b.end(),p.begin(),p.end());
 const auto crc=ogg_crc(b.data(),b.size());for(unsigned i=0;i<4;++i)b[22+i]=static_cast<std::uint8_t>(crc>>(8U*i));
 return b;
}
Bytes avi_fixture(bool corrupt_index=false){
 const Bytes p0=page({packet(1)},0x02,0);
 const Bytes p1=page({packet(3),packet(5)},0,1);
 const Bytes audio=page({Bytes{0,1,2,3}},0x04,2,0x44332211U,4);
 Bytes fmt;u16(fmt,0x674f);u16(fmt,2);u32(fmt,44100);u32(fmt,16000);u16(fmt,1);u16(fmt,16);u16(fmt,8);u32(fmt,0x20020201);u32(fmt,0x20011231);
 Bytes strh(56,0);strh[0]='a';strh[1]='u';strh[2]='d';strh[3]='s';
 // Classic AVI stream byte clock is deliberately unrelated to codec average bytes/sec.
 strh[20]=1;strh[24]=100;strh[28]=0;strh[32]=100;
 Bytes strlPayload;four(strlPayload,"strl");chunk(strlPayload,"strh",strh);chunk(strlPayload,"strf",fmt);
 Bytes hdrlPayload;four(hdrlPayload,"hdrl");chunk(hdrlPayload,"LIST",strlPayload);
 Bytes out;four(out,"RIFF");u32(out,0);four(out,"AVI ");chunk(out,"LIST",hdrlPayload);
 Bytes moviPayload;four(moviPayload,"movi");
 // The two header pages are coalesced in one unindexed JUNK chunk.
 Bytes headerBundle=p0;headerBundle.insert(headerBundle.end(),p1.begin(),p1.end());
 // Rebuild movi contents in exact order: header carrier, unrelated JUNK, indexed audio.
 moviPayload.resize(4);
 chunk(moviPayload,"JUNK",headerBundle);
 chunk(moviPayload,"JUNK",Bytes{0x55,0x66,0x77});
 const auto moviChunkStart=out.size();
 const auto moviTypePos=moviChunkStart+8U;
 const auto audioChunkStart=moviTypePos+moviPayload.size();
 chunk(moviPayload,"00wb",audio);
 chunk(out,"LIST",moviPayload);
 Bytes index;
 four(index,"00wb");u32(index,0x10);
 std::uint32_t offset=static_cast<std::uint32_t>(audioChunkStart-moviTypePos);
 if(corrupt_index)offset+=4;
 u32(index,offset);u32(index,static_cast<std::uint32_t>(audio.size()));
 chunk(out,"idx1",index);
 const auto riffSize=static_cast<std::uint32_t>(out.size()-8U);
 for(unsigned i=0;i<4;++i)out[4+i]=static_cast<std::uint8_t>(riffSize>>(8U*i));
 return out;
}
void test_recover(){
 const auto avi=avi_fixture();
 const auto mode1=parse_mode1_avi(avi);
 const auto parsed=parse_vorbis_headers(Bytes(mode1.profile_bundle.begin(),mode1.profile_bundle.end()),false);
 check(parsed.header_page_count==2,"two header pages recovered from unindexed JUNK");
 check(mode1.tag==0x674f&&mode1.sample_rate==44100&&mode1.channels==2,"strf codec metadata preserved");
 check(mode1.average_bytes_per_second==16000,"codec average-byte-rate preserved from strf");
 const Bytes expected_audio=page({Bytes{0,1,2,3}},0x04,2,0x44332211U,4);
 check(mode1.audio_pages==expected_audio,"indexed audio page bytes retained exactly");
 const auto wave=build_mode2_wave(mode1);validate_mode2_wave(wave);
}
void test_bad_index(){
 bool rejected=false;try{(void)parse_mode1_avi(avi_fixture(true));}catch(const FormatError&){rejected=true;}
 check(rejected,"idx1 offset mismatch rejected");
}
void test_invalid_stream_index(){
 bool rejected=false;try{(void)parse_mode1_avi(avi_fixture(),-2);}catch(const FormatError&){rejected=true;}
 check(rejected,"negative non-sentinel stream index rejected");
}
}
int main(){
 try{test_recover();test_bad_index();test_invalid_stream_index();std::cout<<"Repair AVI tests passed\n";return EXIT_SUCCESS;}
 catch(const std::exception&e){std::cerr<<"Repair AVI tests failed: "<<e.what()<<'\n';return EXIT_FAILURE;}
}
