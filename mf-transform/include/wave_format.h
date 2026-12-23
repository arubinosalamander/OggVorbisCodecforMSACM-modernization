#pragma once
#include "decoder.h"
#include "legacy_mode3_headers.h"
#include <windows.h>
#include <mmreg.h>
namespace vorbis_mf {
struct Format {
 unsigned rate=0,ch=0,tag=0,avg=0;
 Bytes extra;
};
inline uint32_t le32(const uint8_t* p) {
 return uint32_t(p[0])|uint32_t(p[1])<<8|uint32_t(p[2])<<16|uint32_t(p[3])<<24;
}
inline void put32(Bytes& b,uint32_t v) {
 for(unsigned i=0;i<4;++i) b.push_back(uint8_t(v>>(8*i)));
}
// WAVEFORMATEX followed by two little-endian version DWORDs and optional pages.
inline Bytes make_extra(Mode m,unsigned rate,unsigned ch,uint32_t avg) {
 Bytes b; put32(b,acm_version); put32(b,vorbis_version);
 if(m.number==2) {
  Encoder e(rate,ch,avg,m);
  append(b,e.headers.data(),e.headers.size());
  if(b.size()&1) b.push_back(0);
 }
 require(b.size()<=65535,"extra too large"); return b;
}
inline Bytes decoder_headers(Mode m,unsigned rate,unsigned ch,uint32_t avg,
                             const uint8_t* extra,size_t n) {
 require(extra && n>=8,"missing Vorbis format extra");
 if(m.number==1) return {};
 if(m.number==2) {
  require(n>8,"missing mode 2 headers");
  // cbSize is word-aligned; the final alignment byte is not an Ogg page.
  size_t pos=8;
  while(pos+27<=n && std::memcmp(extra+pos,"OggS",4)==0) {
   size_t segments=extra[pos+26];
   require(pos+27+segments<=n,"truncated Ogg lacing");
   size_t body=0;
   for(size_t i=0;i<segments;++i) body+=extra[pos+27+i];
   require(body<=n-(pos+27+segments),"truncated Ogg page");
   pos+=27+segments+body;
  }
  require(pos>8 && (pos==n || (pos+1==n && extra[pos]==0)),"invalid header pages");
  return Bytes(extra+8,extra+pos);
 }
 if(m.number==3) {
  // Legacy Mode 3 stores no headers in the WAVEFORMATEX extension.
  // Reconstruct them from the original ACM's matching Mode 2/2+ dump.
  if(m.plus && rate==22050 && ch==1 && avg==21000)
   return Bytes(mode3plus_mono_22050_21000_headers,
                mode3plus_mono_22050_21000_headers + sizeof(mode3plus_mono_22050_21000_headers));
 }
 Encoder e(rate,ch,avg,m); return e.headers;
}
inline bool valid_pcm(unsigned rate,unsigned ch,unsigned bits) {
 return bits==16 && row(rate,ch)>=0;
}
}
