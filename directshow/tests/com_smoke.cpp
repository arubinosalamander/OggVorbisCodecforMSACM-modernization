#include <windows.h>
#include <dshow.h>

namespace {
const CLSID CLSID_LegacyVorbisDirectShowDecoder = {
    0x8c6c71a1, 0x9c7b, 0x4f2a,
    {0x91, 0x5d, 0x36, 0x6a, 0x2f, 0x70, 0x43, 0x11}
};
}

int wmain() {
    HRESULT hr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    if (FAILED(hr))
        return 1;

    IBaseFilter* filter = nullptr;
    hr = CoCreateInstance(CLSID_LegacyVorbisDirectShowDecoder, nullptr,
                          CLSCTX_INPROC_SERVER, IID_IBaseFilter,
                          reinterpret_cast<void**>(&filter));
    if (SUCCEEDED(hr)) {
        FILTER_INFO info{};
        hr = filter->QueryFilterInfo(&info);
        if (info.pGraph)
            info.pGraph->Release();
        filter->Release();
    }

    CoUninitialize();
    return FAILED(hr) ? 1 : 0;
}
