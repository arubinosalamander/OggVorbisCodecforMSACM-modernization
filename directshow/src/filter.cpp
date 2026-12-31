// Keep DirectShow playback, segment-seek, and A/V-sync matrix tied to current decoder behavior.
#include <streams.h>
#include <initguid.h>
#include <mmreg.h>
#include "wave_format.h"
#include <memory>
#include <new>
#include <algorithm>
#include <utility>
#include <cstdio>

using namespace vorbis_mf;
#if defined(OVCM_ASC_S_VARIANT)
DEFINE_GUID(CLSID_LegacyVorbisDirectShowDecoder,0x6d4a2f91,0x3b87,0x4e12,0xa5,0x6c,0x71,0x8e,0x22,0x9d,0x40,0xb3);
#else
DEFINE_GUID(CLSID_LegacyVorbisDirectShowDecoder,0x8c6c71a1,0x9c7b,0x4f2a,0x91,0x5d,0x36,0x6a,0x2f,0x70,0x43,0x11);
#endif
namespace {
#if defined(OVCM_ASC_S_VARIANT)
const WCHAR kFilterName[]=L"Legacy Vorbis ACM WAVE Decoder (ASC_S)";
#else
const WCHAR kFilterName[]=L"Legacy Vorbis ACM WAVE Decoder";
#endif
const AMOVIESETUP_MEDIATYPE kInputTypes[]={{&MEDIATYPE_Audio,&MEDIASUBTYPE_NULL}};
const AMOVIESETUP_MEDIATYPE kOutputTypes[]={{&MEDIATYPE_Audio,&MEDIASUBTYPE_PCM}};
const AMOVIESETUP_PIN kPins[]={
 {L"Input",FALSE,FALSE,FALSE,FALSE,&CLSID_NULL,nullptr,1,kInputTypes},
 {L"Output",FALSE,TRUE,FALSE,FALSE,&CLSID_NULL,nullptr,1,kOutputTypes}
};
const AMOVIESETUP_FILTER kSetup={&CLSID_LegacyVorbisDirectShowDecoder,kFilterName,MERIT_NORMAL,2,kPins};

class LegacyVorbisFilter final : public CTransformFilter {
 std::unique_ptr<Decoder> decoder_;
 Format input_{};
 bool format_ready_=false;
 bool seek_preroll_=false;
 REFERENCE_TIME segment_start_=0;
 REFERENCE_TIME segment_stop_=0x7fffffffffffffffLL;
 double segment_rate_=1.0;
 REFERENCE_TIME stream_origin_=0;
 bool stream_origin_valid_=false;
 REFERENCE_TIME last_output_end_time_=0;
 bool last_output_end_valid_=false;
 bool segment_origin_logged_=false;
 uint64_t segment_input_count_=0;
 uint64_t mode1_input_sample_count_=0;
 REFERENCE_TIME first_input_time_=0;
 bool first_input_time_valid_=false;
 bool pending_discontinuity_=true;
 REFERENCE_TIME sample_time(ogg_int64_t sample) const {
  const long double ticks=static_cast<long double>(sample)*10000000.0L/
    static_cast<long double>(input_.rate);
  const long double relative=(static_cast<long double>(stream_origin_)+ticks-
    static_cast<long double>(segment_start_))/static_cast<long double>(segment_rate_);
  return static_cast<REFERENCE_TIME>(relative+0.5L);
 }
 HRESULT ReadInputFormat(const CMediaType* mt,Format& f) {
  if(!mt || *mt->Type()!=MEDIATYPE_Audio || *mt->FormatType()!=FORMAT_WaveFormatEx ||
     mt->FormatLength()<sizeof(WAVEFORMATEX)) return VFW_E_TYPE_NOT_ACCEPTED;
  const auto* w=reinterpret_cast<const WAVEFORMATEX*>(mt->Format());
  if(!w || !find_mode(w->wFormatTag) || !valid_pcm(w->nSamplesPerSec,w->nChannels,16) ||
     w->wBitsPerSample!=16 || (w->nBlockAlign!=0 && w->nBlockAlign!=1 && w->nBlockAlign!=w->nChannels*2) ||
     size_t(mt->FormatLength())<sizeof(WAVEFORMATEX)+size_t(w->cbSize) || w->cbSize<8)
   return VFW_E_TYPE_NOT_ACCEPTED;
  f.rate=w->nSamplesPerSec; f.ch=w->nChannels; f.tag=w->wFormatTag; f.avg=w->nAvgBytesPerSec;
  f.extra.assign(mt->Format()+sizeof(WAVEFORMATEX),mt->Format()+sizeof(WAVEFORMATEX)+w->cbSize);
  if(!f.avg) return VFW_E_TYPE_NOT_ACCEPTED;
  const Mode* mode=find_mode(uint16_t(f.tag));
  if(mode && mode->number==3) {
   try {
    const uint32_t profile_avg=mode3_profile_average_bytes_per_second(
        f.avg,f.extra.data(),f.extra.size());
    return quality_index(f.rate,f.ch,profile_avg)>=0
        ? S_OK : VFW_E_TYPE_NOT_ACCEPTED;
   } catch(...) { return VFW_E_TYPE_NOT_ACCEPTED; }
  }
  // Modes 1/2 carry their decoding headers in-band or in WAVEFORMATEX extra
  // data; nAvgBytesPerSec is now solely the VBR container byte clock.
  return S_OK;
 }
public:
 LegacyVorbisFilter(LPUNKNOWN pUnk,HRESULT* phr):CTransformFilter(kFilterName,pUnk,CLSID_LegacyVorbisDirectShowDecoder){if(phr)*phr=S_OK;}
 HRESULT CheckInputType(const CMediaType* mt) override { Format f; return ReadInputFormat(mt,f); }
 HRESULT GetMediaType(int pos,CMediaType* mt) override {
  if(pos<0)return E_INVALIDARG; if(pos>0)return VFW_S_NO_MORE_ITEMS;
  if(!m_pInput || !m_pInput->IsConnected())return E_UNEXPECTED;
  Format f; HRESULT hr=ReadInputFormat(&m_pInput->CurrentMediaType(),f); if(FAILED(hr))return hr;
  WAVEFORMATEX w{}; w.wFormatTag=WAVE_FORMAT_PCM; w.nChannels=WORD(f.ch);
  w.nSamplesPerSec=f.rate; w.wBitsPerSample=16; w.nBlockAlign=WORD(f.ch*2);
  w.nAvgBytesPerSec=f.rate*f.ch*2; w.cbSize=0;
  mt->SetType(&MEDIATYPE_Audio); mt->SetSubtype(&MEDIASUBTYPE_PCM);
  mt->SetFormatType(&FORMAT_WaveFormatEx); mt->SetTemporalCompression(FALSE);
  // Set the format block first, then set lSampleSize explicitly. Some
  // BaseClasses CMediaType implementations reset sample-size metadata when
  // SetFormat is called; PCM must advertise one complete block (nBlockAlign).
  hr=mt->SetFormat(reinterpret_cast<BYTE*>(&w),sizeof(w));
  if(FAILED(hr)) return hr;
  mt->SetSampleSize(w.nBlockAlign);
  return S_OK;
 }
 HRESULT CheckTransform(const CMediaType* in,const CMediaType* out) override {
  Format f; HRESULT hr=ReadInputFormat(in,f); if(FAILED(hr))return hr;
  if(*out->Type()!=MEDIATYPE_Audio || *out->Subtype()!=MEDIASUBTYPE_PCM ||
     *out->FormatType()!=FORMAT_WaveFormatEx || out->FormatLength()<sizeof(WAVEFORMATEX))
   return VFW_E_TYPE_NOT_ACCEPTED;
  const auto* w=reinterpret_cast<const WAVEFORMATEX*>(out->Format());
  return w->wFormatTag==WAVE_FORMAT_PCM && w->wBitsPerSample==16 &&
    w->cbSize==0 && w->nChannels==f.ch && w->nSamplesPerSec==f.rate &&
    w->nBlockAlign==f.ch*2 && w->nAvgBytesPerSec==f.rate*f.ch*2
    ? S_OK : VFW_E_TYPE_NOT_ACCEPTED;
 }
 HRESULT DecideBufferSize(IMemAllocator* alloc,ALLOCATOR_PROPERTIES* props) override {
  if(!alloc||!props)return E_POINTER;
  auto* w=reinterpret_cast<WAVEFORMATEX*>(m_pOutput->CurrentMediaType().Format()); if(!w)return E_UNEXPECTED;
  props->cBuffers=4; props->cbBuffer=std::max<LONG>(props->cbBuffer,std::max<LONG>(1024*1024,LONG(w->nAvgBytesPerSec*4)));
  props->cbAlign=w->nBlockAlign; props->cbPrefix=0;
  ALLOCATOR_PROPERTIES actual{}; HRESULT hr=alloc->SetProperties(props,&actual);
  if(FAILED(hr))return hr;
  return actual.cbBuffer>=props->cbBuffer && actual.cBuffers>=props->cBuffers ? S_OK : E_FAIL;
 }
 HRESULT SetMediaType(PIN_DIRECTION direction,const CMediaType* mt) override {
  Format f;
  if(direction==PINDIR_INPUT) {
   HRESULT hr=ReadInputFormat(mt,f); if(FAILED(hr))return hr;
  }
  HRESULT hr=CTransformFilter::SetMediaType(direction,mt); if(FAILED(hr))return hr;
  if(direction==PINDIR_INPUT) {
  input_=std::move(f); decoder_.reset(); format_ready_=false; seek_preroll_=false;
  stream_origin_valid_=false; last_output_end_valid_=false;
  first_input_time_valid_=false; segment_origin_logged_=false;
 }
  return S_OK;
 }
 HRESULT StartStreaming() override {
  // Stop/Run does not imply a seek. Keep the Ogg packet and Vorbis overlap
  // state so a graph resumed at its current source position can continue.
  return CTransformFilter::StartStreaming();
 }
 HRESULT StopStreaming() override {
  // Do not rewind or destroy decoder state here. DirectShow Stop changes the
  // graph state; it does not itself move the source stream position.
  return CTransformFilter::StopStreaming();
 }
 HRESULT NewSegment(REFERENCE_TIME start,REFERENCE_TIME stop,double rate) override {
  // AVI Splitter can send NewSegment both for a real seek and for Stop/Run
  // resume. Preserve Vorbis overlap state when the new segment begins at the
  // last decoded PCM boundary; resetting there drops one overlap block.
  constexpr REFERENCE_TIME resume_tolerance=500000; // 50 ms
  const REFERENCE_TIME delta=start>=last_output_end_time_
    ? start-last_output_end_time_ : last_output_end_time_-start;
  const bool resume=decoder_ && stream_origin_valid_ && last_output_end_valid_ &&
    delta<=resume_tolerance;
  if(decoder_) {
   if(resume) {
    decoder_->resume_from_segment();
   } else {
#if defined(OVCM_ASC_S_VARIANT)
    // ASC_S models ACM_STREAMCONVERTF_START at a new seek segment. Modes 2/3
    // carry setup headers out-of-band, so their decoder can be reconstructed
    // lazily from WAVEFORMATEX. Mode 1 carries headers only in the original
    // Ogg stream; retain that parsed setup and reinitialize its transport and
    // synthesis state in place rather than losing the headers at a random seek.
    if(input_.tag==0x674f || input_.tag==0x676f) {
     try { decoder_->reset_for_seek(start>0); }
     catch(...) { decoder_.reset(); format_ready_=false; return VFW_E_INVALID_FILE_FORMAT; }
    } else {
     decoder_.reset();
     format_ready_=false;
    }
#else
    try { decoder_->reset_for_seek(start>0); }
    catch(...) { decoder_.reset(); format_ready_=false; return VFW_E_INVALID_FILE_FORMAT; }
#endif
   }
  } else format_ready_=false;
  if(!resume) last_output_end_valid_=false;
  pending_discontinuity_=true;
  first_input_time_valid_=false;
  segment_origin_logged_=false;
  segment_input_count_=0;
  seek_preroll_=(!resume && start>0);
  if(resume) std::fprintf(stderr,"OVCM NewSegment resume tag=0x%04x start=%lld last_end=%lld delta=%lld\n",unsigned(input_.tag),static_cast<long long>(start),static_cast<long long>(last_output_end_time_),static_cast<long long>(delta));
  if(stop!=0x7fffffffffffffffLL) std::fprintf(stderr,"OVCM NewSegment tag=0x%04x start=%lld stop=%lld rate=%.6f preroll=%d origin_valid=%d origin=%lld\n",unsigned(input_.tag),static_cast<long long>(start),static_cast<long long>(stop),rate,seek_preroll_?1:0,stream_origin_valid_?1:0,static_cast<long long>(stream_origin_));
  segment_start_=start;
  segment_stop_=stop;
  segment_rate_=(rate>0.0 && std::isfinite(rate)) ? rate : 1.0;
  return CTransformFilter::NewSegment(start,stop,rate);
 }
 HRESULT BeginFlush() override {
  // BeginFlush is a transport barrier, not a codec-format reset. NewSegment
  // decides whether the segment is a seek or resume; a sample discontinuity
   // alone only marks output and must not reset Vorbis overlap state.
  pending_discontinuity_=true;
  first_input_time_valid_=false;
  return CTransformFilter::BeginFlush();
 }
 HRESULT Transform(IMediaSample* in,IMediaSample* out) override {
  if(!in||!out)return E_POINTER;
  if(!format_ready_) {
   HRESULT hr=ReadInputFormat(&m_pInput->CurrentMediaType(),input_); if(FAILED(hr))return hr;
   try {const Mode* mode=find_mode(uint16_t(input_.tag));
    Bytes hdr=decoder_headers(*mode,input_.rate,input_.ch,input_.avg,input_.extra.data(),input_.extra.size());
    decoder_=std::make_unique<Decoder>(input_.rate,input_.ch,hdr);
    // The constructor consumes only authoritative in-band or format headers.
    // Mode 1 therefore requires the source to provide BOS before audio.
    decoder_->reset_for_seek(seek_preroll_);
   } catch(...) {return VFW_E_INVALID_FILE_FORMAT;}
   format_ready_=true;
  }
  BYTE *src=nullptr,*dst=nullptr; HRESULT hr=in->GetPointer(&src); if(FAILED(hr))return hr;
  hr=out->GetPointer(&dst); if(FAILED(hr))return hr;
  LONG n=in->GetActualDataLength(); if(n<0)return E_INVALIDARG;
  if(input_.tag==0x674f || input_.tag==0x676f) {
   ++mode1_input_sample_count_;
   if(mode1_input_sample_count_<=8) {
    const size_t length=static_cast<size_t>(n);
    const size_t prefix=std::min<size_t>(length,24);
    std::fprintf(stderr,"OVCM MODE1 INPUT tag=0x%04x sample=%llu bytes=%ld prefix=",
     unsigned(input_.tag),static_cast<unsigned long long>(mode1_input_sample_count_),static_cast<long>(n));
    for(size_t i=0;i<prefix;++i) std::fprintf(stderr,"%02x",unsigned(src[i]));
    unsigned pages=0,bos_pages=0;
    for(size_t i=0;i+4<=length;++i) {
     if(src[i]=='O' && src[i+1]=='g' && src[i+2]=='g' && src[i+3]=='S') {
      ++pages;
      if(i+27<=length) {
       const unsigned flags=src[i+5];
       const uint32_t sequence=uint32_t(src[i+18]) | (uint32_t(src[i+19])<<8) |
        (uint32_t(src[i+20])<<16) | (uint32_t(src[i+21])<<24);
       if(flags&0x02) ++bos_pages;
       std::fprintf(stderr," page_offset=%zu flags=0x%02x sequence=%lu",
        i,flags,static_cast<unsigned long>(sequence));
      } else std::fprintf(stderr," page_offset=%zu truncated_page_header",i);
     }
    }
    std::fprintf(stderr," ogg_signatures=%u bos_pages=%u discontinuity=%d\n",
     pages,bos_pages,in->IsDiscontinuity()==S_OK?1:0);
   }
  }
  try {
   if(in->IsDiscontinuity()==S_OK) {
    pending_discontinuity_=true;
    first_input_time_valid_=false;
    // A discontinuity flag alone is not a seek. NewSegment has already
    // decided whether to reset transport/synthesis state. AVI Splitter also
    // marks the first sample after Stop/Run discontinuous; resetting here
    // would discard the retained Vorbis overlap block.
   }
   // Remember the first compressed sample's segment-relative timestamp even
   // if that input does not yet complete a page or produce PCM.
   if(!first_input_time_valid_) {
    REFERENCE_TIME input_start=0,input_stop=0;
    first_input_time_=SUCCEEDED(in->GetTime(&input_start,&input_stop)) ? input_start : 0;
    first_input_time_valid_=true;
   }
   Bytes pcm;
   try { pcm=decoder_->push(src,size_t(n)); }
   catch(...) {
    if(input_.tag==0x674f || input_.tag==0x676f)
     std::fprintf(stderr,"OVCM MODE1 DECODE REJECT tag=0x%04x sample=%llu\n",
      unsigned(input_.tag),static_cast<unsigned long long>(mode1_input_sample_count_));
    throw;
   }
   if(segment_start_==0 && segment_stop_<=60000000) {
    ++segment_input_count_;
    if(segment_input_count_<=5 || segment_input_count_%32==0) {
     REFERENCE_TIME sample_start=0,sample_stop=0;
     HRESULT sample_time_hr=in->GetTime(&sample_start,&sample_stop);
     std::fprintf(stderr,"OVCM segment input tag=0x%04x n=%llu time_hr=0x%08lx start=%lld stop=%lld bytes=%ld pcm_bytes=%zu pcm_start=%lld discontinuity=%d\n",
      unsigned(input_.tag),static_cast<unsigned long long>(segment_input_count_),
      static_cast<unsigned long>(sample_time_hr),static_cast<long long>(sample_start),
      static_cast<long long>(sample_stop),static_cast<long>(n),pcm.size(),
      static_cast<long long>(decoder_->last_pcm_start_sample()),in->IsDiscontinuity()==S_OK?1:0);
    }
   }
   if(pcm.empty()) return S_FALSE;
   const size_t block_align=size_t(input_.ch)*2u;
   if(pcm.size()%block_align) return VFW_E_INVALID_FILE_FORMAT;
   ogg_int64_t pcm_start_sample=decoder_->last_pcm_start_sample();
   if(pcm_start_sample<0) return VFW_E_INVALID_FILE_FORMAT;
   uint64_t frames=pcm.size()/block_align;
   if(!stream_origin_valid_) {
    const long double sample_ticks=static_cast<long double>(pcm_start_sample)*10000000.0L/
      static_cast<long double>(input_.rate);
    const long double origin=static_cast<long double>(segment_start_)+
      static_cast<long double>(first_input_time_)-sample_ticks;
    stream_origin_=static_cast<REFERENCE_TIME>(origin+0.5L);
    stream_origin_valid_=true;
   }
   if(segment_stop_!=0x7fffffffffffffffLL && !segment_origin_logged_) {
    const long double stop_value=(static_cast<long double>(segment_stop_)-
      static_cast<long double>(stream_origin_))*static_cast<long double>(input_.rate)/10000000.0L;
    const ogg_int64_t stop_sample=static_cast<ogg_int64_t>(std::max(0.0L,std::ceil(stop_value)));
    std::fprintf(stderr,"OVCM segment map tag=0x%04x segment_start=%lld segment_stop=%lld first_input=%lld pcm_start=%lld stream_origin=%lld stop_sample=%lld rate=%u\n",
      unsigned(input_.tag),static_cast<long long>(segment_start_),static_cast<long long>(segment_stop_),
      static_cast<long long>(first_input_time_),static_cast<long long>(pcm_start_sample),
      static_cast<long long>(stream_origin_),static_cast<long long>(stop_sample),unsigned(input_.rate));
    segment_origin_logged_=true;
   }
   // A seek can begin on an earlier Ogg page than the requested media time.
   // Discard decoded PCM before the segment boundary using the absolute
   // Vorbis granule/sample position, not the compressed byte-rate estimate.
   const long double target_value=(static_cast<long double>(segment_start_)-
      static_cast<long double>(stream_origin_))*static_cast<long double>(input_.rate)/10000000.0L;
   const ogg_int64_t target_sample=static_cast<ogg_int64_t>(std::ceil(target_value));
   if(pcm_start_sample<target_sample) {
    const uint64_t skip=static_cast<uint64_t>(std::min<ogg_int64_t>(
      target_sample-pcm_start_sample,static_cast<ogg_int64_t>(frames)));
    pcm.erase(pcm.begin(),pcm.begin()+static_cast<std::ptrdiff_t>(skip*block_align));
    pcm_start_sample+=static_cast<ogg_int64_t>(skip);
    frames-=skip;
    if(pcm.empty()) return S_FALSE;
   }
   // The segment stop is a hard upper bound for PCM delivery. AVI sources
   // can supply inaccurate compressed-sample timestamps for VBR audio, so
   // enforce the boundary using the decoded absolute Vorbis sample index.
   if(segment_stop_!=0x7fffffffffffffffLL) {
    const long double stop_value=(static_cast<long double>(segment_stop_)-
      static_cast<long double>(stream_origin_))*static_cast<long double>(input_.rate)/10000000.0L;
    const ogg_int64_t stop_sample=static_cast<ogg_int64_t>(std::max(0.0L,std::ceil(stop_value)));
    if(pcm_start_sample>=stop_sample) return S_FALSE;
    if(pcm_start_sample+static_cast<ogg_int64_t>(frames)>stop_sample) {
     frames=static_cast<uint64_t>(stop_sample-pcm_start_sample);
     pcm.resize(static_cast<size_t>(frames)*block_align);
    }
    if(pcm.empty()) return S_FALSE;
   }
   if(pcm.size()>size_t(out->GetSize()))return VFW_E_BUFFER_OVERFLOW;
   CopyMemory(dst,pcm.data(),pcm.size());
   hr=out->SetActualDataLength(LONG(pcm.size())); if(FAILED(hr))return hr;
   REFERENCE_TIME start=sample_time(pcm_start_sample);
   REFERENCE_TIME stop=sample_time(pcm_start_sample+static_cast<ogg_int64_t>(frames));
   hr=out->SetTime(&start,&stop); if(FAILED(hr))return hr;
   if(stream_origin_valid_) {
    const long double source_end=static_cast<long double>(stream_origin_)+
      static_cast<long double>(pcm_start_sample+static_cast<ogg_int64_t>(frames))*10000000.0L/
      static_cast<long double>(input_.rate);
    last_output_end_time_=static_cast<REFERENCE_TIME>(source_end+0.5L);
    last_output_end_valid_=true;
   }
   out->SetMediaTime(nullptr,nullptr);
   out->SetSyncPoint(TRUE);
   out->SetDiscontinuity(pending_discontinuity_ ? TRUE : FALSE);
   pending_discontinuity_=false;
   out->SetPreroll(in->IsPreroll()==S_OK); return S_OK;
  } catch(...) {return VFW_E_INVALID_FILE_FORMAT;}
 }
 HRESULT EndOfStream() override {
  if(segment_start_==0 && segment_stop_<=60000000) {
   std::fprintf(stderr,"OVCM segment EOS tag=0x%04x inputs=%llu first_input_valid=%d first_input=%lld origin_valid=%d origin=%lld last_pcm_start=%lld\n",
    unsigned(input_.tag),static_cast<unsigned long long>(segment_input_count_),
    first_input_time_valid_?1:0,static_cast<long long>(first_input_time_),
    stream_origin_valid_?1:0,static_cast<long long>(stream_origin_),
    static_cast<long long>(decoder_?decoder_->last_pcm_start_sample():-1));
  }
  // EOS is a graph-control event, not a decoder-validation result. Even if
  // the final compressed chunk is truncated or incomplete, suppressing EOS
  // here leaves the AVI graph running forever. Finalize best-effort, then
  // always propagate EOS downstream.
  if(decoder_){try{decoder_->finish();}catch(...){}}
  return CTransformFilter::EndOfStream();
 }
};
CUnknown* WINAPI CreateInstance(LPUNKNOWN pUnk,HRESULT* phr) {
 auto* p=new(std::nothrow) LegacyVorbisFilter(pUnk,phr); if(!p&&phr)*phr=E_OUTOFMEMORY; return p;
}
}
CFactoryTemplate g_Templates[]={{const_cast<LPWSTR>(kFilterName),&CLSID_LegacyVorbisDirectShowDecoder,CreateInstance,nullptr,const_cast<AMOVIESETUP_FILTER*>(&kSetup)}};
int g_cTemplates=sizeof(g_Templates)/sizeof(g_Templates[0]);
