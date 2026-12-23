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
   Encoder e(rate,ch,avg,m);
   Bytes extra=make_extra(m,rate,ch,avg);
   Bytes hdr=(m.number==3 ? e.headers :
              decoder_headers(m,rate,ch,avg,extra.data(),extra.size()));
   Decoder d(rate,ch,hdr);
   Bytes compressed,pcm;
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
     Bytes x=d.push(b.data()+p,n); append(pcm,x.data(),x.size()); p+=n;
    }
   };
   size_t unit=ch*2;
   for(size_t p=0;p<input.size();) {
    size_t n=std::min<size_t>(512*unit,input.size()-p);
    feed(e.push(input.data()+p,n)); p+=n;
    feed(e.pad_to_rate(rate*unit,avg,65536,false));
   }
   feed(e.push(nullptr,0,true));
   feed(e.pad_to_rate(rate*unit,avg,65536,true));
   d.finish();
   require(!pcm.empty() && pcm.size()%unit==0,"empty or unaligned PCM");
   std::printf("tag=%04x rate=%u ch=%u quality=%u compressed=%zu pcm=%zu\\n",
               m.tag,rate,ch,quality,compressed.size(),pcm.size());
  }
  return 0;
 } catch(const std::exception& e) { std::fprintf(stderr,"%s\\n",e.what()); return 1; }
}
