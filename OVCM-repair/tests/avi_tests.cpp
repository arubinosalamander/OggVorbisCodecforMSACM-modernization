#include "mode1_repair.hpp"
#include "repair_io.hpp"

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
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
Bytes avi_fixture(bool corrupt_index=false,bool bad_header_crc=false,bool mixed_header_audio=false,bool open_dml=false,bool nested_rec=false,bool second_audio_stream=false,bool duplicate_header_carrier=false,bool indexed_headers=false,bool idx1_from_first_chunk=false,bool corrupt_second_index=false,bool duplicate_idx1=false,bool empty_idx1=false,bool trailing_chunk=false,bool indexed_rec_list=false,bool rec_flag_missing=false,bool rec_type_mismatch=false,bool rec_size_mismatch=false,bool audio_marked_list=false,bool trailing_unknown=false){
 Bytes p0=page({packet(1)},0x02,0);
 if(bad_header_crc)p0[22]^=0x01;
 const Bytes p1=mixed_header_audio
     ? page({packet(3),packet(5),Bytes{0,1,2}},0,1)
     : page({packet(3),packet(5)},0,1);
 const Bytes audio=page({Bytes{0,1,2,3}},0x04,2,0x44332211U,4);
 Bytes fmt;u16(fmt,0x674f);u16(fmt,2);u32(fmt,44100);u32(fmt,16000);u16(fmt,1);u16(fmt,16);u16(fmt,8);u32(fmt,0x20020201);u32(fmt,0x20011231);
 Bytes strh(56,0);strh[0]='a';strh[1]='u';strh[2]='d';strh[3]='s';
 // Classic AVI stream byte clock is deliberately unrelated to codec average bytes/sec.
 strh[20]=1;strh[24]=100;strh[28]=0;strh[32]=100;
 Bytes strlPayload;four(strlPayload,"strl");chunk(strlPayload,"strh",strh);chunk(strlPayload,"strf",fmt);
 Bytes hdrlPayload;four(hdrlPayload,"hdrl");
 if(open_dml)chunk(hdrlPayload,"indx",Bytes{0,0,0,0});
 chunk(hdrlPayload,"LIST",strlPayload);
 if(second_audio_stream){Bytes strl2;four(strl2,"strl");Bytes strh2(56,0);strh2[0]='a';strh2[1]='u';strh2[2]='d';strh2[3]='s';strh2[20]=1;strh2[24]=100;strh2[32]=100;chunk(strl2,"strh",strh2);chunk(strl2,"strf",fmt);chunk(hdrlPayload,"LIST",strl2);}
 Bytes out;four(out,"RIFF");u32(out,0);four(out,"AVI ");chunk(out,"LIST",hdrlPayload);
 Bytes moviPayload;four(moviPayload,"movi");
 // The two header pages are coalesced in one unindexed JUNK chunk.
 Bytes headerBundle=p0;headerBundle.insert(headerBundle.end(),p1.begin(),p1.end());
 // Rebuild movi contents in exact order: stream-specific header carriers,
 // unrelated JUNK, then indexed audio pages.
 moviPayload.resize(4);
 if(!indexed_headers)chunk(moviPayload,"JUNK",headerBundle);
 if(duplicate_header_carrier)chunk(moviPayload,"JUNK",headerBundle);
 if(second_audio_stream){
     const Bytes p0_second=page({packet(1)},0x02,0,0x88776655U);
     const Bytes p1_second=page({packet(3),packet(5)},0,1,0x88776655U);
     Bytes second_headers=p0_second;
     second_headers.insert(second_headers.end(),p1_second.begin(),p1_second.end());
     chunk(moviPayload,"JUNK",second_headers);
 }
 Bytes indexed_audio;
 if(indexed_headers){
     indexed_audio=headerBundle;
     indexed_audio.insert(indexed_audio.end(),audio.begin(),audio.end());
 }else indexed_audio=audio;
 const auto moviChunkStart=out.size();
 const auto moviTypePos=moviChunkStart+8U;
 std::size_t audioChunkStart=0;
 std::size_t recChunkStart=0;
 std::uint32_t recPayloadSize=0;
 if(nested_rec&&indexed_rec_list){
     Bytes rec;four(rec,"rec ");chunk(rec,"JUNK",Bytes{0x55,0x66,0x77});
     recChunkStart=moviTypePos+moviPayload.size();
     audioChunkStart=recChunkStart+8U+rec.size();
     chunk(rec,"00wb",indexed_audio);
     recPayloadSize=static_cast<std::uint32_t>(rec.size());
     chunk(moviPayload,"LIST",rec);
 }else{
     if(nested_rec){Bytes rec;four(rec,"rec ");chunk(rec,"JUNK",Bytes{0x55,0x66,0x77});chunk(moviPayload,"LIST",rec);}
     else chunk(moviPayload,"JUNK",Bytes{0x55,0x66,0x77});
     audioChunkStart=moviTypePos+moviPayload.size();
     chunk(moviPayload,"00wb",indexed_audio);
 }
 if(second_audio_stream){
     const Bytes second_audio=page({Bytes{9,8,7,6}},0x04,2,0x88776655U,4);
     chunk(moviPayload,"01wb",second_audio);
 }
 chunk(out,"LIST",moviPayload);
 Bytes index;
 const auto indexBase=moviTypePos+(idx1_from_first_chunk?4U:0U);
 if(indexed_rec_list){
     four(index,rec_type_mismatch?"xxxx":"rec ");u32(index,rec_flag_missing?0U:0x01U);
     u32(index,static_cast<std::uint32_t>(recChunkStart-indexBase));u32(index,recPayloadSize+(rec_size_mismatch?1U:0U));
 }
 four(index,"00wb");u32(index,audio_marked_list?0x11U:0x10U);
 std::uint32_t offset=static_cast<std::uint32_t>(audioChunkStart-indexBase);
 if(corrupt_index)offset+=4;
 u32(index,offset);u32(index,static_cast<std::uint32_t>(indexed_audio.size()));
 if(second_audio_stream){four(index,"01wb");u32(index,0x10);const auto second_offset=static_cast<std::uint32_t>(audioChunkStart+8U+indexed_audio.size()+(indexed_audio.size()&1U)-indexBase)+(corrupt_second_index?4U:0U);u32(index,second_offset);const Bytes second_audio=page({Bytes{9,8,7,6}},0x04,2,0x88776655U,4);u32(index,static_cast<std::uint32_t>(second_audio.size()));}
 if(empty_idx1)chunk(out,"idx1",Bytes{});else chunk(out,"idx1",index);
 if(duplicate_idx1)chunk(out,"idx1",index);
 if(trailing_chunk){
  chunk(out,"JUNK",Bytes{0x12,0x34});
  Bytes info;four(info,"INFO");chunk(info,"ISFT",Bytes{'R','e','p','a','i','r'});chunk(out,"LIST",info);
 }
 if(trailing_unknown)chunk(out,"XTRA",Bytes{0x56,0x78});
 const auto riffSize=static_cast<std::uint32_t>(out.size()-8U);
 for(unsigned i=0;i<4;++i)out[4+i]=static_cast<std::uint8_t>(riffSize>>(8U*i));
 return out;
}
Bytes read_fixture(const std::filesystem::path& path) {
 std::ifstream file(path, std::ios::binary);
 if (!file) throw std::runtime_error("cannot open repository AVI fixture");
 Bytes bytes(std::istreambuf_iterator<char>(file), {});
 file.close();
 return bytes;
}
void test_real_canonical_674f_avi() {
 const auto root = std::filesystem::path(OVCM_REPAIR_REPO_ROOT);
 const Bytes bytes = read_fixture(root / "test-data" / "avi" / "ovcm-674f.avi");
 const auto repaired = parse_mode1_avi(bytes);
 check(repaired.tag == 0x674fU, "canonical AVI retains Mode 1 tag family");
 check(repaired.sample_rate != 0U && (repaired.channels == 1U || repaired.channels == 2U),
       "canonical AVI format metadata recovered");
 const auto profile = parse_vorbis_headers(repaired.profile_bundle, false);
 check(profile.header_page_count == 2U && profile.bundle == repaired.profile_bundle,
       "canonical AVI recovers both unindexed header pages exactly");
 Bytes complete = repaired.profile_bundle;
 complete.insert(complete.end(), repaired.audio_pages.begin(), repaired.audio_pages.end());
 const auto stream = parse_vorbis_headers(complete, true, 1024U * 1024U, true);
 check(stream.has_terminal_granule && stream.audio_offset == repaired.profile_bundle.size(),
       "canonical AVI indexed audio pages continue the recovered header stream");
 const Bytes reference_bytes = read_fixture(root / "test-data" / "wav" / "ovcm-674f.wav");
 const auto reference = parse_mode1_wave(reference_bytes);
 check(reference.sample_rate == repaired.sample_rate &&
       reference.channels == repaired.channels &&
       reference.profile_bundle == repaired.profile_bundle,
       "canonical AVI and WAVE share the exact Vorbis header bundle");
 check(reference.audio_pages.size() > repaired.audio_pages.size() &&
       std::equal(repaired.audio_pages.begin(), repaired.audio_pages.end(),
                  reference.audio_pages.begin()),
       "canonical AVI audio pages are an exact prefix of the matching WAVE stream");
 const auto omitted_offset = repaired.audio_pages.size();
 const auto omitted_size = reference.audio_pages.size() - omitted_offset;
 check(omitted_size >= 27U &&
       std::equal(reference.audio_pages.begin() + static_cast<std::ptrdiff_t>(omitted_offset),
                  reference.audio_pages.end(),
                  reference.audio_pages.begin() + static_cast<std::ptrdiff_t>(omitted_offset)),
       "canonical WAVE terminal page range is present");
 const auto* omitted_page = reference.audio_pages.data() + omitted_offset;
 const auto omitted_segments = static_cast<std::size_t>(omitted_page[26U]);
 std::size_t omitted_body = 0U;
 check(omitted_offset + 27U + omitted_segments <= reference.audio_pages.size(),
       "canonical WAVE terminal page lacing table is complete");
 for (std::size_t i = 0; i < omitted_segments; ++i)
  omitted_body += omitted_page[27U + i];
 const auto omitted_page_size = 27U + omitted_segments + omitted_body;
 const std::uint32_t omitted_serial =
     static_cast<std::uint32_t>(omitted_page[14U]) |
     (static_cast<std::uint32_t>(omitted_page[15U]) << 8U) |
     (static_cast<std::uint32_t>(omitted_page[16U]) << 16U) |
     (static_cast<std::uint32_t>(omitted_page[17U]) << 24U);
 check(std::memcmp(omitted_page, "OggS", 4U) == 0 &&
       (omitted_page[5U] & 0x04U) != 0U &&
       omitted_serial == stream.serial &&
       omitted_page_size == omitted_size,
       "canonical AVI omits only the matching WAVE terminal EOS page");
 const Bytes mode2 = build_mode2_wave(repaired);
 validate_mode2_wave(mode2);
 check(mode2.size() > repaired.audio_pages.size(),
       "canonical AVI recovery builds a structurally valid Mode 2 WAVE");
}
void test_real_mode1_plus_wave_padding_stream() {
 const auto root = std::filesystem::path(OVCM_REPAIR_REPO_ROOT);
 const Bytes source = read_fixture(root / "test-data" / "wav" / "ovcm-676f.wav");
 const auto riff = RiffDocument::parse(source, "WAVE");
 const auto no_parent = static_cast<std::size_t>(-1);
 std::size_t data_index = no_parent;
 for (std::size_t i = 0; i < riff.chunks.size(); ++i) {
     if (riff.chunks[i].parent == no_parent && riff.chunks[i].id_string() == "data") {
         check(data_index == no_parent, "real Mode 1+ WAVE has one data chunk");
         data_index = i;
     }
 }
 check(data_index != no_parent, "real Mode 1+ WAVE data chunk exists");
 const auto& data = riff.chunks[data_index];
 const auto begin = static_cast<std::size_t>(data.payload_offset);
 const auto end = static_cast<std::size_t>(data.payload_offset + data.payload_size);
 const Bytes ogg(source.begin() + static_cast<std::ptrdiff_t>(begin),
                 source.begin() + static_cast<std::ptrdiff_t>(end));
 const auto parsed = parse_vorbis_headers(ogg, true);
 check(parsed.sample_rate != 0U && parsed.channels != 0U &&
       parsed.has_terminal_granule && parsed.terminal_granule != 0U,
       "real Mode 1+ primary stream reaches its terminal granule");
 check(parsed.audio_pages.size() < ogg.size(),
       "Mode 1+ auxiliary padding pages are excluded from primary audio output");

 std::size_t pos = 0;
 std::size_t primary_pages = 0;
 while (pos < parsed.audio_pages.size()) {
     const auto& pages = parsed.audio_pages;
     check(pages.size() - pos >= 27U &&
           pages[pos] == 'O' && pages[pos + 1U] == 'g' &&
           pages[pos + 2U] == 'g' && pages[pos + 3U] == 'S',
           "Mode 1+ extracted audio contains complete Ogg pages");
     const std::uint32_t serial =
         static_cast<std::uint32_t>(pages[pos + 14U]) |
         (static_cast<std::uint32_t>(pages[pos + 15U]) << 8U) |
         (static_cast<std::uint32_t>(pages[pos + 16U]) << 16U) |
         (static_cast<std::uint32_t>(pages[pos + 17U]) << 24U);
     check(serial == parsed.serial && serial != 0xffffffffU,
           "Mode 1+ extracted audio contains only the primary logical stream");
     const std::size_t segments = pages[pos + 26U];
     check(pages.size() - pos >= 27U + segments,
           "Mode 1+ extracted audio lacing table is bounded");
     std::size_t body = 0;
     for (std::size_t i = 0; i < segments; ++i) body += pages[pos + 27U + i];
     const std::size_t page_size = 27U + segments + body;
     check(page_size <= pages.size() - pos,
           "Mode 1+ extracted audio page body is bounded");
     pos += page_size;
     ++primary_pages;
 }
 check(primary_pages > 0U, "Mode 1+ primary audio pages are retained");
 const auto repaired = parse_mode1_wave(source);
 check(repaired.tag == 0x676fU && repaired.audio_pages == parsed.audio_pages,
       "Mode 1+ WAVE repair isolates the primary audio pages");
 check(repaired.data_pages == parsed.data_pages && repaired.data_pages.size() > repaired.audio_pages.size(),
       "Mode 1+ WAVE repair preserves auxiliary padding pages in original data order");
 const auto mode2 = build_mode2_wave(repaired);
 validate_mode2_wave(mode2);
 const auto mode2_riff = RiffDocument::parse(mode2, "WAVE");
 bool normalized_fact = false;
 bool preserved_data_pages = false;
 for (const auto index : mode2_riff.children_of(no_parent)) {
     const auto& chunk = mode2_riff.chunks[index];
     const auto offset = static_cast<std::size_t>(chunk.payload_offset);
     if (chunk.id_string() == "fact") {
         const std::uint32_t fact_count =
             static_cast<std::uint32_t>(mode2[offset]) |
             (static_cast<std::uint32_t>(mode2[offset + 1U]) << 8U) |
             (static_cast<std::uint32_t>(mode2[offset + 2U]) << 16U) |
             (static_cast<std::uint32_t>(mode2[offset + 3U]) << 24U);
         normalized_fact = fact_count == parsed.terminal_granule;
     } else if (chunk.id_string() == "data") {
         const auto end = offset + static_cast<std::size_t>(chunk.payload_size);
         preserved_data_pages = Bytes(mode2.begin() + static_cast<std::ptrdiff_t>(offset),
                                       mode2.begin() + static_cast<std::ptrdiff_t>(end)) == parsed.data_pages;
     }
 }
 check(normalized_fact,
       "Mode 1+ Mode 2 output normalizes fact to the primary EOS granule");
 check(preserved_data_pages,
       "Mode 1+ Mode 2 output preserves all post-header Ogg pages byte-for-byte and in order");
}
void test_real_canonical_avi_file_repair() {
 const auto root = std::filesystem::path(OVCM_REPAIR_REPO_ROOT);
 const Bytes source = read_fixture(root / "test-data" / "avi" / "ovcm-674f.avi");
 const auto unique = std::to_string(
     std::chrono::steady_clock::now().time_since_epoch().count());
 const auto dir = std::filesystem::temp_directory_path() / ("ovcm-avi-repair-" + unique);
 std::filesystem::create_directories(dir);
 const auto input = dir / "source.avi";
 const auto output = dir / "repaired.wav";
 const auto sidecar = dir / "profile.vorbis";
 {
     std::ofstream file(input, std::ios::binary);
     file.write(reinterpret_cast<const char*>(source.data()),
                static_cast<std::streamsize>(source.size()));
     check(static_cast<bool>(file), "write canonical AVI repair input");
 }
 repair_mode1_avi_file(input, output, -1, sidecar);
 const Bytes output_bytes = read_fixture(output);
 validate_mode2_wave(output_bytes);
 const Bytes sidecar_bytes = read_fixture(sidecar);
 const auto recovered = parse_mode1_avi(source);
 check(sidecar_bytes == recovered.profile_bundle,
       "real AVI file repair exports exact canonical profile sidecar");
 check(read_fixture(input) == source,
       "real AVI file repair leaves source bytes unchanged");
 std::filesystem::remove_all(dir);
}
void test_unsupported_avi_sample_rate_rejected() {
 Bytes avi = avi_fixture();
 const char strf_id[] = {'s','t','r','f'};
 const auto it = std::search(avi.begin(), avi.end(), strf_id, strf_id + 4);
 check(it != avi.end(), "synthetic AVI has strf chunk");
 const auto payload = static_cast<std::size_t>(std::distance(avi.begin(), it)) + 8U;
 const std::uint32_t unsupported = 32000U;
 for (unsigned i = 0; i < 4; ++i)
     avi[payload + 4U + i] = static_cast<std::uint8_t>(unsupported >> (8U * i));
 bool rejected = false;
 try { (void)parse_mode1_avi(avi); }
 catch (const FormatError&) { rejected = true; }
 check(rejected, "AVI Mode 1 rejects sample rates outside the shared supported set");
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
void test_alternate_classic_idx1_offset_base(){
 // Exercise the alternate base against every idx1 entry, not just the
 // selected stream. The second audio stream has its own indexed chunk.
 const auto avi=avi_fixture(false,false,false,false,false,true,false,false,true);
 const auto recovered=parse_mode1_avi(avi,0);
 const Bytes expected_audio=page({Bytes{0,1,2,3}},0x04,2,0x44332211U,4);
 check(recovered.audio_pages==expected_audio,
       "alternate idx1 base validates all entries and recovers the selected stream");
}
void test_bad_index(){
 bool rejected=false;try{(void)parse_mode1_avi(avi_fixture(true));}catch(const FormatError&){rejected=true;}
 check(rejected,"idx1 offset mismatch rejected");
}
void test_empty_idx1_rejected(){
 const auto avi=avi_fixture(false,false,false,false,false,false,false,false,false,false,false,true,false);
 bool rejected=false;try{(void)parse_mode1_avi(avi);}catch(const FormatError&){rejected=true;}
 check(rejected,"empty classic idx1 is rejected");
}
void test_duplicate_idx1_rejected(){
 const auto avi=avi_fixture(false,false,false,false,false,false,false,false,false,false,true);
 bool rejected=false;try{(void)parse_mode1_avi(avi);}catch(const FormatError&){rejected=true;}
 check(rejected,"duplicate classic idx1 chunks are rejected");
}
void test_ancillary_chunks_after_idx1_accepted(){
 const auto avi=avi_fixture(false,false,false,false,false,false,false,false,false,false,false,false,true);
 const auto recovered=parse_mode1_avi(avi);
 const Bytes expected_audio=page({Bytes{0,1,2,3}},0x04,2,0x44332211U,4);
 check(recovered.audio_pages==expected_audio,
       "trailing JUNK and LIST INFO metadata do not invalidate classic idx1 recovery");
}
void test_unknown_chunk_after_idx1_rejected(){
 const auto avi=avi_fixture(false,false,false,false,false,false,false,false,false,false,false,false,false,false,false,false,false,false,true);
 bool rejected=false;try{(void)parse_mode1_avi(avi);}catch(const FormatError&){rejected=true;}
 check(rejected,"unknown structural chunk after classic idx1 is rejected");
}
void test_bad_unselected_stream_index_rejected(){
 // The selected stream is valid, but the other stream's idx1 entry is corrupt.
 // The parser must validate the complete index rather than silently ignore it.
 const auto avi=avi_fixture(false,false,false,false,false,true,false,false,true,true);
 bool rejected=false;
 try{(void)parse_mode1_avi(avi,0);}catch(const FormatError&){rejected=true;}
 check(rejected,"corrupt idx1 entry for an unselected audio stream is rejected");
}
void test_invalid_stream_index(){
 bool rejected=false;try{(void)parse_mode1_avi(avi_fixture(),-2);}catch(const FormatError&){rejected=true;}
 check(rejected,"negative non-sentinel stream index rejected");
}
void test_nested_rec_list(){
 const auto parsed=parse_mode1_avi(avi_fixture(false,false,false,false,true));
 check(parsed.audio_pages==page({Bytes{0,1,2,3}},0x04,2,0x44332211U,4),
       "indexed audio page recovered when unrelated chunks are nested in LIST rec");
}
void test_idx1_rec_list_entry(){
 const auto avi=avi_fixture(false,false,false,false,true,false,false,false,false,false,false,false,false,true);
 const auto parsed=parse_mode1_avi(avi);
 check(parsed.audio_pages==page({Bytes{0,1,2,3}},0x04,2,0x44332211U,4),
       "AVIIF_LIST rec entry and nested audio chunk are both validated");
}
void test_idx1_rec_list_alternate_base(){
 const auto avi=avi_fixture(false,false,false,false,true,false,false,false,true,false,false,false,false,true);
 const auto parsed=parse_mode1_avi(avi);
 check(parsed.audio_pages==page({Bytes{0,1,2,3}},0x04,2,0x44332211U,4),
       "AVIIF_LIST rec and nested audio entries validate under alternate classic offset base");
}
void test_idx1_list_flag_missing_rejected(){
 const auto avi=avi_fixture(false,false,false,false,true,false,false,false,false,false,false,false,false,true,true);
 bool rejected=false;try{(void)parse_mode1_avi(avi);}catch(const FormatError&){rejected=true;}
 check(rejected,"LIST rec entry without AVIIF_LIST is rejected");
}
void test_idx1_list_type_mismatch_rejected(){
 const auto avi=avi_fixture(false,false,false,false,true,false,false,false,false,false,false,false,false,true,false,true);
 bool rejected=false;try{(void)parse_mode1_avi(avi);}catch(const FormatError&){rejected=true;}
 check(rejected,"AVIIF_LIST entry with mismatched list type is rejected");
}
void test_idx1_list_size_mismatch_rejected(){
 const auto avi=avi_fixture(false,false,false,false,true,false,false,false,false,false,false,false,false,true,false,false,true);
 bool rejected=false;try{(void)parse_mode1_avi(avi);}catch(const FormatError&){rejected=true;}
 check(rejected,"AVIIF_LIST entry with mismatched payload size is rejected");
}
void test_idx1_audio_marked_list_rejected(){
 const auto avi=avi_fixture(false,false,false,false,true,false,false,false,false,false,false,false,false,true,false,false,false,true);
 bool rejected=false;try{(void)parse_mode1_avi(avi);}catch(const FormatError&){rejected=true;}
 check(rejected,"ordinary audio chunk incorrectly marked AVIIF_LIST is rejected");
}
void test_open_dml_rejected(){
 bool rejected=false;try{(void)parse_mode1_avi(avi_fixture(false,false,false,true));}catch(const FormatError&){rejected=true;}
 check(rejected,"OpenDML indx marker rejected");
}
void test_bad_header_crc(){
 bool rejected=false;try{(void)parse_mode1_avi(avi_fixture(false,true));}catch(const FormatError&){rejected=true;}
 check(rejected,"bad CRC in JUNK header carrier rejected");
}
void test_header_audio_same_page_rejected(){
 bool rejected=false;try{(void)parse_mode1_avi(avi_fixture(false,false,true));}catch(const FormatError&){rejected=true;}
 check(rejected,"header and audio packets sharing one Ogg page rejected");
}
void test_multiple_audio_stream_selection(){
 const auto avi=avi_fixture(false,false,false,false,false,true);
 bool automatic_rejected=false;try{(void)parse_mode1_avi(avi);}catch(const FormatError&){automatic_rejected=true;}
 check(automatic_rejected,"multiple audio streams require explicit selection");
 const auto first=parse_mode1_avi(avi,0);
 const auto second=parse_mode1_avi(avi,1);
 const Bytes expected_first=page({Bytes{0,1,2,3}},0x04,2,0x44332211U,4);
 const Bytes expected_second=page({Bytes{9,8,7,6}},0x04,2,0x88776655U,4);
 const auto first_profile=parse_vorbis_headers(first.profile_bundle,false);
 const auto second_profile=parse_vorbis_headers(second.profile_bundle,false);
 check(first.audio_pages==expected_first&&second.audio_pages==expected_second&&
       first_profile.serial==0x44332211U&&second_profile.serial==0x88776655U,
       "explicit selection resolves the matching Ogg serial and JUNK header carrier");
}
void test_headers_already_indexed(){
 const auto avi=avi_fixture(false,false,false,false,false,false,false,true);
 const auto recovered=parse_mode1_avi(avi);
 const Bytes expected_audio=page({Bytes{0,1,2,3}},0x04,2,0x44332211U,4);
 const auto profile=parse_vorbis_headers(recovered.profile_bundle,false);
 check(profile.header_page_count==2&&recovered.audio_pages==expected_audio,
       "already-indexed BOS/header pages are separated from audio without JUNK recovery");
}
void test_duplicate_selected_header_carrier_rejected(){
 bool rejected=false;
 try{(void)parse_mode1_avi(avi_fixture(false,false,false,false,false,false,true));}
 catch(const FormatError&){rejected=true;}
 check(rejected,"duplicate JUNK header carriers for the selected Ogg serial are rejected");
}
void run_test(const char* name, void (*test)()) {
 try { test(); }
 catch (const std::exception& error) {
     throw std::runtime_error(std::string(name) + ": " + error.what());
 }
}
}
int main(){
 try{
  run_test("synthetic recovery",test_recover);
  run_test("bad index",test_bad_index);
  run_test("empty idx1",test_empty_idx1_rejected);
  run_test("duplicate idx1",test_duplicate_idx1_rejected);
  run_test("ancillary chunks after idx1",test_ancillary_chunks_after_idx1_accepted);
  run_test("unknown chunk after idx1",test_unknown_chunk_after_idx1_rejected);
  run_test("bad unselected stream index",test_bad_unselected_stream_index_rejected);
  run_test("alternate classic idx1 offset base",test_alternate_classic_idx1_offset_base);
  run_test("invalid stream index",test_invalid_stream_index);
  run_test("nested rec list",test_nested_rec_list);
  run_test("idx1 rec list entry",test_idx1_rec_list_entry);
  run_test("idx1 rec list alternate base",test_idx1_rec_list_alternate_base);
  run_test("idx1 rec list flag missing",test_idx1_list_flag_missing_rejected);
  run_test("idx1 rec list type mismatch",test_idx1_list_type_mismatch_rejected);
  run_test("idx1 rec list size mismatch",test_idx1_list_size_mismatch_rejected);
  run_test("idx1 audio incorrectly marked list",test_idx1_audio_marked_list_rejected);
  run_test("OpenDML rejection",test_open_dml_rejected);
  run_test("bad header CRC",test_bad_header_crc);
  run_test("header/audio same page",test_header_audio_same_page_rejected);
  run_test("multiple audio stream selection",test_multiple_audio_stream_selection);
  run_test("duplicate header carrier",test_duplicate_selected_header_carrier_rejected);
  run_test("indexed headers",test_headers_already_indexed);
  run_test("unsupported sample rate",test_unsupported_avi_sample_rate_rejected);
  run_test("real canonical AVI/WAVE comparison",test_real_canonical_674f_avi);
  run_test("real Mode 1+ WAVE padding stream",test_real_mode1_plus_wave_padding_stream);
  run_test("real canonical AVI file repair",test_real_canonical_avi_file_repair);
  std::cout<<"Repair AVI tests passed\n";return EXIT_SUCCESS;
 }
 catch(const std::exception&e){std::cerr<<"Repair AVI tests failed: "<<e.what()<<'\n';return EXIT_FAILURE;}
}
