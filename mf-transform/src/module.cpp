#include "transform.h"
#include <new>
using namespace vorbis_mf;
class Factory final : public IClassFactory {
 LONG refs=1; bool encode;
public:
 explicit Factory(bool e):encode(e){}
 STDMETHODIMP QueryInterface(REFIID id,void** p) override {
  if(!p) return E_POINTER; *p=nullptr;
  if(id==__uuidof(IUnknown)||id==__uuidof(IClassFactory)) { *p=static_cast<IClassFactory*>(this); AddRef(); return S_OK; }
  return E_NOINTERFACE;
 }
 STDMETHODIMP_(ULONG) AddRef() override { return InterlockedIncrement(&refs); }
 STDMETHODIMP_(ULONG) Release() override { ULONG n=InterlockedDecrement(&refs); if(!n) delete this; return n; }
 STDMETHODIMP CreateInstance(IUnknown* outer,REFIID id,void** p) override {
  if(!p) return E_POINTER; *p=nullptr; if(outer) return CLASS_E_NOAGGREGATION;
  auto t=new(std::nothrow) Transform(encode); if(!t) return E_OUTOFMEMORY;
  HRESULT h=t->QueryInterface(id,p); t->Release(); return h;
 }
 STDMETHODIMP LockServer(BOOL) override { return S_OK; }
};
extern "C" __declspec(dllexport) HRESULT __stdcall DllGetClassObject(REFCLSID cls,REFIID id,void** p) {
 if(!p) return E_POINTER; *p=nullptr;
 if(cls!=CLSID_VorbisEncoder && cls!=CLSID_VorbisDecoder) return CLASS_E_CLASSNOTAVAILABLE;
 auto f=new(std::nothrow) Factory(cls==CLSID_VorbisEncoder); if(!f) return E_OUTOFMEMORY;
 HRESULT h=f->QueryInterface(id,p); f->Release(); return h;
}
// Keep the module loaded while the host may still hold transform instances.
extern "C" __declspec(dllexport) HRESULT __stdcall DllCanUnloadNow() { return S_FALSE; }
