#pragma once
#include "mft.h"
#include "wave_format.h"
#include <wrl/client.h>
#include <memory>
#include <limits>
using Microsoft::WRL::ComPtr;
namespace vorbis_mf {
inline HRESULT read_type(IMFMediaType* t,bool compressed,Format& f) {
 if(!t) return E_POINTER;
 GUID major{},sub{}; UINT32 bits=0,align=0;
 if(FAILED(t->GetGUID(MF_MT_MAJOR_TYPE,&major)) || major!=MFMediaType_Audio ||
    FAILED(t->GetGUID(MF_MT_SUBTYPE,&sub)) ||
    FAILED(t->GetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND,&f.rate)) ||
    FAILED(t->GetUINT32(MF_MT_AUDIO_NUM_CHANNELS,&f.ch)) ||
    FAILED(t->GetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE,&bits)) ||
    !valid_pcm(f.rate,f.ch,bits)) return MF_E_INVALIDMEDIATYPE;
 if(!compressed) {
  if(sub!=MFAudioFormat_PCM) return MF_E_INVALIDMEDIATYPE;
  f.tag=1; f.avg=f.rate*f.ch*2; return S_OK;
 }
 f.tag=sub.Data1;
 const Mode* mode=find_mode(uint16_t(f.tag));
 if(sub!=wave_subtype(f.tag) || !mode || f.tag>65535 ||
    FAILED(t->GetUINT32(MF_MT_AUDIO_AVG_BYTES_PER_SECOND,&f.avg)) || !f.avg)
  return MF_E_INVALIDMEDIATYPE;
 UINT32 n=0;
 if(SUCCEEDED(t->GetBlobSize(MF_MT_USER_DATA,&n))) {
  f.extra.resize(n);
  if(n && FAILED(t->GetBlob(MF_MT_USER_DATA,f.extra.data(),n,nullptr))) return MF_E_INVALIDMEDIATYPE;
 }
 if(f.extra.size()<8 || (mode->number==2 && f.extra.size()==8))
  return MF_E_INVALIDMEDIATYPE;
 if(mode->number==3) {
  try {
   const uint32_t profile_avg=mode3_profile_average_bytes_per_second(
       f.avg,f.extra.data(),f.extra.size());
   if(quality_index(f.rate,f.ch,profile_avg)<0) return MF_E_INVALIDMEDIATYPE;
  } catch(...) { return MF_E_INVALIDMEDIATYPE; }
 }
 return S_OK;
}
inline HRESULT make_type(const Format& f,bool compressed,IMFMediaType** out) {
 if(!out) return E_POINTER; *out=nullptr;
 ComPtr<IMFMediaType> t; HRESULT h=MFCreateMediaType(&t); if(FAILED(h)) return h;
 GUID sub=compressed?wave_subtype(f.tag):MFAudioFormat_PCM;
 if(FAILED(h=t->SetGUID(MF_MT_MAJOR_TYPE,MFMediaType_Audio)) ||
    FAILED(h=t->SetGUID(MF_MT_SUBTYPE,sub)) ||
    FAILED(h=t->SetUINT32(MF_MT_AUDIO_NUM_CHANNELS,f.ch)) ||
    FAILED(h=t->SetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND,f.rate)) ||
    FAILED(h=t->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE,16)) ||
    FAILED(h=t->SetUINT32(MF_MT_AUDIO_BLOCK_ALIGNMENT,compressed?1:f.ch*2)) ||
    FAILED(h=t->SetUINT32(MF_MT_AUDIO_AVG_BYTES_PER_SECOND,compressed?f.avg:f.rate*f.ch*2))) return h;
 if(compressed && !f.extra.empty() &&
    FAILED(h=t->SetBlob(MF_MT_USER_DATA,f.extra.data(),UINT32(f.extra.size())))) return h;
 *out=t.Detach(); return S_OK;
}
class Transform final : public IMFTransform {
 LONG refs=1;
 bool encode,draining=false,discontinuity=true;
 ComPtr<IMFMediaType> in,out,final_out;
 std::unique_ptr<Encoder> enc;
 std::unique_ptr<Decoder> dec;
 Bytes pending,partial;
 LONGLONG next_time=0;
 uint64_t frames=0,compressed_bytes=0;
 HRESULT clone_type(IMFMediaType* source,ComPtr<IMFMediaType>& target) {
  if(!source) { target.Reset(); return S_OK; }
  ComPtr<IMFMediaType> copy;
  HRESULT h=MFCreateMediaType(&copy); if(FAILED(h)) return h;
  h=source->CopyAllItems(copy.Get()); if(FAILED(h)) return h;
  target=copy;
  return S_OK;
 }
 Format src{},dst{};
 void reset() { enc.reset(); dec.reset(); pending.clear(); partial.clear(); draining=false; discontinuity=true; frames=0; compressed_bytes=0; next_time=0; }
 void reset_final_output_type() { if(encode && out) clone_type(out.Get(),final_out); }
 HRESULT init() {
  if(enc || dec) return S_OK;
  if(!in || !out) return MF_E_TRANSFORM_TYPE_NOT_SET;
  if(encode) {
   HRESULT clone_status=clone_type(out.Get(),final_out);
   if(FAILED(clone_status)) return clone_status;
  }
  try {
   HRESULT h=read_type(in.Get(),!encode,src); if(FAILED(h)) return h;
   h=read_type(out.Get(),encode,dst); if(FAILED(h)) return h;
   if(src.rate!=dst.rate || src.ch!=dst.ch) return MF_E_INVALIDMEDIATYPE;
   const Format& c=encode?dst:src;
   Mode m=*find_mode(uint16_t(c.tag));
   if(encode) {
    const uint32_t profile_avg=m.number==3
        ? mode3_profile_average_bytes_per_second(c.avg,c.extra.data(),c.extra.size())
        : c.avg;
    enc=std::make_unique<Encoder>(c.rate,c.ch,profile_avg,m);
   }
   else {
    Bytes hdr=decoder_headers(m,c.rate,c.ch,c.avg,c.extra.data(),c.extra.size());
    dec=std::make_unique<Decoder>(c.rate,c.ch,hdr);
   }
   return S_OK;
  } catch(...) { return MF_E_INVALIDMEDIATYPE; }
 }
 HRESULT finalize_output_rate() {
  if(!encode || !frames || !compressed_bytes || !dst.rate || !final_out) return S_OK;
  if(compressed_bytes>UINT64_MAX/dst.rate) return E_OUTOFMEMORY;
  const uint64_t numerator=compressed_bytes*dst.rate;
  const uint64_t average=numerator/frames+(numerator%frames!=0);
  if(!average || average>UINT32_MAX) return MF_E_INVALIDMEDIATYPE;
  return final_out->SetUINT32(MF_MT_AUDIO_AVG_BYTES_PER_SECOND,UINT32(average));
 }
 HRESULT set(bool input,IMFMediaType* t,DWORD flags) {
  if(flags & ~MFT_SET_TYPE_TEST_ONLY) return E_INVALIDARG;
  if(!pending.empty() || enc || dec) return MF_E_TRANSFORM_CANNOT_CHANGE_MEDIATYPE_WHILE_PROCESSING;
  Format f; HRESULT h=S_OK;
  if(t && FAILED(h=read_type(t,input?!encode:encode,f))) return h;
  auto other=input?out:in;
  if(t && other) {
   Format g; h=read_type(other.Get(),input?encode:!encode,g);
   if(FAILED(h) || f.rate!=g.rate || f.ch!=g.ch) return MF_E_INVALIDMEDIATYPE;
  }
  if(!(flags&MFT_SET_TYPE_TEST_ONLY)) {
   if(input) in=t;
   else if(!t) { out.Reset(); final_out.Reset(); }
   else {
    if(FAILED(h=clone_type(t,out))) return h;
    if(FAILED(h=clone_type(out.Get(),final_out))) return h;
   }
  }
  return S_OK;
 }
public:
 explicit Transform(bool e):encode(e){}
 STDMETHODIMP QueryInterface(REFIID id,void** p) override {
  if(!p) return E_POINTER; *p=nullptr;
  if(id==__uuidof(IUnknown)||id==__uuidof(IMFTransform)) { *p=static_cast<IMFTransform*>(this); AddRef(); return S_OK; }
  return E_NOINTERFACE;
 }
 STDMETHODIMP_(ULONG) AddRef() override { return InterlockedIncrement(&refs); }
 STDMETHODIMP_(ULONG) Release() override { ULONG n=InterlockedDecrement(&refs); if(!n) delete this; return n; }
 STDMETHODIMP GetStreamLimits(DWORD* a,DWORD* b,DWORD* c,DWORD* d) override {
  if(!a||!b||!c||!d) return E_POINTER; *a=*b=*c=*d=1; return S_OK;
 }
 STDMETHODIMP GetStreamCount(DWORD* a,DWORD* b) override {
  if(!a||!b) return E_POINTER; *a=*b=1; return S_OK;
 }
 STDMETHODIMP GetStreamIDs(DWORD,DWORD*,DWORD,DWORD*) override { return E_NOTIMPL; }
 STDMETHODIMP GetInputStreamInfo(DWORD id,MFT_INPUT_STREAM_INFO* p) override {
  if(id) return MF_E_INVALIDSTREAMNUMBER; if(!p) return E_POINTER;
  *p={}; p->dwFlags=MFT_INPUT_STREAM_WHOLE_SAMPLES; p->cbSize=1; return S_OK;
 }
 STDMETHODIMP GetOutputStreamInfo(DWORD id,MFT_OUTPUT_STREAM_INFO* p) override {
  if(id) return MF_E_INVALIDSTREAMNUMBER; if(!p) return E_POINTER;
  *p={}; p->dwFlags=MFT_OUTPUT_STREAM_WHOLE_SAMPLES|MFT_OUTPUT_STREAM_PROVIDES_SAMPLES; return S_OK;
 }
 STDMETHODIMP GetAttributes(IMFAttributes** p) override { if(p)*p=nullptr; return E_NOTIMPL; }
 STDMETHODIMP GetInputStreamAttributes(DWORD,IMFAttributes** p) override { if(p)*p=nullptr; return E_NOTIMPL; }
 STDMETHODIMP GetOutputStreamAttributes(DWORD,IMFAttributes** p) override { if(p)*p=nullptr; return E_NOTIMPL; }
 STDMETHODIMP DeleteInputStream(DWORD) override { return E_NOTIMPL; }
 STDMETHODIMP AddInputStreams(DWORD,DWORD*) override { return E_NOTIMPL; }
 HRESULT available(bool input,DWORD id,DWORD index,IMFMediaType** p) {
  if(id) return MF_E_INVALIDSTREAMNUMBER; if(!p) return E_POINTER; *p=nullptr;
  bool compressed=input?!encode:encode;
  auto other=input?out:in;
  Format f; f.rate=44100; f.ch=2;
  if(other) {
   Format g; HRESULT h=read_type(other.Get(),input?encode:!encode,g); if(FAILED(h)) return h;
   f.rate=g.rate; f.ch=g.ch;
  }
  if(compressed) {
   if(index>=66) return MF_E_NO_MORE_TYPES;
   Mode m=modes[index/11]; f.tag=m.tag;
   f.avg=bytes_per_sec[row(f.rate,f.ch)][index%11];
   try { f.extra=make_extra(m,f.rate,f.ch,f.avg); } catch(...) { return E_FAIL; }
  } else {
   if(index>=8) return MF_E_NO_MORE_TYPES;
   if(other && index) return MF_E_NO_MORE_TYPES;
   if(!other) { f.rate=rates[index/2]; f.ch=index%2?1:2; }
  }
  return make_type(f,compressed,p);
 }
 STDMETHODIMP GetInputAvailableType(DWORD id,DWORD i,IMFMediaType** p) override { return available(true,id,i,p); }
 STDMETHODIMP GetOutputAvailableType(DWORD id,DWORD i,IMFMediaType** p) override { return available(false,id,i,p); }
 STDMETHODIMP SetInputType(DWORD id,IMFMediaType* t,DWORD f) override { return id?MF_E_INVALIDSTREAMNUMBER:set(true,t,f); }
 STDMETHODIMP SetOutputType(DWORD id,IMFMediaType* t,DWORD f) override { return id?MF_E_INVALIDSTREAMNUMBER:set(false,t,f); }
 STDMETHODIMP GetInputCurrentType(DWORD id,IMFMediaType** p) override {
  if(id) return MF_E_INVALIDSTREAMNUMBER; if(!p) return E_POINTER; *p=nullptr;
  return in?in.CopyTo(p):MF_E_TRANSFORM_TYPE_NOT_SET;
 }
 STDMETHODIMP GetOutputCurrentType(DWORD id,IMFMediaType** p) override {
  if(id) return MF_E_INVALIDSTREAMNUMBER; if(!p) return E_POINTER; *p=nullptr;
  auto current=final_out?final_out:out;
  return current?current.CopyTo(p):MF_E_TRANSFORM_TYPE_NOT_SET;
 }
 STDMETHODIMP GetInputStatus(DWORD id,DWORD* p) override {
  if(id) return MF_E_INVALIDSTREAMNUMBER; if(!p) return E_POINTER;
  *p=in&&out&&!draining&&pending.empty()?MFT_INPUT_STATUS_ACCEPT_DATA:0; return S_OK;
 }
 STDMETHODIMP GetOutputStatus(DWORD* p) override { if(!p) return E_POINTER; *p=pending.empty()?0:MFT_OUTPUT_STATUS_SAMPLE_READY; return S_OK; }
 STDMETHODIMP SetOutputBounds(LONGLONG,LONGLONG) override { return E_NOTIMPL; }
 STDMETHODIMP ProcessEvent(DWORD,IMFMediaEvent*) override { return E_NOTIMPL; }
 STDMETHODIMP ProcessMessage(MFT_MESSAGE_TYPE msg,ULONG_PTR) override {
  switch(msg) {
   case MFT_MESSAGE_COMMAND_FLUSH: reset(); reset_final_output_type(); return S_OK;
   case MFT_MESSAGE_NOTIFY_BEGIN_STREAMING: case MFT_MESSAGE_NOTIFY_START_OF_STREAM: return S_OK;
   case MFT_MESSAGE_COMMAND_DRAIN:
    if(draining) return S_OK;
    if(!partial.empty()) return MF_E_INVALID_STREAM_DATA;
    if(enc) { try { Bytes tail=enc->push(nullptr,0,true); append(pending,tail.data(),tail.size()); Bytes pad=enc->pad_to_rate(src.avg,dst.avg,65536,true); append(pending,pad.data(),pad.size()); } catch(...) { return E_FAIL; } }
    if(dec) { try { dec->finish(); } catch(...) { return MF_E_INVALID_STREAM_DATA; } }
    draining=true;
    /* If the drain produced nothing, complete the reset immediately so the
       next ProcessInput is not rejected and does not hit an ended codec. */
    if(pending.empty()) {
     HRESULT h=finalize_output_rate(); if(FAILED(h)) return h;
     enc.reset();
     dec.reset();
     partial.clear();
     frames=0;
     compressed_bytes=0;
     discontinuity=true;
     draining=false;
    }
    return S_OK;
   case MFT_MESSAGE_NOTIFY_END_STREAMING: reset(); return S_OK;
   default: return S_OK;
  }
 }
 STDMETHODIMP ProcessInput(DWORD id,IMFSample* sample,DWORD flags) override {
  if(id) return MF_E_INVALIDSTREAMNUMBER; if(!sample) return E_POINTER; if(flags) return E_INVALIDARG;
  if(draining || !pending.empty()) return MF_E_NOTACCEPTING;
  HRESULT h=init(); if(FAILED(h)) return h;
  ComPtr<IMFMediaBuffer> b; if(FAILED(h=sample->ConvertToContiguousBuffer(&b))) return h;
  BYTE* p=nullptr; DWORD len=0; if(FAILED(h=b->Lock(&p,nullptr,&len))) return h;
  try {
   if(discontinuity) { LONGLONG t=0; if(SUCCEEDED(sample->GetSampleTime(&t))) next_time=t; discontinuity=false; }
   if(encode) {
    append(partial,p,len); size_t unit=src.ch*2, n=partial.size()/unit*unit;
    if(n) { pending=enc->push(partial.data(),n);
     const Format& c=dst;
     Bytes pad=enc->pad_to_rate(src.avg,c.avg,65536,false);
     append(pending,pad.data(),pad.size()); partial.erase(partial.begin(),partial.begin()+n); }
   } else pending=dec->push(p,len);
  } catch(...) { b->Unlock(); return MF_E_INVALID_STREAM_DATA; }
  b->Unlock(); return S_OK;
 }
 STDMETHODIMP ProcessOutput(DWORD flags,DWORD count,MFT_OUTPUT_DATA_BUFFER* b,DWORD* status) override {
  if(flags || count!=1 || !b || !status) return E_INVALIDARG;
  *status=0; b[0].dwStatus=0; b[0].pEvents=nullptr;
  if(b[0].dwStreamID!=0 || b[0].pSample) return E_INVALIDARG;
  if(pending.empty()) return MF_E_TRANSFORM_NEED_MORE_INPUT;
  if(pending.size()>MAXDWORD) return E_OUTOFMEMORY;
  const size_t emitted_size=pending.size();
  ComPtr<IMFMediaBuffer> buf; ComPtr<IMFSample> s; HRESULT h;
  if(FAILED(h=MFCreateMemoryBuffer(DWORD(pending.size()),&buf)) ||
     FAILED(h=MFCreateSample(&s))) return h;
  BYTE* p=nullptr; if(FAILED(h=buf->Lock(&p,nullptr,nullptr))) return h;
  memcpy(p,pending.data(),pending.size()); buf->Unlock();
  if(FAILED(h=buf->SetCurrentLength(DWORD(pending.size()))) || FAILED(h=s->AddBuffer(buf.Get()))) return h;
  if(encode && dst.rate) {
   // Output consists of complete Ogg pages. Granule positions are in PCM frames.
   uint64_t last=frames;
   for(size_t pos=0;pos+27<=pending.size();) {
    const uint8_t* p=pending.data()+pos;
    if(std::memcmp(p,"OggS",4)!=0) break;
    size_t segments=p[26], header=27+segments, body=0;
    if(header>pending.size()-pos) break;
    for(size_t i=0;i<segments;++i) body+=p[27+i];
    if(body>pending.size()-pos-header) break;
    if(le32(p+14)==0) {
     uint64_t granule=0;
     for(unsigned i=0;i<8;++i) granule|=uint64_t(p[6+i])<<(8*i);
     if(granule!=UINT64_MAX && granule>=last) last=granule;
    }
    pos+=header+body;
   }
   LONGLONG duration=LONGLONG(last*10000000/dst.rate-frames*10000000/dst.rate);
   s->SetSampleTime(next_time); s->SetSampleDuration(duration);
   next_time+=duration; frames=last;
  }
  if(!encode && dst.rate && dst.ch) {
   uint64_t n=pending.size()/(dst.ch*2);
   LONGLONG duration=LONGLONG((frames+n)*10000000/dst.rate-frames*10000000/dst.rate);
   s->SetSampleTime(next_time); s->SetSampleDuration(duration); next_time+=duration; frames+=n;
  }
  if(encode) {
   if(compressed_bytes>UINT64_MAX-emitted_size) return E_OUTOFMEMORY;
   compressed_bytes+=emitted_size;
   if(draining && FAILED(h=finalize_output_rate())) return h;
  }
  b[0].pSample=s.Detach(); pending.clear();
  /* Drain completion: discard the ended encoder/decoder so a subsequent
     ProcessInput can start a fresh stream without a FLUSH. Reset timing
     state as well. This runs even if the drain produced no output. */
  if(draining && pending.empty()) {
   enc.reset();
   dec.reset();
   partial.clear();
   frames=0;
   compressed_bytes=0;
   discontinuity=true;
   draining=false;
  }
  return S_OK;
 }
};
}
