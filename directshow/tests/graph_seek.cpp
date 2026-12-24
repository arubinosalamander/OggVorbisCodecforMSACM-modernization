#include <windows.h>
#include <dshow.h>
#include <cstdio>

namespace {
const CLSID null_renderer_id = {0xc1f400a4,0x3f08,0x11d3,{0x9f,0x0b,0x00,0x60,0x08,0x03,0x9e,0x37}};
const CLSID decoder_id = {0x8c6c71a1,0x9c7b,0x4f2a,{0x91,0x5d,0x36,0x6a,0x2f,0x70,0x43,0x11}};

IPin* pin(IBaseFilter* f, PIN_DIRECTION dir, unsigned index = 0) {
    IEnumPins* e = nullptr;
    if (FAILED(f->EnumPins(&e))) return nullptr;
    IPin* p = nullptr;
    while (e->Next(1, &p, nullptr) == S_OK) {
        PIN_DIRECTION d;
        if (SUCCEEDED(p->QueryDirection(&d)) && d == dir && index-- == 0) {
            e->Release(); return p;
        }
        p->Release(); p = nullptr;
    }
    e->Release(); return nullptr;
}
HRESULT connect(IGraphBuilder* g, IPin* a, IPin* b) {
    return a && b ? g->ConnectDirect(a,b,nullptr) : E_POINTER;
}
HRESULT run_to_eos(IMediaControl* control, IMediaEvent* events) {
    HRESULT hr = control->Run();
    if (FAILED(hr)) return hr;
    long event = 0;
    hr = events->WaitForCompletion(30000, &event);
    if (FAILED(hr)) return hr;
    return event == EC_COMPLETE ? S_OK : E_FAIL;
}
HRESULT test(const wchar_t* file) {
    IGraphBuilder* g = nullptr;
    IBaseFilter *src = nullptr, *split = nullptr, *dec = nullptr, *sink = nullptr;
    IMediaControl* ctl = nullptr;
    IMediaSeeking* seek = nullptr;
    IMediaEvent* events = nullptr;
    IPin *a = nullptr, *b = nullptr;
    HRESULT hr = CoCreateInstance(CLSID_FilterGraph,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&g));
    if (FAILED(hr)) goto cleanup;
    hr = g->AddSourceFilter(file,L"AVI source",&src);
    if (FAILED(hr)) goto cleanup;
    hr = CoCreateInstance(CLSID_AviSplitter,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&split));
    if (FAILED(hr)) goto cleanup;
    hr = g->AddFilter(split,L"AVI splitter");
    if (FAILED(hr)) goto cleanup;
    a = pin(src,PINDIR_OUTPUT); b = pin(split,PINDIR_INPUT);
    hr = connect(g,a,b);
    if (a) a->Release(); if (b) b->Release(); a = b = nullptr;
    if (FAILED(hr)) goto cleanup;
    hr = CoCreateInstance(decoder_id,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&dec));
    if (FAILED(hr)) goto cleanup;
    hr = g->AddFilter(dec,L"Legacy Vorbis decoder");
    if (FAILED(hr)) goto cleanup;
    b = pin(dec,PINDIR_INPUT);
    hr = E_FAIL;
    for (unsigned i=0; b && (a=pin(split,PINDIR_OUTPUT,i)) != nullptr; ++i) {
        hr = connect(g,a,b);
        a->Release(); a = nullptr;
        if (SUCCEEDED(hr)) break;
    }
    if (b) b->Release(); b = nullptr;
    if (FAILED(hr)) goto cleanup;
    hr = CoCreateInstance(null_renderer_id,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&sink));
    if (FAILED(hr)) goto cleanup;
    hr = g->AddFilter(sink,L"Null renderer");
    if (FAILED(hr)) goto cleanup;
    a = pin(dec,PINDIR_OUTPUT); b = pin(sink,PINDIR_INPUT);
    hr = connect(g,a,b);
    if (a) a->Release(); if (b) b->Release(); a = b = nullptr;
    if (FAILED(hr)) goto cleanup;
    hr = g->QueryInterface(IID_PPV_ARGS(&ctl)); if (FAILED(hr)) goto cleanup;
    hr = g->QueryInterface(IID_PPV_ARGS(&seek)); if (FAILED(hr)) goto cleanup;
    hr = g->QueryInterface(IID_PPV_ARGS(&events)); if (FAILED(hr)) goto cleanup;
    hr = seek->SetTimeFormat(&TIME_FORMAT_MEDIA_TIME); if (FAILED(hr)) goto cleanup;
    {
        LONGLONG pos = 0;
        hr = seek->SetPositions(&pos,AM_SEEKING_AbsolutePositioning,nullptr,AM_SEEKING_NoPositioning);
        if (FAILED(hr)) goto cleanup;
        hr = run_to_eos(ctl,events);
        if (FAILED(hr)) goto cleanup;
        hr = ctl->Stop(); if (FAILED(hr)) goto cleanup;
        pos = 0;
        hr = seek->SetPositions(&pos,AM_SEEKING_AbsolutePositioning,nullptr,AM_SEEKING_NoPositioning);
        if (FAILED(hr)) goto cleanup;
        hr = run_to_eos(ctl,events);
        if (FAILED(hr)) goto cleanup;
        hr = ctl->Stop(); if (FAILED(hr)) goto cleanup;
        pos = 10000000;
        hr = seek->SetPositions(&pos,AM_SEEKING_AbsolutePositioning,nullptr,AM_SEEKING_NoPositioning);
        if (FAILED(hr)) goto cleanup;
        hr = run_to_eos(ctl,events);
    }
cleanup:
    if (ctl) { ctl->Stop(); ctl->Release(); }
    if (events) events->Release();
    if (seek) seek->Release();
    if (a) a->Release(); if (b) b->Release();
    if (sink) sink->Release(); if (dec) dec->Release();
    if (split) split->Release(); if (src) src->Release(); if (g) g->Release();
    return hr;
}
}
int wmain(int argc, wchar_t** argv) {
    if (argc != 2) return 2;
    HRESULT hr = CoInitializeEx(nullptr,COINIT_MULTITHREADED);
    if (FAILED(hr)) return 1;
    hr = test(argv[1]);
    if (FAILED(hr)) std::fprintf(stderr,"DirectShow graph seek test failed: 0x%08lx\n",static_cast<unsigned long>(hr));
    CoUninitialize();
    return FAILED(hr) ? 1 : 0;
}
