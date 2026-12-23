#include "mft.h"
#include <mferror.h>
#include <objbase.h>
#include <string>
#include <vector>
static std::wstring key(REFCLSID cls) {
 wchar_t s[40]{}; StringFromGUID2(cls,s,40);
 return std::wstring(L"CLSID\\")+s;
}
static HRESULT com_register(REFCLSID cls,const wchar_t* title) {
 HMODULE mod=nullptr;
 if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
    reinterpret_cast<LPCWSTR>(&com_register),&mod)) return HRESULT_FROM_WIN32(GetLastError());
 wchar_t path[32768]; DWORD n=GetModuleFileNameW(mod,path,32768);
 if(!n || n>=32768) return HRESULT_FROM_WIN32(ERROR_INSUFFICIENT_BUFFER);
 HKEY h=nullptr;
 LONG e=RegCreateKeyExW(HKEY_CLASSES_ROOT,key(cls).c_str(),0,nullptr,0,KEY_WRITE,nullptr,&h,nullptr);
 if(e!=ERROR_SUCCESS) return HRESULT_FROM_WIN32(e);
 e=RegSetValueExW(h,nullptr,0,REG_SZ,reinterpret_cast<const BYTE*>(title),DWORD((wcslen(title)+1)*sizeof(wchar_t)));
 RegCloseKey(h); if(e!=ERROR_SUCCESS) return HRESULT_FROM_WIN32(e);
 std::wstring k=key(cls)+L"\\InprocServer32";
 e=RegCreateKeyExW(HKEY_CLASSES_ROOT,k.c_str(),0,nullptr,0,KEY_WRITE,nullptr,&h,nullptr);
 if(e!=ERROR_SUCCESS) return HRESULT_FROM_WIN32(e);
 e=RegSetValueExW(h,nullptr,0,REG_SZ,reinterpret_cast<const BYTE*>(path),DWORD((n+1)*sizeof(wchar_t)));
 if(e==ERROR_SUCCESS) {
  const wchar_t model[]=L"Both";
  e=RegSetValueExW(h,L"ThreadingModel",0,REG_SZ,reinterpret_cast<const BYTE*>(model),sizeof(model));
 }
 RegCloseKey(h); return HRESULT_FROM_WIN32(e);
}
static HRESULT mft_register(bool enc) {
 MFT_REGISTER_TYPE_INFO pcm{MFMediaType_Audio,MFAudioFormat_PCM};
 const unsigned tags[]={0x674f,0x6750,0x6751,0x676f,0x6770,0x6771};
 MFT_REGISTER_TYPE_INFO compressed[6]{};
 for(unsigned i=0;i<6;++i) compressed[i]={MFMediaType_Audio,wave_subtype(tags[i])};
 return MFTRegister(enc?CLSID_VorbisEncoder:CLSID_VorbisDecoder,
   enc?MFT_CATEGORY_AUDIO_ENCODER:MFT_CATEGORY_AUDIO_DECODER,enc?const_cast<LPWSTR>(L"Legacy Vorbis Encoder"):const_cast<LPWSTR>(L"Legacy Vorbis Decoder"),
   0,enc?1:6,enc?&pcm:compressed,enc?6:1,enc?compressed:&pcm,nullptr);
}
extern "C" __declspec(dllexport) HRESULT __stdcall DllUnregisterServer() {
 HRESULT startup=MFStartup(MF_VERSION,MFSTARTUP_LITE);
 if(SUCCEEDED(startup)) { MFTUnregister(CLSID_VorbisEncoder); MFTUnregister(CLSID_VorbisDecoder); MFShutdown(); }
 RegDeleteTreeW(HKEY_CLASSES_ROOT,key(CLSID_VorbisEncoder).c_str());
 RegDeleteTreeW(HKEY_CLASSES_ROOT,key(CLSID_VorbisDecoder).c_str());
 return S_OK;
}
extern "C" __declspec(dllexport) HRESULT __stdcall DllRegisterServer() {
 HRESULT h=MFStartup(MF_VERSION,MFSTARTUP_LITE); if(FAILED(h)) return h;
 h=com_register(CLSID_VorbisEncoder,L"Legacy Vorbis Encoder");
 if(SUCCEEDED(h)) h=com_register(CLSID_VorbisDecoder,L"Legacy Vorbis Decoder");
 if(SUCCEEDED(h)) h=mft_register(true);
 if(SUCCEEDED(h)) h=mft_register(false);
 MFShutdown();
 if(FAILED(h)) DllUnregisterServer();
 return h;
}
