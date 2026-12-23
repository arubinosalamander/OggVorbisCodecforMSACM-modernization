#include <streams.h>
#include <initguid.h>
#include <mmreg.h>
#include "wave_format.h"
#include <memory>
#include <new>
#include <algorithm>
#include <utility>

using namespace vorbis_mf;
DEFINE_GUID(CLSID_LegacyVorbisDirectShowDecoder,0x8c6c71a1,0x9c7b,0x4f2a,0x91,0x5d,0x36,0x6a,0x2f,0x70,0x43,0x11);
namespace {
const WCHAR kFilterName[]=L"Legacy Vorbis ACM WAVE Decoder";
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
 REFERENCE_TIME segment_start_=0;
 double segment_rate_=1.0;
 uint64_t pcm_frames_=0;
 bool pending_discontinuity_=true;
 bool pcm_clock_started_=false;
 REFERENCE_TIME frame_time(uint64_t frames) const {
  const long double ticks=static_cast<long double>(frames)*10000000.0L/
    static_cast<long double>(input_.rate)/static_cast<long double>(segment_rate_);
  return segment_start_+static_cast<REFERENCE_TIME>(ticks+0.5L);
 }
 HRESULT ReadInputFormat(const CMediaType* mt,Format& f) {
  if(!mt || *mt->Type()!=MEDIATYPE_Audio || *mt->FormatType()!=FORMAT_WaveFormatEx ||
     mt->FormatLength()<sizeof(WAVEFORMATEX)) return VFW_E_TYPE_NOT_ACCEPTED;
  const auto* w=reinterpret_cast<const WAVEFORMATEX*>(mt->Format());
  if(!w || !find_mode(w->wFormatTag) || !valid_pcm(w->nSamplesPerSec,w->nChannels,16) ||
     w->wBitsPerSample!=16 || w->nBlockAlign!=1 ||
     size_t(mt->FormatLength())<sizeof(WAVEFORMATEX)+size_t(w->cbSize) || w->cbSize<8)
   return VFW_E_TYPE_NOT_ACCEPTED;
  f.rate=w->nSamplesPerSec; f.ch=w->nChannels; f.tag=w->wFormatTag; f.avg=w->nAvgBytesPerSec;
  f.extra.assign(mt->Format()+sizeof(WAVEFORMATEX),mt->Format()+sizeof(WAVEFORMATEX)+w->cbSize);
  return quality_index(f.rate,f.ch,f.avg)>=0 ? S_OK : VFW_E_TYPE_NOT_ACCEPTED;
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
  if(direction==PINDIR_INPUT) { input_=std::move(f); decoder_.reset(); format_ready_=false; }
  return S_OK;
 }
 HRESULT StartStreaming() override {
  decoder_.reset(); format_ready_=false; pcm_frames_=0; pending_discontinuity_=true; pcm_clock_started_=false;
  return CTransformFilter::StartStreaming();
 }
 HRESULT StopStreaming() override {
  decoder_.reset(); format_ready_=false; pcm_frames_=0; pending_discontinuity_=true; pcm_clock_started_=false;
  return CTransformFilter::StopStreaming();
 }
 HRESULT NewSegment(REFERENCE_TIME start,REFERENCE_TIME stop,double rate) override {
  decoder_.reset(); format_ready_=false; pcm_frames_=0; pending_discontinuity_=true; pcm_clock_started_=false;
  segment_start_=start;
  segment_rate_=(rate>0.0 && std::isfinite(rate)) ? rate : 1.0;
  return CTransformFilter::NewSegment(start,stop,rate);
 }
 HRESULT BeginFlush() override {
  decoder_.reset(); format_ready_=false; pending_discontinuity_=true; pcm_clock_started_=false;
  return CTransformFilter::BeginFlush();
 }
 HRESULT Transform(IMediaSample* in,IMediaSample* out) override {
  if(!in||!out)return E_POINTER;
  if(!format_ready_) {
   HRESULT hr=ReadInputFormat(&m_pInput->CurrentMediaType(),input_); if(FAILED(hr))return hr;
   try {const Mode* mode=find_mode(uint16_t(input_.tag));
    Bytes hdr=decoder_headers(*mode,input_.rate,input_.ch,input_.avg,input_.extra.data(),input_.extra.size());
    decoder_=std::make_unique<Decoder>(input_.rate,input_.ch,hdr);
    // The constructor consumes the synthetic/fixed Vorbis headers. Start
    // the media segment with fresh Ogg page tracking so the first source
    // page may be either BOS (normal playback) or a later page (seek).
    decoder_->reset_for_seek();
   } catch(...) {return VFW_E_INVALID_FILE_FORMAT;}
   format_ready_=true;
  }
  BYTE *src=nullptr,*dst=nullptr; HRESULT hr=in->GetPointer(&src); if(FAILED(hr))return hr;
  hr=out->GetPointer(&dst); if(FAILED(hr))return hr;
  LONG n=in->GetActualDataLength(); if(n<0)return E_INVALIDARG;
  try {
   if(in->IsDiscontinuity()==S_OK) {
    pending_discontinuity_=true;
    // If the source supplies a timestamp with the discontinuity, use it
    // as the PCM clock origin (NewSegment normally supplies the same time).
    REFERENCE_TIME input_start=0,input_stop=0;
    if(SUCCEEDED(in->GetTime(&input_start,&input_stop))) {
     segment_start_=input_start;
     pcm_frames_=0;
     pcm_clock_started_=true;
    }
    // NewSegment/flush can restart the source at an arbitrary Ogg page.
    // Rebase libogg's page and packet sequence tracking while retaining the
    // fixed Vorbis headers and initialized synthesis configuration.
    decoder_->reset_for_seek();
   }
   // Anchor the PCM clock on the first compressed input sample, not the
   // first sample that happens to produce PCM. Vorbis overlap means the
   // first packet may legitimately produce no output; using the next input
   // timestamp would shift the whole decoded segment by one input buffer.
   if(!pcm_clock_started_) {
    REFERENCE_TIME input_start=0,input_stop=0;
    if(SUCCEEDED(in->GetTime(&input_start,&input_stop))) segment_start_=input_start;
    pcm_frames_=0;
    pcm_clock_started_=true;
   }
   Bytes pcm=decoder_->push(src,size_t(n));
   if(pcm.empty()) {
    // CTransformFilter::Receive treats S_FALSE from Transform as a request
    // for the upstream pin to stop sending samples. No PCM yet is normal
    // while Ogg pages/Vorbis overlap data are accumulating; emit an empty
    // sample successfully so the stream continues.
    hr=out->SetActualDataLength(0); if(FAILED(hr))return hr;
    hr=out->SetTime(nullptr,nullptr); if(FAILED(hr))return hr;
    out->SetMediaTime(nullptr,nullptr);
    out->SetSyncPoint(FALSE);
    out->SetDiscontinuity(FALSE);
    out->SetPreroll(in->IsPreroll()==S_OK);
    return S_OK;
   }
   if(pcm.size()>size_t(out->GetSize()))return VFW_E_BUFFER_OVERFLOW;
   CopyMemory(dst,pcm.data(),pcm.size());
   hr=out->SetActualDataLength(LONG(pcm.size())); if(FAILED(hr))return hr;
   // Compressed input sample boundaries are not PCM output boundaries.
   // Timestamp decoded frames from the segment clock instead of copying the
   // compressed packet's time range onto a variable-sized PCM buffer.
   if(!pcm.empty()) {
    const uint64_t frames=pcm.size()/(size_t(input_.ch)*2u);
    if(pcm.size()%(size_t(input_.ch)*2u)) return VFW_E_INVALID_FILE_FORMAT;
    // pcm_clock_started_ was anchored before decoding, including when the
    // first packet produced no PCM because Vorbis needs overlap context.
    REFERENCE_TIME start=frame_time(pcm_frames_);
    REFERENCE_TIME stop=frame_time(pcm_frames_+frames);
    hr=out->SetTime(&start,&stop); if(FAILED(hr))return hr;
    pcm_frames_+=frames;
   }
   out->SetMediaTime(nullptr,nullptr);
   out->SetSyncPoint(TRUE);
   out->SetDiscontinuity(pending_discontinuity_ ? TRUE : FALSE);
   pending_discontinuity_=false;
   out->SetPreroll(in->IsPreroll()==S_OK); return S_OK;
  } catch(...) {return VFW_E_INVALID_FILE_FORMAT;}
 }
 HRESULT EndOfStream() override {
  if(decoder_){try{decoder_->finish();}catch(...){return VFW_E_INVALID_FILE_FORMAT;}}
  return CTransformFilter::EndOfStream();
 }
};
CUnknown* WINAPI CreateInstance(LPUNKNOWN pUnk,HRESULT* phr) {
 auto* p=new(std::nothrow) LegacyVorbisFilter(pUnk,phr); if(!p&&phr)*phr=E_OUTOFMEMORY; return p;
}
}
CFactoryTemplate g_Templates[]={{const_cast<LPWSTR>(kFilterName),&CLSID_LegacyVorbisDirectShowDecoder,CreateInstance,nullptr,const_cast<AMOVIESETUP_FILTER*>(&kSetup)}};
int g_cTemplates=sizeof(g_Templates)/sizeof(g_Templates[0]);
