#include "mft.h"
#include <mferror.h>
#include <wrl/client.h>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <string>
#include <iterator>
#include <vector>
using Microsoft::WRL::ComPtr;
static void check(HRESULT h,const char* what) {
 if(FAILED(h)) { std::fprintf(stderr,"%s: 0x%08lx\n",what,(unsigned long)h); throw h; }
}
static ComPtr<IMFTransform> create(HMODULE dll,REFCLSID cls) {
 using Fn=HRESULT (STDAPICALLTYPE*)(REFCLSID,REFIID,void**);
 auto fn=reinterpret_cast<Fn>(GetProcAddress(dll,"DllGetClassObject"));
 if(!fn) throw E_FAIL;
 ComPtr<IClassFactory> factory; check(fn(cls,IID_PPV_ARGS(&factory)),"factory");
 ComPtr<IMFTransform> t; check(factory->CreateInstance(nullptr,IID_PPV_ARGS(&t)),"instance"); return t;
}
static std::vector<BYTE> read_test_wav(const wchar_t* path) {
 std::ifstream file(path,std::ios::binary);
 if(!file) throw E_FAIL;
 std::vector<BYTE> bytes((std::istreambuf_iterator<char>(file)),std::istreambuf_iterator<char>());
 if(bytes.size()<44 || memcmp(bytes.data(),"RIFF",4)!=0 || memcmp(bytes.data()+8,"WAVE",4)!=0) throw E_FAIL;
 DWORD channels=0,rate=0,bits=0,format=0;
 size_t data_offset=0,data_size=0;
 for(size_t pos=12;pos+8<=bytes.size();) {
  DWORD size=0; memcpy(&size,bytes.data()+pos+4,sizeof(size));
  size_t body=pos+8;
  if(body+size>bytes.size()) throw E_FAIL;
  if(memcmp(bytes.data()+pos,"fmt ",4)==0 && size>=16) {
   WORD format_word=0,channels_word=0,bits_word=0;
   memcpy(&format_word,bytes.data()+body,sizeof(format_word));
   memcpy(&channels_word,bytes.data()+body+2,sizeof(channels_word));
   memcpy(&rate,bytes.data()+body+4,sizeof(rate));
   memcpy(&bits_word,bytes.data()+body+14,sizeof(bits_word));
   format=format_word; channels=channels_word; bits=bits_word;
  } else if(memcmp(bytes.data()+pos,"data",4)==0) {
   data_offset=body; data_size=size;
  }
  pos=body+size+(size&1);
 }
 if(format!=1 || channels!=2 || rate!=44100 || bits!=16 || data_size<44100) throw E_FAIL;
 // Feed a deterministic 250 ms slice from the canonical corpus to the MFT.
 return std::vector<BYTE>(bytes.begin()+data_offset,bytes.begin()+data_offset+44100);
}
static std::vector<BYTE> run(IMFTransform* t,const std::vector<BYTE>& input,const char* label) {
 ComPtr<IMFSample> sample; ComPtr<IMFMediaBuffer> buffer;
 check(MFCreateSample(&sample),"sample");
 check(MFCreateMemoryBuffer(DWORD(input.size()),&buffer),"buffer");
 BYTE* p=nullptr; check(buffer->Lock(&p,nullptr,nullptr),"lock");
 memcpy(p,input.data(),input.size()); buffer->Unlock();
 check(buffer->SetCurrentLength(DWORD(input.size())),"length");
 check(sample->AddBuffer(buffer.Get()),"add");
 sample->SetSampleTime(0);
 check(t->ProcessInput(0,sample.Get(),0),label);
 std::vector<BYTE> result;
 auto collect=[&] {
  for(;;) {
   MFT_OUTPUT_DATA_BUFFER out{}; DWORD status=0;
   HRESULT h=t->ProcessOutput(0,1,&out,&status);
   if(h==MF_E_TRANSFORM_NEED_MORE_INPUT) break;
   check(h,"output");
   ComPtr<IMFSample> s; s.Attach(out.pSample);
   if(out.pEvents) out.pEvents->Release();
   if(!s) throw E_FAIL;
   ComPtr<IMFMediaBuffer> b; check(s->ConvertToContiguousBuffer(&b),"contiguous");
   BYTE* data=nullptr; DWORD len=0; check(b->Lock(&data,nullptr,&len),"lock output");
   result.insert(result.end(),data,data+len); b->Unlock();
  }
 };
 collect(); check(t->ProcessMessage(MFT_MESSAGE_COMMAND_DRAIN,0),"drain"); collect();
 return result;
}
int wmain(int argc,wchar_t** argv) {
 if(argc!=3) return 2;
 HRESULT co=CoInitializeEx(nullptr,COINIT_MULTITHREADED);
 if(FAILED(co)) return 1;
 int rc=0;
 try {
  check(MFStartup(MF_VERSION),"MFStartup");
  HMODULE dll=LoadLibraryW(argv[1]); if(!dll) throw E_FAIL;
  const auto input=read_test_wav(argv[2]);
  {
   for(DWORD mode=0;mode<6;++mode) {
   auto enc=create(dll,CLSID_VorbisEncoder), dec=create(dll,CLSID_VorbisDecoder);
   ComPtr<IMFMediaType> pcm,compressed;
   check(enc->GetInputAvailableType(0,0,&pcm),"PCM type");
   check(enc->SetInputType(0,pcm.Get(),0),"PCM input");
   check(enc->GetOutputAvailableType(0,mode*11,&compressed),"compressed type");
   check(enc->SetOutputType(0,compressed.Get(),0),"compressed output");
   check(dec->SetOutputType(0,pcm.Get(),0),"PCM output");
   const std::string encoder_label="encoder ProcessInput mode index="+std::to_string(mode);
   auto coded=run(enc.Get(),input,encoder_label.c_str());
   if(coded.empty()) throw E_FAIL;
   check(enc->ProcessMessage(MFT_MESSAGE_NOTIFY_END_STREAMING,0),"encoder end streaming");
   // The MFT publishes the completed VBR byte clock through its current
   // output media type after drain. The OVM3 extension keeps the Mode 3 profile.
   ComPtr<IMFMediaType> final_compressed;
   check(enc->GetOutputCurrentType(0,&final_compressed),"final compressed type");
   UINT32 rate=0,duration_avg=0;
   check(final_compressed->GetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND,&rate),"compressed rate");
   check(final_compressed->GetUINT32(MF_MT_AUDIO_AVG_BYTES_PER_SECOND,&duration_avg),"final average rate");
   const UINT64 frames=input.size()/(2*2);
   const UINT64 expected_avg=(UINT64(coded.size())*rate+frames-1)/frames;
   if(!duration_avg || duration_avg!=expected_avg) throw E_FAIL;
   check(dec->SetInputType(0,final_compressed.Get(),0),"normalized compressed input");
   auto decoded=run(dec.Get(),coded,"decoder ProcessInput");
   if(decoded.empty()) throw E_FAIL;
   }
  }
  // DLL deliberately remains loaded until process exit.
  MFShutdown();
 } catch(HRESULT) { rc=1; }
 CoUninitialize(); return rc;
}
