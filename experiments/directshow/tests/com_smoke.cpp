#include <windows.h>
#include <dshow.h>

namespace {
const CLSID kFilterClsids[] = {
    {0x8c6c71a1, 0x9c7b, 0x4f2a, {0x91, 0x5d, 0x36, 0x6a, 0x2f, 0x70, 0x43, 0x11}},
    {0x6d4a2f91, 0x3b87, 0x4e12, {0xa5, 0x6c, 0x71, 0x8e, 0x22, 0x9d, 0x40, 0xb3}}
};
}

int wmain() {
    HRESULT hr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    if (FAILED(hr))
        return 1;

    for (const CLSID& clsid : kFilterClsids) {
        IBaseFilter* filter = nullptr;
        hr = CoCreateInstance(clsid, nullptr, CLSCTX_INPROC_SERVER, IID_IBaseFilter,
                              reinterpret_cast<void**>(&filter));
        if (FAILED(hr))
            break;
        FILTER_INFO info{};
        hr = filter->QueryFilterInfo(&info);
        if (info.pGraph)
            info.pGraph->Release();
        filter->Release();
        if (FAILED(hr))
            break;
    }

    CoUninitialize();
    return FAILED(hr) ? 1 : 0;
}
