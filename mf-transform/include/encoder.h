#pragma once
#include "legacy_modes.h"
#include <ogg/ogg.h>
#include <vorbis/codec.h>
#include <vorbis/vorbisenc.h>
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <stdexcept>
#include <vector>
namespace vorbis_mf {
using Bytes=std::vector<uint8_t>;
inline void require(bool ok,const char* msg) { if(!ok) throw std::runtime_error(msg); }
inline void encoder_trace(const char* stage,unsigned rate,unsigned channels,uint32_t avg,int quality=-1) {
 if(std::getenv("OVCM_TRACE_ENCODER")) std::fprintf(stderr,"OVCM-ENCODER %s rate=%u channels=%u avg=%u quality_index=%d\\n",stage,rate,channels,avg,quality);
}
inline void append(Bytes& b,const void* p,size_t n) {
 if(n) { auto q=static_cast<const uint8_t*>(p); b.insert(b.end(),q,q+n); }
}
inline void page_bytes(Bytes& b,const ogg_page& p) {
 append(b,p.header,p.header_len); append(b,p.body,p.body_len);
}
// Each instance owns its codec state. Do not copy or move.
class Encoder {
 vorbis_info vi{}; vorbis_comment vc{}; vorbis_dsp_state vd{};
 vorbis_block vb{}; ogg_stream_state audio{},pad{};
 bool dsp=false,block=false,astream=false,pstream=false,ended=false,header_sent=false;
 unsigned channels=0; Mode mode{}; uint64_t src=0,dst=0,padded=0;
 void clear() noexcept {
  if(pstream) ogg_stream_clear(&pad);
  if(astream) ogg_stream_clear(&audio);
  if(block) vorbis_block_clear(&vb);
  if(dsp) vorbis_dsp_clear(&vd);
  vorbis_comment_clear(&vc); vorbis_info_clear(&vi);
 }
 void emit(Bytes& out,ogg_page& pg,bool padding=false) {
  size_t n=size_t(pg.header_len)+size_t(pg.body_len);
  page_bytes(out,pg); dst+=n; if(padding) padded+=n;
 }
 void pad_page(Bytes& out) {
  ogg_packet p{}; ogg_page pg{};
  require(ogg_stream_packetin(&pad,&p)==0,"padding packet");
  while(ogg_stream_flush(&pad,&pg)) emit(out,pg,true);
 }
public:
 Bytes headers;
 Encoder(unsigned rate,unsigned ch,uint32_t avg,Mode m,int audio_serial=0):channels(ch),mode(m) {
  vorbis_info_init(&vi); vorbis_comment_init(&vc);
  try {
   int q=quality_index(rate,ch,avg); require(q>=0,"unsupported PCM");
   encoder_trace("before-vorbis_encode_init_vbr",rate,ch,avg,q);
   int init_result=vorbis_encode_init_vbr(&vi,ch,rate,float(q)/10.f);
   encoder_trace("after-vorbis_encode_init_vbr",rate,ch,avg,q);
   require(init_result==0,"vorbis encode init");
   vorbis_comment_add_tag(&vc,(char*)"ENCODER",(char*)"vorbis.acm");
   encoder_trace("before-analysis-init",rate,ch,avg,q);
   require(vorbis_analysis_init(&vd,&vi)==0,"analysis init"); dsp=true;
   encoder_trace("after-analysis-init",rate,ch,avg,q);
   require(vorbis_block_init(&vd,&vb)==0,"block init"); block=true;
   require(ogg_stream_init(&audio,audio_serial)==0,"audio stream"); astream=true;
   require(ogg_stream_init(&pad,-1)==0,"padding stream"); pstream=true;
   ogg_packet h{},c{},b{}; ogg_page pg{};
   encoder_trace("before-headerout",rate,ch,avg,q);
   require(vorbis_analysis_headerout(&vd,&vc,&h,&c,&b)==0,"headerout");
   encoder_trace("after-headerout",rate,ch,avg,q);
   require(ogg_stream_packetin(&audio,&h)==0 && ogg_stream_packetin(&audio,&c)==0 &&
           ogg_stream_packetin(&audio,&b)==0,"header packetin");
   while(ogg_stream_flush(&audio,&pg)) page_bytes(headers,pg);
  } catch(...) { clear(); throw; }
 }
 Encoder(const Encoder&)=delete; Encoder& operator=(const Encoder&)=delete;
 ~Encoder(){clear();}
 // Input is complete interleaved little-endian signed 16-bit frames.
 // Caller must retain incomplete frames across calls.
 Bytes push(const uint8_t* pcm,size_t bytes,bool end=false) {
  require(!ended,"encoder ended"); require(bytes%(2*channels)==0,"partial PCM frame");
  require(!bytes || pcm,"null PCM");
  Bytes out; ogg_page pg{}; ogg_packet op{};
  // The original ACM keeps Vorbis BOS/header pages in-band for every mode.
  // Mode 2 also duplicates them in WAVEFORMATEX extra data; Mode 3 rebuilds
  // them out-of-band for seek/setup while retaining the in-band stream headers.
  if(!header_sent) { out=headers; header_sent=true; }
  // Header bytes are deliberately excluded from pseudo-CBR accounting.
  size_t frames=bytes/(2*channels), pos=0;
  while(pos<frames) {
   int n=int(std::min<size_t>(1024,frames-pos));
   encoder_trace("before-analysis-buffer",0,channels,0);
   float** f=vorbis_analysis_buffer(&vd,n); require(f!=nullptr,"analysis buffer");
   for(int i=0;i<n;++i) for(unsigned c=0;c<channels;++c) {
    size_t k=((pos+size_t(i))*channels+c)*2;
    uint16_t u=uint16_t(pcm[k]) | uint16_t(pcm[k+1])<<8;
    int32_t v=u>=32768?int32_t(u)-65536:int32_t(u);
    f[c][i]=float(v)/32768.f;
   }
   require(vorbis_analysis_wrote(&vd,n)==0,"analysis wrote"); pos+=n;
   encoder_trace("after-analysis-wrote",0,channels,0);
   while(vorbis_analysis_blockout(&vd,&vb)==1) {
    encoder_trace("before-analysis",0,channels,0);
    require(vorbis_analysis(&vb,nullptr)==0,"analysis");
    encoder_trace("after-analysis",0,channels,0);
    require(vorbis_bitrate_addblock(&vb)==0,"bitrate block");
    while(vorbis_bitrate_flushpacket(&vd,&op)) {
     require(ogg_stream_packetin(&audio,&op)==0,"audio packet");
     while(ogg_stream_pageout(&audio,&pg)) emit(out,pg);
    }
   }
  }
  src+=bytes;
  if(end) {
   require(vorbis_analysis_wrote(&vd,0)==0,"analysis end");
   while(vorbis_analysis_blockout(&vd,&vb)==1) {
    require(vorbis_analysis(&vb,nullptr)==0,"analysis");
    require(vorbis_bitrate_addblock(&vb)==0,"bitrate block");
    while(vorbis_bitrate_flushpacket(&vd,&op)) {
     require(ogg_stream_packetin(&audio,&op)==0,"audio packet");
     while(ogg_stream_pageout(&audio,&pg)) emit(out,pg);
    }
   }
   while(ogg_stream_flush(&audio,&pg)) emit(out,pg);
   ended=true;
  }
  // Ensure progress for nonempty input, as in the ACM adapter.
  if(bytes && out.empty()) {
   while(ogg_stream_flush(&audio,&pg)) emit(out,pg);
   if(out.empty()) pad_page(out);
  }
  return out;
 }
 // Padding policy requires a caller-supplied output buffer budget.
 // Invoke after push, with the same destination capacity as the caller.
 Bytes pad_to_rate(uint32_t pcm_bytes_per_sec,uint32_t compressed_bytes_per_sec,
                   size_t destination_capacity,bool eos) {
  Bytes out;
  require(pcm_bytes_per_sec!=0,"zero PCM rate");
  if(!mode.plus) return out;
  uint64_t target=src*compressed_bytes_per_sec/pcm_bytes_per_sec;
  uint64_t margin=eos?0:std::min<uint64_t>(compressed_bytes_per_sec/16,destination_capacity/16);
  // Bound work and output; each empty Ogg packet produces a complete page.
  while(dst>=padded && margin<dst-padded && dst+margin<target) {
   if(destination_capacity-out.size()<28) break;
   pad_page(out);
  }
  return out;
 }
};
}
