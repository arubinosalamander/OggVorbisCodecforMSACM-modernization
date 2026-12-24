#pragma once
#include "encoder.h"
#include <cmath>
#include <cstdio>
namespace vorbis_mf {
class Decoder {
 ogg_sync_state sync{}; ogg_stream_state stream{};
 vorbis_info vi{}; vorbis_comment vc{}; vorbis_dsp_state vd{}; vorbis_block vb{};
 bool sync_ok=false, stream_ok=false, dsp=false, block=false, ended=false;
 bool seek_preroll_=false, duplicate_headers_pending_=false;
 bool granule_rebase_pending_=false;
 unsigned resume_trace_pages_=0;
 bool skip_stale_pages_=false;
 unsigned headers=0, channels=0, rate=0;
 int audio_serial_=-1;
 ogg_int64_t last_pcm_start_=-1, granule_offset_=0;
 bool granule_offset_valid_=false;
 void clear() noexcept {
  if(block) vorbis_block_clear(&vb);
  if(dsp) vorbis_dsp_clear(&vd);
  if(stream_ok) ogg_stream_clear(&stream);
  if(sync_ok) ogg_sync_clear(&sync);
  vorbis_comment_clear(&vc); vorbis_info_clear(&vi);
 }
 void consume(Bytes& out) {
  ogg_page pg{}; ogg_packet op{};
  int result;
  while((result=ogg_sync_pageout(&sync,&pg))!=0) {
   // A byte-level seek may start in the middle of an Ogg page. libogg
   // returns -1 after skipping unsynchronized bytes; keep scanning until
   // the next complete capture pattern instead of aborting the stream.
   if(result<0) {
    if(resume_trace_pages_) {
     std::fprintf(stderr,"OVCM resume pageout hole fill=%ld returned=%ld\\n",sync.fill,sync.returned);
     --resume_trace_pages_;
    }
    continue;
   }
   int serial=ogg_page_serialno(&pg);
   // The legacy pseudo-CBR padding stream uses serial -1. Ogg audio stream
   // serial numbers are otherwise arbitrary; do not assume the encoder's
   // historical value 0 when decoding files produced by other muxers.
   if(serial==-1) continue;
   if(!stream_ok) {
    // A normal stream must begin with BOS. After a seek, however, the
    // initial Vorbis headers are already installed and the first page may
    // be any later page in the same logical stream.
    require(headers==3 || ogg_page_bos(&pg)!=0,"missing BOS");
    require(ogg_stream_init(&stream,serial)==0,"stream init"); stream_ok=true;
    audio_serial_=serial;
    // The three Vorbis headers are installed out-of-band for modes 2/3.
    // libvorbis derives the audio-block sequence as packetno - 3, so the
    // first audio packet must retain the same packet numbering it would
    // have had after the in-band identification/comment/setup packets.
    if(headers==3) stream.packetno=3;
   }
   // Ignore other logical streams (including muxer-specific metadata or
   // padding streams) after binding to the first audio candidate.
   if(serial!=audio_serial_) continue;
   const long page_no=ogg_page_pageno(&pg);
   if(skip_stale_pages_ && page_no<=stream.pageno) {
    if(resume_trace_pages_) {
     std::fprintf(stderr,"OVCM resume skip stale page pageno=%ld current=%ld\\n",page_no,stream.pageno);
     --resume_trace_pages_;
    }
    continue;
   }
   if(skip_stale_pages_) skip_stale_pages_=false;
   const bool trace_resume=resume_trace_pages_>0;
   if(trace_resume) std::fprintf(stderr,
     "OVCM resume page pageno=%ld granule=%lld serial=%d packetno_before=%lld stream_pageno=%ld\\n",
     page_no,static_cast<long long>(ogg_page_granulepos(&pg)),
     serial,static_cast<long long>(stream.packetno),stream.pageno);
   int pagein_result=ogg_stream_pagein(&stream,&pg);
   if(trace_resume) std::fprintf(stderr,"OVCM resume pagein=%d packetno=%lld\\n",
     pagein_result,static_cast<long long>(stream.packetno));
   require(pagein_result==0,"pagein");
   int packet;
   bool audio_packet_seen=false;
   while((packet=ogg_stream_packetout(&stream,&op))!=0) {
    if(trace_resume) std::fprintf(stderr,"OVCM resume packet status=%d packetno=%lld bytes=%ld\\n",
      packet,static_cast<long long>(packet>0?op.packetno:-1),packet>0?op.bytes:0);
    // A seek can begin on a page whose first packet is continued from an
    // earlier page. libogg reports that missing fragment as a packet hole;
    // discard only that damaged packet and resume at the next complete one.
    if(packet<0) continue;
    if(headers<3) {
     require(vorbis_synthesis_headerin(&vi,&vc,&op)==0,"invalid Vorbis header");
     if(++headers==3) {
      require(vi.channels==int(channels) && vi.rate==long(rate),"format mismatch");
      require(vorbis_synthesis_init(&vd,&vi)==0,"synthesis init"); dsp=true;
      require(vorbis_block_init(&vd,&vb)==0,"block init"); block=true;
     }
    } else {
     // Some AVI muxers retain the original Ogg identification/comment/setup
     // pages in the data chunks even when Mode 2/3 already supplies those
     // headers in WAVEFORMATEX. The legacy ACM decoder ignored these packets
     // because synthesis rejected them. Skip them explicitly and restore the
     // first audio packet number to 3, as if only the out-of-band headers had
     // been consumed.
     const bool duplicate_header = op.bytes>=7 && op.packet &&
       (op.packet[0]==1 || op.packet[0]==3 || op.packet[0]==5) &&
       std::memcmp(op.packet+1,"vorbis",6)==0;
     if(duplicate_headers_pending_ && duplicate_header) {
      stream.packetno=3;
      continue;
     }
     duplicate_headers_pending_=false;
     require(vorbis_synthesis(&vb,&op)==0,"invalid audio packet");
     require(vorbis_synthesis_blockin(&vd,&vb)==0,"blockin");
     audio_packet_seen=true;
    }
   }
   // A page granule position is a PCM sample landmark for the last complete
   // packet on that page. Do not drain overlap PCM before this landmark is
   // available; otherwise the first output block after a seek has no
   // trustworthy absolute sample position.
   if(audio_packet_seen && headers==3 && ogg_page_granulepos(&pg)>=0) {
    // After a random seek libvorbis may restart its internal PCM counter at
    // zero even though the Ogg page still carries an absolute granule. Rebase
    // the decoder's sample counter to that first post-seek page landmark.
    if(granule_rebase_pending_ && !granule_offset_valid_ && vd.granulepos>=0) {
     const ogg_int64_t page_granule=ogg_page_granulepos(&pg);
     if(page_granule>=0) {
      granule_offset_=page_granule-vd.granulepos;
      granule_offset_valid_=true;
      granule_rebase_pending_=false;
     }
    }
    float** pcm=nullptr; int n;
    while((n=vorbis_synthesis_pcmout(&vd,&pcm))>0) {
     require(vd.granulepos>=0,"missing PCM granule position");
     if(!seek_preroll_) {
      if(last_pcm_start_<0) last_pcm_start_=vd.granulepos-n+granule_offset_;
      for(int i=0;i<n;++i) for(unsigned ch=0;ch<channels;++ch) {
       float x=pcm[ch][i]; require(std::isfinite(x),"invalid PCM");
       int v=int(std::max(-32768.f,std::min(32767.f,x*32767.f)));
       uint16_t u=uint16_t(v); out.push_back(uint8_t(u)); out.push_back(uint8_t(u>>8));
      }
     }
     // Consume the first post-seek PCM block while retaining Vorbis overlap
     // history; keep the granule rebase active until that block is consumed.
     require(vorbis_synthesis_read(&vd,n)==0,"synthesis read");
     if(seek_preroll_) seek_preroll_=false;
    }
   }
   if(trace_resume) {
    std::fprintf(stderr,"OVCM resume page end packetno=%lld vd_granule=%lld last_pcm_start=%lld granule_offset=%lld offset_valid=%d\\n",
      static_cast<long long>(stream.packetno),static_cast<long long>(vd.granulepos),
      static_cast<long long>(last_pcm_start_),static_cast<long long>(granule_offset_),
      granule_offset_valid_?1:0);
    --resume_trace_pages_;
   }
  }
 }
public:
 // The bridge supplies initial headers out-of-band for seekable decoding.
 // Mode 1 still carries its headers in-band; those duplicates are skipped.
 Decoder(unsigned r,unsigned ch,const Bytes& initial_headers={}):channels(ch),rate(r) {
  require(row(r,ch)>=0,"unsupported PCM");
  vorbis_info_init(&vi); vorbis_comment_init(&vc);
  try {
   require(ogg_sync_init(&sync)==0,"sync init"); sync_ok=true;
   if(!initial_headers.empty()) {
    push(initial_headers.data(),initial_headers.size());
    duplicate_headers_pending_=(headers==3);
    // The generated/extradata header pages use their own serial number.
    // Do not bind the decoder to it: real Ogg streams may use any serial.
    // Keep the parsed Vorbis setup, then initialize transport from the first
    // page in the actual file (which may be a later page after a seek).
    if(headers==3 && stream_ok) {
     require(ogg_stream_clear(&stream)==0,"initial header stream clear");
     stream_ok=false;
     audio_serial_=-1;
     require(ogg_sync_reset(&sync)==0,"initial header sync reset");
    }
   }
  } catch(...) { clear(); throw; }
 }
 Decoder(const Decoder&)=delete; Decoder& operator=(const Decoder&)=delete;
 ~Decoder(){clear();}
 // Rebase both Ogg packet tracking and Vorbis overlap state at a seek.
 // Keep the already parsed setup header (vi), but do not carry synthesis
 // history across a discontinuity: that history belongs to the old position.
 // Stop/Run may leave a partial Ogg page in the byte-sync buffer even
 // though the AVI Splitter resumes at the next sample boundary. Drop only
 // those partial bytes; retain page/packet sequencing and Vorbis overlap.
 void reset_sync_keep_stream() {
  ended=false;
  last_pcm_start_=-1;
  resume_trace_pages_=6;
  skip_stale_pages_=true;
  std::fprintf(stderr,"OVCM reset sync only serial=%d packetno=%lld pageno=%ld fill=%ld returned=%ld\\n",
    audio_serial_,static_cast<long long>(stream_ok?stream.packetno:-1),
    stream_ok?stream.pageno:-1,sync.fill,sync.returned);
  require(ogg_sync_reset(&sync)==0,"transport sync reset");
 }
 void reset_for_seek(bool preroll=true) {
  // A new DirectShow segment may follow EOS (for example, a player loop).
  // The codec setup remains valid, so restart transport/synthesis without
  // requiring the caller to reconstruct in-band Mode 1 headers.
  ended=false;
  skip_stale_pages_=false;
  resume_trace_pages_=0;
  last_pcm_start_=-1;
  granule_offset_=0;
  granule_offset_valid_=false;
  granule_rebase_pending_=true;
  seek_preroll_=preroll;
  duplicate_headers_pending_=(headers==3);
  if(block) { vorbis_block_clear(&vb); block=false; }
  if(dsp) { vorbis_dsp_clear(&vd); dsp=false; }
  if(stream_ok) {
   require(ogg_stream_reset(&stream)==0,"stream reset");
   // ogg_stream_reset resets packetno to zero, but the Vorbis headers are
   // still installed in vi and are not replayed through this Ogg stream.
   // Restore their three-packet offset so the first audio packet has
   // Vorbis sequence zero and the second has sequence one (needed for the
   // codec's initial granule-position correction after a discontinuity).
   if(headers==3) stream.packetno=3;
  }
  require(ogg_sync_reset(&sync)==0,"sync reset");
  if(headers==3) {
   require(vorbis_synthesis_init(&vd,&vi)==0,"synthesis reset"); dsp=true;
   require(vorbis_block_init(&vd,&vb)==0,"block reset"); block=true;
  }
 }
 Bytes push(const uint8_t* data,size_t n) {
  require(!ended,"decoder ended"); require(!n || data,"null input");
  Bytes out;
  last_pcm_start_=-1;
  while(n) {
   long count=long(std::min<size_t>(n,16384));
   char* buf=ogg_sync_buffer(&sync,count); require(buf!=nullptr,"sync buffer");
   std::memcpy(buf,data,count); require(ogg_sync_wrote(&sync,count)==0,"sync wrote");
   data+=count; n-=count; consume(out);
  }
  return out;
 }
 ogg_int64_t last_pcm_start_sample() const noexcept { return last_pcm_start_; }
 void finish() { require(headers==3,"incomplete Vorbis headers"); ended=true; }
};
}
