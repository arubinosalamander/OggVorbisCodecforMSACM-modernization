#include "wave_format.h"
#include <cstdio>
#include <cmath>
using namespace vorbis_mf;
int main() {
 try {
  {
   Bytes legacy=decoder_headers(*find_mode(0x6771),22050,1,21000,
                                make_extra(*find_mode(0x6771),22050,1,21000).data(),8);
   require(legacy.size()==4217,"legacy Mode 3+ header size");
   Decoder header_check(22050,1,legacy);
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
   Decoder d(rate,ch,hdr);
   Bytes compressed,pcm;
   ogg_int64_t last_pcm_end=-1;
   size_t unit=ch*2;
   constexpr unsigned frames=8192;
   Bytes input;
   for(unsigned i=0;i<frames;++i) for(unsigned c=0;c<ch;++c) {
    int v=int(12000*std::sin(6.283185307179586*440*i/rate));
    uint16_t u=uint16_t(v); input.push_back(uint8_t(u)); input.push_back(uint8_t(u>>8));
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
   for(size_t p=0;p<input.size();) {
    size_t n=std::min<size_t>(512*unit,input.size()-p);
    feed(e.push(input.data()+p,n)); p+=n;
    feed(e.pad_to_rate(rate*unit,avg,65536,false));
   }
   feed(e.push(nullptr,0,true));
   feed(e.pad_to_rate(rate*unit,avg,65536,true));
   d.finish();
   require(!pcm.empty() && pcm.size()%unit==0,"empty or unaligned PCM");
   if(m.number==3) {
    // Simulate a seek into the stream: discard the first audio page while
    // retaining the fixed headers, then begin partway through the next
    // physical page so the sync layer must skip its damaged prefix.
    Bytes seek_data;
    bool skipped_audio_page=false;
    for(size_t p=0;p<compressed.size();) {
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
    // The AVI fixture stores the three Ogg header packets in the data
    // stream as well as supplying them through the Mode 3 WAVEFORMATEX data.
    // Feed those duplicate pages before the audio pages.
    for(size_t p=0;p<hdr.size();) {
     size_t n=std::min<size_t>(733,hdr.size()-p);
     Bytes x=seek_decoder.push(hdr.data()+p,n);
     append(loop_pcm,x.data(),x.size()); p+=n;
    }
    for(size_t p=0;p<compressed.size();) {
     size_t n=std::min<size_t>(733,compressed.size()-p);
     Bytes x=seek_decoder.push(compressed.data()+p,n);
     append(loop_pcm,x.data(),x.size()); p+=n;
    }
    seek_decoder.finish();
    require(loop_pcm==pcm,"duplicate in-band headers or post-EOS reset changed PCM");
   }
   std::printf("tag=%04x rate=%u ch=%u quality=%u compressed=%zu pcm=%zu\\n",
               m.tag,rate,ch,quality,compressed.size(),pcm.size());
  }
  return 0;
 } catch(const std::exception& e) { std::fprintf(stderr,"%s\\n",e.what()); return 1; }
}
