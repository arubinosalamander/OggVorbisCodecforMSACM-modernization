#include "wave_format.h"
#include <algorithm>
#include <cstdio>
#include <cmath>
#include <fstream>
#include <iterator>
#include <string>
#include <climits>
using namespace vorbis_mf;

namespace {
uint16_t avi_u16(const Bytes& b,size_t p) {
 require(p+2<=b.size(),"truncated AVI WORD");
 return uint16_t(b[p])|uint16_t(b[p+1])<<8;
}
uint32_t avi_u32(const Bytes& b,size_t p) {
 require(p+4<=b.size(),"truncated AVI DWORD");
 return uint32_t(b[p])|(uint32_t(b[p+1])<<8)|(uint32_t(b[p+2])<<16)|(uint32_t(b[p+3])<<24);
}
std::string avi_fourcc(const Bytes& b,size_t p) {
 require(p+4<=b.size(),"truncated AVI FOURCC");
 return std::string(reinterpret_cast<const char*>(b.data()+p),4);
}
struct AviChunk { size_t offset=0,size=0; };
void collect_movi_audio(const Bytes& b,size_t begin,size_t end,
                        const std::string& audio_id,std::vector<AviChunk>& out) {
 for(size_t p=begin;p+8<=end;) {
  const std::string name=avi_fourcc(b,p);
  const size_t size=avi_u32(b,p+4),data=p+8,next=data+size+(size&1);
  require(next<=end,"AVI chunk exceeds LIST boundary");
  if(name=="LIST" && size>=4 && avi_fourcc(b,data)=="rec ")
   collect_movi_audio(b,data+4,data+size,audio_id,out);
  else if(name==audio_id) out.push_back({data,size});
  p=next;
 }
}
void avi_fixture_test(uint16_t expected_tag, const char* path) {
 std::ifstream file(path,std::ios::binary);
 if(!file) throw std::runtime_error(std::string("cannot open ")+path);
 Bytes b((std::istreambuf_iterator<char>(file)),std::istreambuf_iterator<char>());
 require(b.size()>=12 && avi_fourcc(b,0)=="RIFF" && avi_fourcc(b,8)=="AVI ",
         "invalid AVI fixture");
 size_t hdrl=0,movi=0;
 const size_t riff_end=8+avi_u32(b,4);
 require(riff_end<=b.size() && riff_end>=12,"invalid AVI RIFF size");
 for(size_t p=12;p+8<=riff_end;) {
  const auto name=avi_fourcc(b,p); const size_t size=avi_u32(b,p+4),next=p+8+size+(size&1);
  require(next<=riff_end,"top-level AVI chunk truncated");
  if(name=="LIST" && avi_fourcc(b,p+8)=="hdrl") hdrl=p;
  if(name=="LIST" && avi_fourcc(b,p+8)=="movi") movi=p;
  p=next;
 }
 require(hdrl && movi,"AVI hdrl/movi LIST missing");
 const size_t hdrl_end=hdrl+8+avi_u32(b,hdrl+4);
 unsigned stream_index=0,audio_index=UINT_MAX;
 uint16_t tag=0,channels=0,bits=0,cb_size=0;
 uint32_t rate=0,avg=0; Bytes extra;
 for(size_t p=hdrl+12;p+12<=hdrl_end;) {
  const auto name=avi_fourcc(b,p); const size_t size=avi_u32(b,p+4),data=p+8,next=data+size+(size&1);
  require(next<=hdrl_end,"AVI stream list truncated");
  if(name=="LIST" && size>=4 && avi_fourcc(b,data)=="strl") {
   size_t strh=0,strf=0;
   for(size_t q=data+4;q+8<=data+size;) {
    const auto sub=avi_fourcc(b,q); const size_t n=avi_u32(b,q+4),subnext=q+8+n+(n&1);
    require(subnext<=data+size,"AVI strl chunk truncated");
    if(sub=="strh") strh=q;
    if(sub=="strf") strf=q;
    q=subnext;
   }
   if(strh && strf && avi_fourcc(b,strh+8)=="auds") {
    audio_index=stream_index;
    require(avi_u32(b,strf+4)>=18,"short WAVEFORMATEX in AVI");
    tag=avi_u16(b,strf+8); channels=avi_u16(b,strf+10);
    rate=avi_u32(b,strf+12); avg=avi_u32(b,strf+16);
    bits=avi_u16(b,strf+22); cb_size=avi_u16(b,strf+24);
    require(size_t(18)+cb_size<=avi_u32(b,strf+4),"AVI WAVEFORMATEX extra truncated");
    extra.assign(b.begin()+static_cast<std::ptrdiff_t>(strf+26),
                 b.begin()+static_cast<std::ptrdiff_t>(strf+26+cb_size));
   }
   ++stream_index;
  }
  p=next;
 }
 require(audio_index!=UINT_MAX,"AVI audio stream not found");
 char digits[3]={char('0'+(audio_index/10)%10),char('0'+audio_index%10),0};
 const std::string audio_id=std::string(digits)+"wb";
 std::vector<AviChunk> audio;
 const size_t movi_end=movi+8+avi_u32(b,movi+4);
 require(movi_end<=riff_end,"AVI movi LIST exceeds RIFF boundary");
 collect_movi_audio(b,movi+12,movi_end,audio_id,audio);
 require(!audio.empty(),"AVI audio chunks not found");
 const Mode* mode=find_mode(tag); require(mode!=nullptr,"unknown OVCM AVI tag");
 // Identify the first primary Vorbis page, not merely the first physical
 // Ogg page: Mode 1+ may place its auxiliary serial -1 BOS page first.
 // The 674f corpus AVI omits the primary BOS/header pages and begins at
 // primary sequence 2; that headerless Mode 1 path must be rejected.
 if(mode->number==1) {
  bool primary_page_found=false;
  bool primary_bos=false;
  for(const auto& chunk:audio) {
   for(size_t pos=0;pos+27<=chunk.size;) {
    const size_t page_offset=chunk.offset+pos;
    require(std::memcmp(b.data()+page_offset,"OggS",4)==0,
            "Mode 1 AVI contains an invalid Ogg page");
    const size_t segments=b[page_offset+26];
    require(pos+27+segments<=chunk.size,
            "Mode 1 AVI Ogg lacing table is truncated");
    size_t body=0;
    for(size_t i=0;i<segments;++i) body+=b[page_offset+27+i];
    const size_t page_size=27+segments+body;
    require(pos+page_size<=chunk.size,"Mode 1 AVI Ogg page is truncated");
    if(avi_u32(b,page_offset+14)!=0xffffffffU) {
     primary_page_found=true;
     primary_bos=(b[page_offset+5]&0x02U)!=0;
     break;
    }
    pos+=page_size;
   }
   if(primary_page_found) break;
  }
  require(primary_page_found,"Mode 1 AVI has no primary Vorbis page");
  if(!primary_bos) {
   require(tag==0x674f,"Mode 1+ AVI fixture unexpectedly lacks primary BOS headers");
   Decoder invalid_mode1(rate,channels,{});
   bool rejected=false;
   try {
    for(const auto& chunk:audio)
     (void)invalid_mode1.push(b.data()+chunk.offset,chunk.size);
   } catch(const std::exception&) { rejected=true; }
   require(rejected,"Mode 1 accepted AVI input without its original BOS headers");
   std::printf("AVI fixture 674f: rejected missing in-band BOS headers per legacy contract\n");
   return;
  }
 }
 const bool mode2_extra = tag==0x6750 || tag==0x6770;
 const bool extra_valid = mode2_extra
     ? cb_size>8 && extra.size()>=12 && std::equal(extra.begin()+8,extra.begin()+12,"OggS")
     : cb_size==8;
 require(tag==expected_tag && channels==2 && rate==44100 && avg>0 &&
         bits==16 && extra_valid,"unexpected OVCM AVI WAVEFORMATEX");
 Bytes headers=decoder_headers(*mode,rate,channels,avg,extra.data(),extra.size());
 Decoder decoder(rate,channels,headers);
 decoder.reset_for_seek(false);
 const size_t unit=size_t(channels)*2;
 Bytes pcm; ogg_int64_t previous_end=-1; ogg_int64_t first_sample=-1;
 auto feed=[&](size_t begin,size_t end,Bytes& output,ogg_int64_t& end_sample) {
  for(size_t i=begin;i<end;++i) {
   const auto& ch=audio[i];
   Bytes x=decoder.push(b.data()+ch.offset,ch.size);
   if(!x.empty()) {
    const ogg_int64_t start=decoder.last_pcm_start_sample();
    require(start>=0 && x.size()%unit==0,"AVI decoder returned invalid PCM block");
    if(first_sample<0) first_sample=start;
    if(end_sample>=0) require(start==end_sample,"AVI PCM sample positions are discontinuous");
    end_sample=start+static_cast<ogg_int64_t>(x.size()/unit);
    append(output,x.data(),x.size());
   }
  }
 };
 feed(0,audio.size(),pcm,previous_end);
 decoder.finish();
 require(!pcm.empty() && first_sample==0,"AVI initial playback did not start at sample zero");
 // Looping to time zero must replay the same PCM, including the duplicated
 // header pages and the padding-only AVI audio chunks.
 decoder.reset_for_seek(false);
 Bytes loop_pcm; ogg_int64_t loop_end=-1; first_sample=-1;
 feed(0,audio.size(),loop_pcm,loop_end);
 decoder.finish();
 require(loop_pcm==pcm,"AVI loop-to-zero changed decoded PCM");
 // A nonzero seek begins at an arbitrary AVI audio chunk. The first complete
 // page is synthesis preroll; subsequent pages must decode with continuous
 // absolute granule positions.
 decoder.reset_for_seek(true);
 Bytes seek_pcm; ogg_int64_t seek_end=-1; first_sample=-1;
 feed(audio.size()/2,audio.size(),seek_pcm,seek_end);
 decoder.finish();
 require(!seek_pcm.empty() && first_sample>0,"AVI nonzero seek did not recover audio");
 std::printf("AVI fixture: %zu audio chunks, %zu decoded PCM bytes, seek PCM %zu bytes\n",
             audio.size(),pcm.size(),seek_pcm.size());
}
}

void profile11_mono_sine_regression() {
 const Mode* mode=find_mode(0x674f);
 require(mode!=nullptr,"Mode 1 profile lookup failed");
 Encoder encoder(48000,1,6000,*mode);
 Bytes pcm(48000U*2U);
 for(unsigned frame=0;frame<48000U;++frame) {
  const double t=static_cast<double>(frame)/48000.0;
  const double frequency=173.0+11.0*2.7;
  const double value=10500.0*std::sin(6.283185307179586*frequency*t)+
                     2100.0*std::sin(6.283185307179586*frequency*2.03*t);
  const auto sample=static_cast<std::int16_t>(std::max(-32768.0,
      std::min(32767.0,std::round(value))));
  const auto bits=static_cast<std::uint16_t>(sample);
  pcm[frame*2U]=static_cast<std::uint8_t>(bits);
  pcm[frame*2U+1U]=static_cast<std::uint8_t>(bits>>8U);
 }
 std::fprintf(stderr,"PROFILE11 before final encoder.push: 48kHz mono q0, pcm_bytes=%zu\n",pcm.size());
 const auto encoded=encoder.push(pcm.data(),pcm.size(),true);
 std::fprintf(stderr,"PROFILE11 after final encoder.push: ogg_bytes=%zu\n",encoded.size());
 require(!encoded.empty(),"48 kHz mono q0 MFT regression produced no Ogg data");
}
int main() {
 try {
  profile11_mono_sine_regression();
  for (const auto& fixture : {std::pair<uint16_t,const char*>{0x674f,"test-data/avi/ovcm-674f.avi"},
       {0x6750,"test-data/avi/ovcm-6750.avi"}, {0x6751,"test-data/avi/ovcm-6751.avi"},
       {0x676f,"test-data/avi/ovcm-676f.avi"}, {0x6770,"test-data/avi/ovcm-6770.avi"},
       {0x6771,"test-data/avi/ovcm-6771.avi"}}) avi_fixture_test(fixture.first,fixture.second);
  {
   const Mode& legacy_mode=*find_mode(0x6771);
   const Bytes legacy_extra=make_extra(legacy_mode,22050,1,21000);
   const Bytes fixed=decoder_headers(legacy_mode,22050,1,21000,
                                     legacy_extra.data(),legacy_extra.size(),false);
   const Bytes generated=decoder_headers(legacy_mode,22050,1,21000,
                                         legacy_extra.data(),legacy_extra.size(),true);
   require(fixed.size()==4217,"legacy Mode 3+ fixed header size");
   require(!generated.empty(),"generated Mode 3+ headers are empty");
   const Bytes selected=decoder_headers(legacy_mode,22050,1,21000,
                                        legacy_extra.data(),legacy_extra.size());
#if OVCM_MODE3_USE_DYNAMIC_HEADERS
   require(selected==generated,"dynamic Mode 3 option was ignored");
#else
   require(selected==fixed,"default Mode 3 path did not use the fixed RC3 table");
#endif
   Decoder header_check(22050,1,fixed);
   header_check.finish();
  }
  for(const Mode& m:modes) for(unsigned rate:rates) for(unsigned ch:{1u,2u}) for(unsigned quality=0;quality<11;++quality) {
   uint32_t avg=bytes_per_sec[row(rate,ch)][quality];
   const int audio_serial=(m.number==3 && rate==22050 && ch==1 && quality==0)
     ? 0x12345678 : 0;
   Encoder e(rate,ch,avg,m,audio_serial);
   Bytes extra=make_extra(m,rate,ch,avg);
   Bytes hdr=(m.number==3 ? e.headers :
              decoder_headers(m,rate,ch,avg,extra.data(),extra.size()));
   if(m.number==2)
    require(hdr==e.headers,"Mode 2 WAVEFORMATEX extra pages differ from in-band headers");
   // Mode 2/2+ setup is supplied out-of-band and must be complete before
   // audio decoding starts. A truncated final header page must fail during
   // Decoder construction, not later when an audio packet arrives.
   if(m.number==2 && rate==22050 && ch==1 && quality==5) {
    require(hdr.size()>1,"Mode 2 header fixture is unexpectedly short");
    Bytes incomplete=hdr;
    incomplete.pop_back();
    bool rejected=false;
    try { Decoder invalid(rate,ch,incomplete); }
    catch(const std::exception&) { rejected=true; }
    require(rejected,"Mode 2 accepted incomplete out-of-band headers");
   }
   Decoder d(rate,ch,hdr);
   Bytes compressed,pcm;
   ogg_int64_t last_pcm_end=-1;
   size_t unit=ch*2;
   constexpr unsigned frames=8192;
   Bytes input;
   uint32_t noise_state=0x6d2b79f5u ^ (uint32_t(m.tag)<<16) ^
                        (rate*33u) ^ (ch*0x9e3779b9u) ^ quality;
   for(unsigned i=0;i<frames;++i) for(unsigned channel=0;channel<ch;++channel) {
    // Exercise more than a stationary sine: mixed tones, deterministic
    // broadband energy, channel-dependent phase, and sparse transients.
    noise_state=noise_state*1664525u+1013904223u;
    const int noise=int((noise_state>>16)&0x7fffu)-16384;
    const double phase=channel ? 0.37 : 0.0;
    int v=int(6500*std::sin(6.283185307179586*440*i/rate+phase))+
          int(3200*std::sin(6.283185307179586*997*i/rate+phase*0.5))+
          int(1400*std::sin(6.283185307179586*6131*i/rate))+
          noise/5;
    if(i%997u==0u) v+=(channel&1u)?-15000:15000;
    v=std::max(-30000,std::min(30000,v));
    uint16_t u=uint16_t(int16_t(v));
    input.push_back(uint8_t(u)); input.push_back(uint8_t(u>>8));
   }
   auto feed=[&](const Bytes& b) {
    append(compressed,b.data(),b.size());
    // Deliberately split Ogg pages across input calls.
    for(size_t p=0;p<b.size();) {
     size_t n=std::min<size_t>(137,b.size()-p);
     Bytes x=d.push(b.data()+p,n);
     if(!x.empty()) {
      const ogg_int64_t start=d.last_pcm_start_sample();
      require(start>=0,"PCM missing absolute granule position");
      if(last_pcm_end>=0) require(start==last_pcm_end,"PCM granule positions are not contiguous");
      last_pcm_end=start+static_cast<ogg_int64_t>(x.size()/unit);
     }
     append(pcm,x.data(),x.size()); p+=n;
    }
   };
   Bytes inband_headers=e.push(nullptr,0,false);
   require(inband_headers==e.headers,"encoder did not emit all original headers in-band");
   feed(inband_headers);
   for(size_t p=0;p<input.size();) {
    size_t n=std::min<size_t>(512*unit,input.size()-p);
    feed(e.push(input.data()+p,n)); p+=n;
    feed(e.pad_to_rate(rate*unit,avg,65536,false));
   }
   feed(e.push(nullptr,0,true));
   feed(e.pad_to_rate(rate*unit,avg,65536,true));
   d.finish();
   require(!pcm.empty() && pcm.size()%unit==0,"empty or unaligned PCM");
   // Model AVI Splitter Stop/Run: it may replay the current and preceding
   // Ogg pages. Resume after an interior audio page, then replay the previous
   // two pages. The decoder must skip those stale page sequence numbers
   // rather than synthesizing the same packets a second time.
   if(rate==44100 && ch==2 && quality==5) {
    std::vector<std::pair<size_t,size_t>> audio_pages;
    require(compressed.size()>=e.headers.size() &&
            std::equal(e.headers.begin(),e.headers.end(),compressed.begin()),
            "in-band headers differ from the encoder's original setup pages");
    for(size_t p=e.headers.size();p+27<=compressed.size();) {
     require(compressed[p]=='O' && compressed[p+1]=='g' &&
             compressed[p+2]=='g' && compressed[p+3]=='S',
             "invalid Ogg page while locating Stop/Run fixture");
     const size_t segments=compressed[p+26];
     require(p+27+segments<=compressed.size(),
             "truncated Ogg lacing while locating Stop/Run fixture");
     size_t body=0;
     for(size_t i=0;i<segments;++i) body+=compressed[p+27+i];
     const size_t page_size=27+segments+body;
     require(p+page_size<=compressed.size(),
             "truncated Ogg body while locating Stop/Run fixture");
     const uint32_t serial=uint32_t(compressed[p+14]) |
       (uint32_t(compressed[p+15])<<8) | (uint32_t(compressed[p+16])<<16) |
       (uint32_t(compressed[p+17])<<24);
     if(serial==uint32_t(audio_serial))
      audio_pages.push_back({p,p+page_size});
     p+=page_size;
    }
    const size_t split_index=audio_pages.size()/2;
    require(split_index>0 && split_index+1<audio_pages.size(),
            "Stop/Run fixture has too few interior audio pages");
    Decoder resume_decoder(rate,ch,hdr);
    Bytes resume_pcm;
    ogg_int64_t resume_end=-1;
    auto feed_resume_range=[&](size_t begin,size_t end) {
     for(size_t p=begin;p<end;) {
      const size_t n=std::min<size_t>(137,end-p);
      Bytes x=resume_decoder.push(compressed.data()+p,n);
      if(!x.empty()) {
       const ogg_int64_t start=resume_decoder.last_pcm_start_sample();
       require(start>=0,"Stop/Run PCM missing granule position");
       if(resume_end>=0)
        require(start==resume_end,"Stop/Run PCM granule positions are not contiguous");
       resume_end=start+static_cast<ogg_int64_t>(x.size()/unit);
      }
      append(resume_pcm,x.data(),x.size());
      p+=n;
     }
    };
    feed_resume_range(0,audio_pages[split_index].second);
    resume_decoder.resume_from_segment();
    feed_resume_range(audio_pages[split_index-1].first,compressed.size());
    resume_decoder.finish();
    require(resume_pcm==pcm,
            "Stop/Run replayed Ogg pages changed the continuous PCM output");
   }
   if(m.number==3) {
    // Simulate a seek into the stream: discard the first audio page while
    // retaining the fixed headers, then begin partway through the next
    // physical page so the sync layer must skip its damaged prefix.
    Bytes seek_data;
    bool skipped_audio_page=false;
    require(compressed.size()>=e.headers.size() &&
            std::equal(e.headers.begin(),e.headers.end(),compressed.begin()),
            "Mode 3 seek stream is missing its in-band header pages");
    for(size_t p=e.headers.size();p<compressed.size();) {
     require(p+27<=compressed.size() && compressed[p]=='O' &&
             compressed[p+1]=='g' && compressed[p+2]=='g' &&
             compressed[p+3]=='S',"invalid test Ogg page");
     const size_t segments=compressed[p+26];
     require(p+27+segments<=compressed.size(),"truncated test Ogg lacing");
     size_t body=0;
     for(size_t i=0;i<segments;++i) body+=compressed[p+27+i];
     const size_t page_size=27+segments+body;
     require(p+page_size<=compressed.size(),"truncated test Ogg body");
     const uint32_t serial=uint32_t(compressed[p+14]) |
       (uint32_t(compressed[p+15])<<8) | (uint32_t(compressed[p+16])<<16) |
       (uint32_t(compressed[p+17])<<24);
     if(serial==uint32_t(audio_serial) && !skipped_audio_page) skipped_audio_page=true;
     else append(seek_data,compressed.data()+p,page_size);
     p+=page_size;
    }
    require(skipped_audio_page && !seek_data.empty(),"seek fixture missing audio pages");
    // Begin inside the first remaining page, preceded by non-Ogg bytes.
    // The parser must discard the partial page and resynchronize at a later
    // capture pattern before it can recover the logical audio stream.
    const size_t cut=std::min<size_t>(37,seek_data.size()-1);
    Bytes seek_input(13,0x55);
    append(seek_input,seek_data.data()+cut,seek_data.size()-cut);
    Decoder seek_decoder(rate,ch,hdr);
    seek_decoder.reset_for_seek();
    Bytes seek_pcm;
    for(size_t p=0;p<seek_input.size();) {
     size_t n=std::min<size_t>(997,seek_input.size()-p);
     Bytes x=seek_decoder.push(seek_input.data()+p,n);
     if(!x.empty()) require(seek_decoder.last_pcm_start_sample()>0,
                             "seek PCM has no post-seek granule position");
     append(seek_pcm,x.data(),x.size()); p+=n;
    }
    seek_decoder.finish();
    require(!seek_pcm.empty() && seek_pcm.size()%unit==0,
            "decoder did not recover after skipped Ogg page");

    // A segment restart after EOS must retain the parsed out-of-band setup
    // headers while resetting Ogg transport and Vorbis synthesis state.
    // This models looping back to the beginning without rebuilding the
    // decoder object.
    seek_decoder.reset_for_seek(false);
    Bytes loop_pcm;
    // The stream contains its original in-band headers; the decoder also
    // retains the out-of-band Mode 3 setup used for seek reconstruction.
    for(size_t p=0;p<compressed.size();) {
     size_t n=std::min<size_t>(733,compressed.size()-p);
     Bytes x=seek_decoder.push(compressed.data()+p,n);
     append(loop_pcm,x.data(),x.size()); p+=n;
    }
    seek_decoder.finish();
    require(loop_pcm==pcm,"duplicate in-band headers or post-EOS reset changed PCM");
   }
   // Truncate the final audio Ogg page by one byte. The parser must discard
   // that incomplete/corrupt tail without damaging PCM from prior complete
   // pages. This exercises the same tail condition seen with interrupted AVI
   // and pipe inputs without requiring a particular final-page PCM length.
   size_t last_audio_page_start=0, last_audio_page_header_end=0;
   size_t last_audio_page_midbody=0, last_audio_page_end=0;
   for(size_t p=0;p+27<=compressed.size();) {
    require(compressed[p]=='O' && compressed[p+1]=='g' &&
            compressed[p+2]=='g' && compressed[p+3]=='S',
            "invalid Ogg page while locating truncation boundary");
    const size_t segments=compressed[p+26];
    require(p+27+segments<=compressed.size(),"truncated Ogg lacing while locating tail");
    size_t body=0;
    for(size_t i=0;i<segments;++i) body+=compressed[p+27+i];
    const size_t header_size=27+segments;
    const size_t page_size=header_size+body;
    require(p+page_size<=compressed.size(),"truncated Ogg body while locating tail");
    const uint32_t serial=uint32_t(compressed[p+14]) |
      (uint32_t(compressed[p+15])<<8) | (uint32_t(compressed[p+16])<<16) |
      (uint32_t(compressed[p+17])<<24);
    if(serial==uint32_t(audio_serial)) {
     last_audio_page_start=p;
     last_audio_page_header_end=p+header_size;
     last_audio_page_midbody=p+header_size+body/2;
     last_audio_page_end=p+page_size;
    }
    p+=page_size;
   }
   require(last_audio_page_start>0 && last_audio_page_end>last_audio_page_header_end,
           "truncation fixture has no complete audio page body");
   // Exercise incomplete fixed headers, missing bodies, mid-body EOF, and a
   // one-byte-short terminal page. Each case must report the same precise
   // error and retain PCM already decoded from preceding complete pages.
   auto verify_truncated_tail=[&](size_t cut,const char* label) {
    require(cut>last_audio_page_start && cut<last_audio_page_end,
            "invalid truncation test boundary");
    Decoder truncated_decoder(rate,ch,hdr);
    Bytes truncated_pcm;
    for(size_t p=0;p<cut;) {
     const size_t n=std::min<size_t>(997,cut-p);
     Bytes x=truncated_decoder.push(compressed.data()+p,n);
     append(truncated_pcm,x.data(),x.size());
     p+=n;
    }
    bool truncated_finish_rejected=false;
    try {
     truncated_decoder.finish();
    } catch(const std::exception& e) {
     truncated_finish_rejected=
       std::string(e.what())=="truncated Ogg page";
    }
    if(!truncated_finish_rejected)
     throw std::runtime_error(std::string(label)+
       ": terminal Ogg truncation did not report the expected error");
    if(truncated_pcm.empty() || truncated_pcm.size()>pcm.size() ||
       !std::equal(truncated_pcm.begin(),truncated_pcm.end(),pcm.begin()))
     throw std::runtime_error(std::string(label)+
       ": truncation damaged the complete PCM prefix");
   };
   verify_truncated_tail(last_audio_page_start+10,"partial Ogg fixed header");
   verify_truncated_tail(last_audio_page_header_end,"missing Ogg page body");
   verify_truncated_tail(last_audio_page_midbody,"partial Ogg page body");
   verify_truncated_tail(last_audio_page_end-1,"one-byte-short Ogg page");
   std::printf("tag=%04x rate=%u ch=%u quality=%u compressed=%zu pcm=%zu\\n",
               m.tag,rate,ch,quality,compressed.size(),pcm.size());
  }
  return 0;
 } catch(const std::exception& e) { std::fprintf(stderr,"%s\\n",e.what()); return 1; }
}
