#pragma once
#include "encoder.h"
#include <cmath>
#include <string>
namespace vorbis_mf {
class Decoder {
 ogg_sync_state sync{}; ogg_stream_state stream{};
 vorbis_info vi{}; vorbis_comment vc{}; vorbis_dsp_state vd{}; vorbis_block vb{};
 bool sync_ok=false, stream_ok=false, dsp=false, block=false, ended=false;
 bool seek_preroll_=false, duplicate_headers_pending_=false;
 bool granule_rebase_pending_=false;
 bool skip_stale_pages_=false;
 bool last_page_sequence_valid_=false;
 uint32_t last_page_sequence_=0;
 unsigned headers=0, channels=0, rate=0;
 int audio_serial_=-1;
 ogg_int64_t last_pcm_start_=-1, granule_offset_=0;
 bool granule_offset_valid_=false;
 Bytes pending_pcm_;
 ogg_int64_t pending_pcm_samples_=0;
 void clear() noexcept {
  if(block) vorbis_block_clear(&vb);
  if(dsp) vorbis_dsp_clear(&vd);
  if(stream_ok) ogg_stream_clear(&stream);
  if(sync_ok) ogg_sync_clear(&sync);
  vorbis_comment_clear(&vc); vorbis_info_clear(&vi);
  pending_pcm_.clear(); pending_pcm_samples_=0;
 }
 void drain_synthesis() {
  float** pcm=nullptr; int n;
  while((n=vorbis_synthesis_pcmout(&vd,&pcm))>0) {
   if(!seek_preroll_) {
    for(int i=0;i<n;++i) for(unsigned ch=0;ch<channels;++ch) {
     float x=pcm[ch][i]; require(std::isfinite(x),"invalid PCM");
     int v=int(std::max(-32768.f,std::min(32767.f,x*32767.f)));
     uint16_t u=uint16_t(v); pending_pcm_.push_back(uint8_t(u));
     pending_pcm_.push_back(uint8_t(u>>8));
    }
    pending_pcm_samples_+=n;
   }
   require(vorbis_synthesis_read(&vd,n)==0,"synthesis read");
   if(seek_preroll_) seek_preroll_=false;
  }
 }
 void consume(Bytes& out) {
  ogg_page pg{}; ogg_packet op{};
  int result;
  while((result=ogg_sync_pageout(&sync,&pg))!=0) {
   // A byte-level seek may start in the middle of an Ogg page. libogg
   // returns -1 after skipping unsynchronized bytes; keep scanning until
   // the next complete capture pattern instead of aborting the stream.
   if(result<0) continue;
   int serial=ogg_page_serialno(&pg);
   // The legacy pseudo-CBR padding stream uses serial -1. Ogg audio stream
   // serial numbers are otherwise arbitrary; do not assume the encoder's
   // historical value 0 when decoding files produced by other muxers.
   if(serial==-1) continue;
   if(!stream_ok) {
    // A normal stream must begin with BOS. After a seek, however, the
    // initial Vorbis headers are already installed and the first page may
    // be any later page in the same logical stream.
    if(headers!=3 && ogg_page_bos(&pg)==0) {
     const uint32_t sequence=uint32_t(pg.header[18]) |
       (uint32_t(pg.header[19])<<8) | (uint32_t(pg.header[20])<<16) |
       (uint32_t(pg.header[21])<<24);
     throw std::runtime_error("missing BOS: serial="+std::to_string(uint32_t(serial))+
       " flags="+std::to_string(unsigned(pg.header[5]))+
       " sequence="+std::to_string(sequence)+
       " headers="+std::to_string(headers)+
       " rate="+std::to_string(rate)+" channels="+std::to_string(channels)+
       " seek_preroll="+std::to_string(seek_preroll_));
    }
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
   const uint32_t page_sequence=uint32_t(pg.header[18]) |
     (uint32_t(pg.header[19])<<8) | (uint32_t(pg.header[20])<<16) |
     (uint32_t(pg.header[21])<<24);
   // AVI Splitter may replay one or more pages already consumed before
   // Stop/Run. Do not feed those pages to Vorbis synthesis a second time.
   // Keep ogg_stream_state intact so a packet continued across the resume
   // boundary retains the fragment buffered from the last pre-stop page.
   if(skip_stale_pages_ && last_page_sequence_valid_) {
    const int32_t sequence_delta=static_cast<int32_t>(
      page_sequence-last_page_sequence_);
    if(sequence_delta<=0) continue;
    skip_stale_pages_=false;
   }
   last_page_sequence_=page_sequence;
   last_page_sequence_valid_=true;
   require(ogg_stream_pagein(&stream,&pg)==0,"pagein");
   int packet;
   bool audio_packet_seen=false;
   while((packet=ogg_stream_packetout(&stream,&op))!=0) {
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
      // Initial out-of-band setup starts at packet 3; a Stop/Run resume
      // retains the live DSP sequence and must not rewind packet numbering.
      if(stream.packetno<3) stream.packetno=3;
      continue;
     }
     duplicate_headers_pending_=false;
     require(vorbis_synthesis(&vb,&op)==0,"invalid audio packet");
     require(vorbis_synthesis_blockin(&vd,&vb)==0,"blockin");
     drain_synthesis();
     audio_packet_seen=true;
    }
   }
   // The page granule position is the absolute end landmark for all PCM
   // accumulated since the preceding landmark. The pending buffer allows
   // upstream libvorbis to release each synthesis window between packets.
   if(audio_packet_seen && headers==3 && ogg_page_granulepos(&pg)>=0) {
    const ogg_int64_t page_granule=ogg_page_granulepos(&pg);
    if(granule_rebase_pending_ && !granule_offset_valid_ && vd.granulepos>=0) {
     granule_offset_=page_granule-vd.granulepos;
     granule_offset_valid_=true;
     granule_rebase_pending_=false;
    }
    if(!pending_pcm_.empty()) {
     require(vd.granulepos>=0,"missing PCM granule position");
     if(last_pcm_start_<0)
      last_pcm_start_=vd.granulepos-pending_pcm_samples_+granule_offset_;
     append(out,pending_pcm_.data(),pending_pcm_.size());
     pending_pcm_.clear();
     pending_pcm_samples_=0;
    }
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
 // Resume after DirectShow Stop/Run. The AVI Splitter may replay the current
 // Ogg page, so reset only byte/page transport state. Keep the live Vorbis
 // synthesis overlap and absolute granule mapping: rebuilding the DSP state
 // here drops the overlap block at the resume boundary.
 void resume_from_segment() {
  ended=false;
  last_pcm_start_=-1;
  seek_preroll_=false;
  duplicate_headers_pending_=(headers==3);
  // Reset only byte-level synchronization. Keep ogg_stream_state, including
  // its page sequence and any packet fragment continued across the last
  // page. The AVI Splitter can replay stale pages; consume() filters them by
  // page sequence before they reach the retained packet state.
  skip_stale_pages_=last_page_sequence_valid_;
  require(ogg_sync_reset(&sync)==0,"resume sync reset");

 }
 // Rebase both Ogg packet tracking and Vorbis overlap state at a seek.
 // Keep the already parsed setup header (vi), but do not carry synthesis
 // history across a discontinuity: that history belongs to the old position.
 void reset_for_seek(bool preroll=true) {
  // A new DirectShow segment may follow EOS (for example, a player loop).
  // The codec setup remains valid, so restart transport/synthesis without
  // requiring the caller to reconstruct in-band Mode 1 headers.
  ended=false;
  last_pcm_start_=-1;
  pending_pcm_.clear(); pending_pcm_samples_=0;
  granule_offset_=0;
  granule_offset_valid_=false;
  granule_rebase_pending_=true;
  seek_preroll_=preroll;
  duplicate_headers_pending_=(headers==3);
  skip_stale_pages_=false;
  last_page_sequence_valid_=false;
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
 void finish() {
  require(headers==3,"incomplete Vorbis headers");
  // Ignore non-page tail bytes (for example, container padding), but report
  // an Ogg capture pattern that remains buffered because its terminal page
  // never became complete. Complete pages have already been consumed by
  // ogg_sync_pageout(), so this does not discard previously decoded PCM.
  const size_t pending=size_t(sync.fill-sync.returned);
  if(pending>=4) {
   const unsigned char* tail=sync.data+sync.returned;
   require(std::memcmp(tail,"OggS",4)!=0,"truncated Ogg page");
  }
  ended=true;
 }
};
}
