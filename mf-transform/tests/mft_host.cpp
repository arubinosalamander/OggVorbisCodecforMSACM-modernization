#include "mft.h"
#include <mferror.h>
#include <wrl/client.h>
#include <cstdio>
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
static std::vector<BYTE> run(IMFTransform* t,const std::vector<BYTE>& input) {
 ComPtr<IMFSample> sample; ComPtr<IMFMediaBuffer> buffer;
 check(MFCreateSample(&sample),"sample");
 check(MFCreateMemoryBuffer(DWORD(input.size()),&buffer),"buffer");
 BYTE* p=nullptr; check(buffer->Lock(&p,nullptr,nullptr),"lock");
 memcpy(p,input.data(),input.size()); buffer->Unlock();
 check(buffer->SetCurrentLength(DWORD(input.size())),"length");
 check(sample->AddBuffer(buffer.Get()),"add");
 sample->SetSampleTime(0);
 check(t->ProcessInput(0,sample.Get(),0),"input");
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
 if(argc!=2) return 2;
 HRESULT co=CoInitializeEx(nullptr,COINIT_MULTITHREADED);
 if(FAILED(co)) return 1;
 int rc=0;
 try {
  check(MFStartup(MF_VERSION),"MFStartup");
  HMODULE dll=LoadLibraryW(argv[1]); if(!dll) throw E_FAIL;
  {
   for(DWORD mode=0;mode<6;++mode) {
   auto enc=create(dll,CLSID_VorbisEncoder), dec=create(dll,CLSID_VorbisDecoder);
   ComPtr<IMFMediaType> pcm,compressed;
   check(enc->GetInputAvailableType(0,0,&pcm),"PCM type");
   check(enc->SetInputType(0,pcm.Get(),0),"PCM input");
   check(enc->GetOutputAvailableType(0,mode*11,&compressed),"compressed type");
   check(enc->SetOutputType(0,compressed.Get(),0),"compressed output");
   check(dec->SetInputType(0,compressed.Get(),0),"compressed input");
   check(dec->SetOutputType(0,pcm.Get(),0),"PCM output");
   std::vector<BYTE> input(44100*4/4,0);
   auto coded=run(enc.Get(),input);
   if(coded.empty()) throw E_FAIL;
   auto decoded=run(dec.Get(),coded);
   if(decoded.empty()) throw E_FAIL;
   }
  }
  // DLL deliberately remains loaded until process exit.
  MFShutdown();
 } catch(HRESULT) { rc=1; }
 CoUninitialize(); return rc;
}
