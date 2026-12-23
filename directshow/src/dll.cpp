#include <streams.h>
STDAPI DllRegisterServer(){return AMovieDllRegisterServer2(TRUE);}
STDAPI DllUnregisterServer(){return AMovieDllRegisterServer2(FALSE);}
extern "C" BOOL WINAPI DllEntryPoint(HINSTANCE,ULONG,LPVOID);
BOOL APIENTRY DllMain(HMODULE module,DWORD reason,LPVOID reserved){
 return DllEntryPoint(reinterpret_cast<HINSTANCE>(module),reason,reserved);
}
