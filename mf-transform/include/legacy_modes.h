#pragma once
#include <cstdint>
#include <cmath>
namespace vorbis_mf {
struct Mode { uint16_t tag; unsigned number; bool plus; };
inline constexpr Mode modes[] = {
 {0x674f,1,false},{0x6750,2,false},{0x6751,3,false},
 {0x676f,1,true},{0x6770,2,true},{0x6771,3,true}
};
inline constexpr uint32_t acm_version=0x20020201, vorbis_version=0x20011231;
inline constexpr unsigned rates[]={48000,44100,22050,11025};
inline constexpr uint32_t bytes_per_sec[8][11]={
 {8000,10000,12000,14000,16000,20000,24000,30000,32000,43750,56250},
 {6000,8000,9000,10000,11000,12000,14000,16000,18000,24000,32000},
 {8000,10000,12000,14000,16000,20000,24000,30000,32000,43750,56250},
 {6000,8000,9000,10000,11000,12000,14000,16000,18000,24000,32000},
 {7000,9000,10000,11000,12000,14000,18000,22000,24000,32000,40000},
 {4500,5250,6000,6500,7000,8000,10000,11000,12000,16000,21000},
 {4500,5500,6250,6500,7000,8000,10000,12000,14000,18000,21000},
 {2750,3250,3500,3750,4000,4250,5000,6000,7000,9000,11000}
};
inline const Mode* find_mode(uint16_t tag) {
 for (const auto& m:modes) if(m.tag==tag) return &m;
 return nullptr;
}
inline int row(unsigned rate,unsigned channels) {
 if(channels!=1 && channels!=2) return -1;
 for(unsigned i=0;i<4;++i) if(rates[i]==rate) return int(2*i+(channels==1));
 return -1;
}
inline int quality_index(unsigned rate,unsigned channels,uint32_t avg) {
 int r=row(rate,channels); if(r<0) return -1;
 unsigned best=0; uint64_t dist=UINT64_MAX;
 for(unsigned i=0;i<11;++i) {
  uint64_t v=bytes_per_sec[r][i], d=v>avg?v-avg:avg-v;
  if(d<dist) { dist=d; best=i; }
 }
 return int(best);
}
inline uint32_t canonical_average_bytes_per_second(
    unsigned rate, unsigned channels, uint32_t requested) {
 int r=row(rate,channels);
 int q=quality_index(rate,channels,requested);
 return (r<0 || q<0) ? 0 : bytes_per_sec[r][q];
}
}
