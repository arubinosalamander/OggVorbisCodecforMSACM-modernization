#include <windows.h>
#include <streams.h>
#include <dvdmedia.h>
#include <uuids.h>
#include <vector>
#include <algorithm>
#include <cstdint>
#include <new>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <filesystem>
#include <cmath>
#include <cwchar>
#include <cstring>
#include <fstream>
#include <filesystem>
#include <iterator>
#include <cmath>

namespace {
const CLSID capture_id = {0x87994aa0,0x7f62,0x41ab,{0x9a,0x81,0x24,0x77,0x93,0x88,0x30,0x01}};
class Capture final : public CBaseRenderer {
public:
    std::vector<BYTE> pcm;
    unsigned bytes_per_second = 0, frame_bytes = 0, channels = 0;
    REFERENCE_TIME last_end = 0;
    bool have_time = false;
    std::vector<REFERENCE_TIME> sample_starts;
    std::vector<size_t> sample_offsets;
    std::vector<BYTE> sample_discontinuities;
    void reset_capture() { pcm.clear(); sample_starts.clear(); sample_offsets.clear(); sample_discontinuities.clear(); have_time=false; last_end=0; }
    Capture(HRESULT* hr) : CBaseRenderer(capture_id,NAME("PCM capture"),nullptr,hr) {}
    HRESULT CheckMediaType(const CMediaType* mt) override {
        if (!mt || *mt->Type()!=MEDIATYPE_Audio || *mt->Subtype()!=MEDIASUBTYPE_PCM ||
            *mt->FormatType()!=FORMAT_WaveFormatEx || mt->FormatLength()<sizeof(WAVEFORMATEX))
            return VFW_E_TYPE_NOT_ACCEPTED;
        const auto* w=reinterpret_cast<const WAVEFORMATEX*>(mt->Format());
        return w && w->wFormatTag==WAVE_FORMAT_PCM && w->wBitsPerSample==16 &&
            w->nBlockAlign && w->nAvgBytesPerSec ? S_OK : VFW_E_TYPE_NOT_ACCEPTED;
    }
    HRESULT DoRenderSample(IMediaSample* sample) override {
        REFERENCE_TIME start=0, end=0;
        HRESULT hr=sample->GetTime(&start,&end);
        const bool discontinuity=sample->IsDiscontinuity()==S_OK;
        if (FAILED(hr) || end<start || (have_time && start<last_end && !discontinuity)) {
            std::fprintf(stderr,"Invalid or non-monotonic PCM timestamp\n");
            return E_FAIL;
        }
        if (discontinuity) have_time=false;
        have_time=true; last_end=end;
        BYTE* data=nullptr;
        hr=sample->GetPointer(&data);
        if (FAILED(hr)) return hr;
        LONG size=sample->GetActualDataLength();
        if (size<0 || pcm.size()+static_cast<size_t>(size)>64*1024*1024) return E_FAIL;
        sample_starts.push_back(start); sample_offsets.push_back(pcm.size()); sample_discontinuities.push_back(discontinuity ? 1 : 0);
        pcm.insert(pcm.end(),data,data+size);
        return S_OK;
    }
    HRESULT SetMediaType(const CMediaType* mt) override {
        HRESULT hr=CBaseRenderer::SetMediaType(mt);
        if (SUCCEEDED(hr)) {
            const auto* w=reinterpret_cast<const WAVEFORMATEX*>(mt->Format());
            bytes_per_second=w->nAvgBytesPerSec; frame_bytes=w->nBlockAlign; channels=w->nChannels;
        }
        return hr;
    }
    bool has_stereo_signal() const {
        if (channels!=2 || frame_bytes!=4 || pcm.empty() || pcm.size()%frame_bytes) return false;
        uint64_t sum_squares[2]={0,0};
        uint64_t nonzero[2]={0,0};
        unsigned peak[2]={0,0};
        const size_t frames=pcm.size()/frame_bytes;
        for (size_t frame=0;frame<frames;++frame) {
            for (unsigned channel=0;channel<2;++channel) {
                const size_t offset=frame*frame_bytes+channel*2;
                const uint16_t raw=uint16_t(pcm[offset]) | (uint16_t(pcm[offset+1])<<8);
                const int value=static_cast<int16_t>(raw);
                const unsigned magnitude=static_cast<unsigned>(value<0?-value:value);
                if (magnitude) ++nonzero[channel];
                if (magnitude>peak[channel]) peak[channel]=magnitude;
                sum_squares[channel]+=static_cast<uint64_t>(value*value);
            }
        }
        std::fprintf(stderr,"PCM signal frames=%zu left_peak=%u right_peak=%u left_mean_square=%llu right_mean_square=%llu\n",
            frames,peak[0],peak[1],static_cast<unsigned long long>(sum_squares[0]/frames),
            static_cast<unsigned long long>(sum_squares[1]/frames));
        for (unsigned channel=0;channel<2;++channel) {
            if (nonzero[channel]<frames/100 || peak[channel]<512 ||
                sum_squares[channel]<static_cast<uint64_t>(frames)*16384) return false;
        }
        return true;
    }
};
const CLSID video_capture_id = {0x87994aa1,0x7f62,0x41ab,{0x9a,0x81,0x24,0x77,0x93,0x88,0x30,0x02}};
class VideoCapture final : public CBaseRenderer {
public:
    std::vector<REFERENCE_TIME> sample_starts;
    std::vector<uint64_t> frame_hashes;
    REFERENCE_TIME last_end = 0;
    REFERENCE_TIME frame_duration = 0;
    bool have_time = false;
    void reset_capture() { sample_starts.clear(); frame_hashes.clear(); last_end=0; have_time=false; }
    bool has_frame_variation() const {
        if (frame_hashes.size()<2) return false;
        const uint64_t first=frame_hashes.front();
        return std::any_of(frame_hashes.begin()+1,frame_hashes.end(),
                           [first](uint64_t value){ return value!=first; });
    }
    VideoCapture(HRESULT* hr) : CBaseRenderer(video_capture_id,NAME("Video timing capture"),nullptr,hr) {}
    HRESULT CheckMediaType(const CMediaType* mt) override {
        if (!mt || *mt->Type()!=MEDIATYPE_Video ||
            (*mt->FormatType()!=FORMAT_VideoInfo && *mt->FormatType()!=FORMAT_VideoInfo2))
            return VFW_E_TYPE_NOT_ACCEPTED;
        return S_OK;
    }
    HRESULT SetMediaType(const CMediaType* mt) override {
        HRESULT hr=CBaseRenderer::SetMediaType(mt);
        if (FAILED(hr)) return hr;
        if (*mt->FormatType()==FORMAT_VideoInfo && mt->FormatLength()>=sizeof(VIDEOINFOHEADER))
            frame_duration=reinterpret_cast<const VIDEOINFOHEADER*>(mt->Format())->AvgTimePerFrame;
        else if (*mt->FormatType()==FORMAT_VideoInfo2 && mt->FormatLength()>=sizeof(VIDEOINFOHEADER2))
            frame_duration=reinterpret_cast<const VIDEOINFOHEADER2*>(mt->Format())->AvgTimePerFrame;
        return frame_duration>0 ? S_OK : VFW_E_TYPE_NOT_ACCEPTED;
    }
    HRESULT DoRenderSample(IMediaSample* sample) override {
        REFERENCE_TIME start=0, end=0;
        HRESULT hr=sample->GetTime(&start,&end);
        const bool discontinuity=sample->IsDiscontinuity()==S_OK;
        if (FAILED(hr) || end<start || (have_time && start<last_end && !discontinuity)) {
            std::fprintf(stderr,"Invalid or non-monotonic video timestamp\n");
            return E_FAIL;
        }
        if (discontinuity) have_time=false;
        have_time=true; last_end=end; sample_starts.push_back(start);
        BYTE* data=nullptr;
        hr=sample->GetPointer(&data);
        if (FAILED(hr) || !data) return FAILED(hr)?hr:E_FAIL;
        const LONG length=sample->GetActualDataLength();
        if (length<=0) return E_FAIL;
        uint64_t hash=1469598103934665603ull;
        for (LONG i=0;i<length;++i) {
            hash^=data[i];
            hash*=1099511628211ull;
        }
        frame_hashes.push_back(hash);
        return S_OK;
    }
};
bool pin_has_major_type(IPin* p, const GUID& major) {
    IEnumMediaTypes* types=nullptr;
    if (!p || FAILED(p->EnumMediaTypes(&types))) return false;
    bool found=false;
    AM_MEDIA_TYPE* mt=nullptr;
    while (types->Next(1,&mt,nullptr)==S_OK) {
        if (mt->majortype==major) found=true;
        if (mt->pUnk) mt->pUnk->Release();
        CoTaskMemFree(mt->pbFormat); CoTaskMemFree(mt); mt=nullptr;
        if (found) break;
    }
    types->Release();
    return found;
}
#if defined(OVCM_ASC_S_TEST_VARIANT)
const CLSID decoder_id = {0x6d4a2f91,0x3b87,0x4e12,{0xa5,0x6c,0x71,0x8e,0x22,0x9d,0x40,0xb3}};
#else
const CLSID decoder_id = {0x8c6c71a1,0x9c7b,0x4f2a,{0x91,0x5d,0x36,0x6a,0x2f,0x70,0x43,0x11}};
#endif
const CLSID wave_parser_id = {0xd51bd5a1,0x7548,0x11cf,{0xa5,0x20,0x00,0x80,0xc7,0x7e,0xf5,0x8a}};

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
void dump_guid(const GUID& g) {
    std::fprintf(stderr,"%08lx-%04x-%04x-%02x%02x-%02x%02x%02x%02x%02x%02x",
        static_cast<unsigned long>(g.Data1),g.Data2,g.Data3,g.Data4[0],g.Data4[1],
        g.Data4[2],g.Data4[3],g.Data4[4],g.Data4[5],g.Data4[6],g.Data4[7]);
}
void dump_pin(const char* label, IPin* p) {
    if (!p) { std::fprintf(stderr,"%s: missing pin\n",label); return; }
    IEnumMediaTypes* types=nullptr;
    HRESULT hr=p->EnumMediaTypes(&types);
    if (FAILED(hr)) { std::fprintf(stderr,"%s: EnumMediaTypes 0x%08lx\n",label,static_cast<unsigned long>(hr)); return; }
    AM_MEDIA_TYPE* mt=nullptr;
    while (types->Next(1,&mt,nullptr)==S_OK) {
        std::fprintf(stderr,"%s: major=",label); dump_guid(mt->majortype);
        std::fprintf(stderr," subtype="); dump_guid(mt->subtype);
        std::fprintf(stderr," format="); dump_guid(mt->formattype);
        std::fprintf(stderr," bytes=%lu\n",static_cast<unsigned long>(mt->cbFormat));
        if (mt->pUnk) mt->pUnk->Release();
        CoTaskMemFree(mt->pbFormat); CoTaskMemFree(mt); mt=nullptr;
    }
    types->Release();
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
static bool read_reference_pcm(const wchar_t* path, std::vector<BYTE>& pcm,
                                unsigned expected_rate, unsigned expected_channels,
                                unsigned expected_frame_bytes) {
    std::ifstream file(std::filesystem::path(path), std::ios::binary);
    if (!file) {
        std::fwprintf(stderr, L"Cannot open reference PCM WAV: %ls\n", path);
        return false;
    }
    std::vector<BYTE> bytes((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    if (bytes.size() < 12 || std::memcmp(bytes.data(), "RIFF", 4) != 0 ||
        std::memcmp(bytes.data() + 8, "WAVE", 4) != 0) {
        std::fprintf(stderr, "Reference is not RIFF/WAVE\n");
        return false;
    }
    bool valid_format = false;
    bool found_data = false;
    size_t offset = 12;
    while (offset + 8 <= bytes.size()) {
        const BYTE* chunk = bytes.data() + offset;
        const uint32_t size = uint32_t(chunk[4]) | (uint32_t(chunk[5]) << 8) |
            (uint32_t(chunk[6]) << 16) | (uint32_t(chunk[7]) << 24);
        const size_t payload = offset + 8;
        if (size > bytes.size() - payload) return false;
        if (std::memcmp(chunk, "fmt ", 4) == 0) {
            if (size < 16) return false;
            const WORD format = WORD(chunk[8]) | (WORD(chunk[9]) << 8);
            const WORD channels = WORD(chunk[10]) | (WORD(chunk[11]) << 8);
            const uint32_t rate = uint32_t(chunk[12]) | (uint32_t(chunk[13]) << 8) |
                (uint32_t(chunk[14]) << 16) | (uint32_t(chunk[15]) << 24);
            const WORD block_align = WORD(chunk[20]) | (WORD(chunk[21]) << 8);
            const WORD bits = WORD(chunk[22]) | (WORD(chunk[23]) << 8);
            valid_format = format == WAVE_FORMAT_PCM && channels == expected_channels &&
                rate == expected_rate && bits == 16 && block_align == expected_frame_bytes &&
                expected_frame_bytes == expected_channels * 2;
        } else if (std::memcmp(chunk, "data", 4) == 0) {
            pcm.assign(bytes.begin() + payload, bytes.begin() + payload + size);
            found_data = true;
        }
        offset = payload + size + (size & 1);
    }
    return valid_format && found_data && !pcm.empty() &&
        expected_frame_bytes != 0 && pcm.size() % expected_frame_bytes == 0;
}

static bool compare_reference_pcm(const std::vector<BYTE>& decoded,
                                  const std::vector<BYTE>& reference,
                                  unsigned frame_bytes, unsigned channels,
                                  bool require_exact_frames,
                                  const wchar_t* label) {
    if (!frame_bytes || frame_bytes != channels * 2 || decoded.empty() || reference.empty() ||
        decoded.size() % frame_bytes != 0 || reference.size() % frame_bytes != 0) {
        std::fwprintf(stderr, L"%ls PCM is empty or not frame-aligned\n", label);
        return false;
    }
    const size_t decoded_frames = decoded.size() / frame_bytes;
    const size_t reference_frames = reference.size() / frame_bytes;
    if (require_exact_frames && decoded_frames != reference_frames) {
        std::fwprintf(stderr, L"%ls frame count mismatch: decoded=%zu reference=%zu\n",
            label, decoded_frames, reference_frames);
        return false;
    }
    const size_t compared_frames = std::min(decoded_frames, reference_frames);
    if (compared_frames == 0) return false;
    if (decoded_frames != reference_frames) {
        std::fwprintf(stderr, L"%ls frame count: decoded=%zu reference=%zu (comparing common prefix)\n",
            label, decoded_frames, reference_frames);
    }
    const size_t samples = compared_frames * channels;
    long double mean_ref = 0, mean_dec = 0;
    for (size_t i = 0; i < samples; ++i) {
        const SHORT x = static_cast<SHORT>(uint16_t(reference[2*i]) | (uint16_t(reference[2*i+1]) << 8));
        const SHORT y = static_cast<SHORT>(uint16_t(decoded[2*i]) | (uint16_t(decoded[2*i+1]) << 8));
        mean_ref += x;
        mean_dec += y;
    }
    mean_ref /= samples;
    mean_dec /= samples;
    long double error2 = 0, var_ref = 0, var_dec = 0, covariance = 0;
    for (size_t i = 0; i < samples; ++i) {
        const SHORT x = static_cast<SHORT>(uint16_t(reference[2*i]) | (uint16_t(reference[2*i+1]) << 8));
        const SHORT y = static_cast<SHORT>(uint16_t(decoded[2*i]) | (uint16_t(decoded[2*i+1]) << 8));
        const long double dx = x - mean_ref, dy = y - mean_dec;
        const long double error = y - x;
        error2 += error * error;
        var_ref += dx * dx;
        var_dec += dy * dy;
        covariance += dx * dy;
    }
    const double rmse = std::sqrt(static_cast<double>(error2 / samples));
    const double correlation = var_ref > 0 && var_dec > 0
        ? static_cast<double>(covariance / std::sqrt(var_ref * var_dec)) : 0.0;
    std::fwprintf(stderr, L"%ls source fidelity: RMSE=%.3f correlation=%.8f decoded_frames=%zu reference_frames=%zu compared_frames=%zu\n",
        label, rmse, correlation, decoded_frames, reference_frames, compared_frames);
    return rmse < 100.0 && correlation > 0.9999;
}

HRESULT test(const wchar_t* file, WORD expected_tag, bool assert_segment_stop=true, bool assert_av_sync=false, bool wav_source=false, const wchar_t* reference_file=nullptr, bool wav_decode_only=false, bool require_exact_frames=false) {
    IGraphBuilder* g = nullptr;
    IBaseFilter *src = nullptr, *split = nullptr, *dec = nullptr, *sink = nullptr, *video_sink = nullptr;
    Capture* capture = nullptr;
    VideoCapture* video_capture = nullptr;
    unsigned audio_output_index = ~0u;
    std::vector<BYTE> baseline;
    REFERENCE_TIME baseline_audio_end=0;
    std::vector<BYTE> reference_pcm;
    IMediaControl* ctl = nullptr;
    IMediaSeeking* seek = nullptr;
    IMediaEvent* events = nullptr;
    IPin *a = nullptr, *b = nullptr;
    HRESULT hr = CoCreateInstance(CLSID_FilterGraph,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&g));
    if (FAILED(hr)) goto cleanup;
    hr = g->AddSourceFilter(file,wav_source?L"WAVE source":L"AVI source",&src);
    if (FAILED(hr)) { std::fprintf(stderr,"AddSourceFilter failed: 0x%08lx\n",static_cast<unsigned long>(hr)); goto cleanup; }
    hr = CoCreateInstance(decoder_id,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&dec));
    if (FAILED(hr)) { std::fprintf(stderr,"Create OVCM decoder failed: 0x%08lx\\n",static_cast<unsigned long>(hr)); goto cleanup; }
    hr = g->AddFilter(dec,L"Legacy Vorbis decoder");
    if (FAILED(hr)) { std::fprintf(stderr,"Add OVCM decoder failed: 0x%08lx\\n",static_cast<unsigned long>(hr)); goto cleanup; }
    b = pin(dec,PINDIR_INPUT);
    if (!b) std::fprintf(stderr,"Decoder input pin not found\\n");
    if (wav_source) {
        // AddSourceFilter supplies the asynchronous file reader. A WAV parser
        // is a separate transform and must sit between that reader and OVCM.
        hr=CoCreateInstance(wave_parser_id,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&split));
        if (FAILED(hr)) { std::fprintf(stderr,"Create WAVE Parser failed: 0x%08lx\\n",static_cast<unsigned long>(hr)); goto cleanup; }
        hr=g->AddFilter(split,L"WAVE parser");
        if (FAILED(hr)) { std::fprintf(stderr,"Add WAVE Parser failed: 0x%08lx\\n",static_cast<unsigned long>(hr)); goto cleanup; }
        a=pin(src,PINDIR_OUTPUT); b=pin(split,PINDIR_INPUT);
        hr=connect(g,a,b);
        if (FAILED(hr)) std::fprintf(stderr,"Connect file source to WAVE parser failed: 0x%08lx\\n",static_cast<unsigned long>(hr));
        if (a) a->Release(); if (b) b->Release(); a=b=nullptr;
        if (FAILED(hr)) goto cleanup;
        a=pin(split,PINDIR_OUTPUT); b=pin(dec,PINDIR_INPUT);
        if (!a || !pin_has_major_type(a,MEDIATYPE_Audio)) {
            std::fprintf(stderr,"WAVE parser audio output pin not found\\n");
            hr=VFW_E_NOT_FOUND;
        } else {
            dump_pin("WAVE parser audio output",a);
            dump_pin("Decoder input",b);
            hr=connect(g,a,b);
            if (FAILED(hr)) std::fprintf(stderr,"Connect WAVE parser to decoder failed: 0x%08lx\\n",static_cast<unsigned long>(hr));
        }
        if (a) a->Release(); a=nullptr;
        if (b) b->Release(); b=nullptr;
        if (FAILED(hr)) goto cleanup;
    } else {
        hr = CoCreateInstance(CLSID_AviSplitter,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&split));
        if (FAILED(hr)) { std::fprintf(stderr,"Create AVI Splitter failed: 0x%08lx\\n",static_cast<unsigned long>(hr)); goto cleanup; }
        hr = g->AddFilter(split,L"AVI splitter");
        if (FAILED(hr)) { std::fprintf(stderr,"Add AVI Splitter failed: 0x%08lx\\n",static_cast<unsigned long>(hr)); goto cleanup; }
        a = pin(src,PINDIR_OUTPUT); b = pin(split,PINDIR_INPUT);
        dump_pin("AVI source output",a);
        dump_pin("AVI splitter input",b);
        hr = connect(g,a,b);
        if (FAILED(hr)) std::fprintf(stderr,"Connect AVI source to splitter failed: 0x%08lx\\n",static_cast<unsigned long>(hr));
        if (a) a->Release(); if (b) b->Release(); a = b = nullptr;
        if (FAILED(hr)) goto cleanup;
        b = pin(dec,PINDIR_INPUT);
        if (!b) std::fprintf(stderr,"Decoder input pin not found\\n");
        hr = E_FAIL;
        for (unsigned i=0; b && (a=pin(split,PINDIR_OUTPUT,i)) != nullptr; ++i) {
            // AVI Splitter exposes video and audio as separate output pins.
            if (!pin_has_major_type(a,MEDIATYPE_Audio)) {
                std::fprintf(stderr,"Skipping non-audio AVI splitter output %u\\n",i);
                a->Release(); a=nullptr;
                continue;
            }
            dump_pin("AVI splitter audio output",a);
            dump_pin("Decoder input",b);
            IEnumMediaTypes* types=nullptr;
            if (SUCCEEDED(a->EnumMediaTypes(&types))) {
                AM_MEDIA_TYPE* mt=nullptr;
                while (types->Next(1,&mt,nullptr)==S_OK) {
                    if (mt->formattype==FORMAT_WaveFormatEx && mt->cbFormat>=sizeof(WAVEFORMATEX)) {
                        const auto* w=reinterpret_cast<const WAVEFORMATEX*>(mt->pbFormat);
                        HRESULT accept=b->QueryAccept(mt);
                        std::fprintf(stderr,"AVI output[%u] tag=0x%04x rate=%lu ch=%u bits=%u align=%u avg=%lu cb=%u QueryAccept=0x%08lx\\n",
                            i,w->wFormatTag,w->nSamplesPerSec,w->nChannels,w->wBitsPerSample,w->nBlockAlign,
                            w->nAvgBytesPerSec,w->cbSize,static_cast<unsigned long>(accept));
                    }
                    if (mt->pUnk) mt->pUnk->Release();
                    CoTaskMemFree(mt->pbFormat); CoTaskMemFree(mt); mt=nullptr;
                }
                types->Release();
            }
            hr = connect(g,a,b);
            if (FAILED(hr)) std::fprintf(stderr,"ConnectDirect splitter output %u failed: 0x%08lx\\n",i,static_cast<unsigned long>(hr));
            a->Release(); a = nullptr;
            if (SUCCEEDED(hr)) { audio_output_index=i; break; }
        }
        if (b) b->Release(); b = nullptr;
        if (FAILED(hr)) goto cleanup;
    }
    if (expected_tag) {
        IPin* input_pin=pin(dec,PINDIR_INPUT);
        AM_MEDIA_TYPE mt{};
        hr=input_pin ? input_pin->ConnectionMediaType(&mt) : E_POINTER;
        if (input_pin) input_pin->Release();
        std::fprintf(stderr,"Connected decoder input media type: hr=0x%08lx\n",static_cast<unsigned long>(hr));
        if (FAILED(hr)) goto cleanup;
        if (mt.formattype!=FORMAT_WaveFormatEx || mt.cbFormat<sizeof(WAVEFORMATEX) ||
            reinterpret_cast<const WAVEFORMATEX*>(mt.pbFormat)->wFormatTag!=expected_tag) {
            std::fprintf(stderr,"AVI fixture tag mismatch: expected 0x%04x\n",expected_tag);
            hr=VFW_E_TYPE_NOT_ACCEPTED;
        }
        if (mt.pUnk) mt.pUnk->Release();
        CoTaskMemFree(mt.pbFormat);
        if (FAILED(hr)) goto cleanup;
    }
    if (assert_av_sync) {
        video_capture = new(std::nothrow) VideoCapture(&hr);
        if (!video_capture) { hr=E_OUTOFMEMORY; goto cleanup; }
        video_capture->AddRef();
        video_sink=video_capture;
        hr=g->AddFilter(video_sink,L"Video timing capture");
        if (FAILED(hr)) goto cleanup;
        for (unsigned i=0; (a=pin(split,PINDIR_OUTPUT,i))!=nullptr; ++i) {
            if (i!=audio_output_index && pin_has_major_type(a,MEDIATYPE_Video)) break;
            a->Release(); a=nullptr;
        }
        if (!a) { std::fprintf(stderr,"AVI splitter video output pin not found\n"); hr=E_FAIL; goto cleanup; }
        b=pin(video_sink,PINDIR_INPUT);
        hr=connect(g,a,b);
        a->Release(); a=nullptr;
        if (b) b->Release(); b=nullptr;
        if (FAILED(hr)) { std::fprintf(stderr,"Connect video output to timing capture failed: 0x%08lx\n",static_cast<unsigned long>(hr)); goto cleanup; }
    }
    capture = new(std::nothrow) Capture(&hr);
    if (!capture) { hr=E_OUTOFMEMORY; goto cleanup; }
    capture->AddRef();
    sink = capture;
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
    if (wav_source) {
        REFERENCE_TIME duration = 0;
        hr = seek->GetDuration(&duration);
        std::fprintf(stderr, "WAVE Parser duration: hr=0x%08lx duration=%lld\n",
            static_cast<unsigned long>(hr), static_cast<long long>(duration));
        if (FAILED(hr) || duration <= 0 || (!wav_decode_only && duration < 60000000)) {
            std::fprintf(stderr, "WAVE source duration is invalid or shorter than six seconds\n");
            hr = E_FAIL;
            goto cleanup;
        }

        LONGLONG pos = 0;
        hr = seek->SetPositions(&pos, AM_SEEKING_AbsolutePositioning, nullptr, AM_SEEKING_NoPositioning);
        if (FAILED(hr)) goto cleanup;
        hr = run_to_eos(ctl, events);
        if (FAILED(hr)) { std::fprintf(stderr, "WAVE baseline playback failed: 0x%08lx\n", static_cast<unsigned long>(hr)); goto cleanup; }
        hr = ctl->Stop();
        if (FAILED(hr)) goto cleanup;
        if (!capture->channels || capture->frame_bytes != capture->channels * 2 ||
            capture->pcm.empty() || capture->pcm.size() % capture->frame_bytes != 0) {
            std::fprintf(stderr, "WAVE baseline PCM is empty or not frame-aligned\n");
            hr = E_FAIL;
            goto cleanup;
        }
        std::vector<bool> channel_nonzero(capture->channels, false);
        const size_t captured_frames = capture->pcm.size() / capture->frame_bytes;
        for (size_t frame = 0; frame < captured_frames; ++frame) {
            for (unsigned channel = 0; channel < capture->channels; ++channel) {
                const size_t offset = frame * capture->frame_bytes + channel * 2;
                const SHORT sample = static_cast<SHORT>(capture->pcm[offset] | (capture->pcm[offset + 1] << 8));
                channel_nonzero[channel] = channel_nonzero[channel] || sample != 0;
            }
        }
        if (std::any_of(channel_nonzero.begin(), channel_nonzero.end(), [](bool value) { return !value; })) {
            std::fprintf(stderr, "WAVE baseline PCM contains a silent channel\n");
            hr = E_FAIL;
            goto cleanup;
        }
        if (reference_file) {
            const unsigned sample_rate = capture->bytes_per_second / capture->frame_bytes;
            if (!read_reference_pcm(reference_file, reference_pcm, sample_rate,
                                    capture->channels, capture->frame_bytes) ||
                !compare_reference_pcm(capture->pcm, reference_pcm, capture->frame_bytes,
                                       capture->channels, require_exact_frames, L"WAVE Parser")) {
                std::fprintf(stderr, "WAVE Parser PCM does not match canonical source audio\\n");
                hr = E_FAIL;
                goto cleanup;
            }
        }
        baseline = capture->pcm;
        if (wav_decode_only) {
            hr = S_OK;
            goto cleanup;
        }

        auto compare_seek_window = [&](size_t capture_offset, REFERENCE_TIME target, const char* label) -> bool {
            const size_t frame = capture->frame_bytes;
            const size_t window = frame ? (4096 / frame) * frame : 0;
            if (!frame || !capture->bytes_per_second || window == 0 ||
                capture_offset > capture->pcm.size() ||
                capture->pcm.size() - capture_offset < window) {
                std::fprintf(stderr, "%s: insufficient post-seek PCM\n", label);
                return false;
            }
            const size_t expected = static_cast<size_t>(
                (target * static_cast<REFERENCE_TIME>(capture->bytes_per_second)) / 10000000);
            const size_t radius = 4096 * frame;
            const size_t lo = expected > radius ? expected - radius : 0;
            const size_t hi = std::min(baseline.size(), expected + radius + window);
            if (hi <= lo || hi - lo < window) {
                std::fprintf(stderr, "%s: expected PCM offset is outside baseline\n", label);
                return false;
            }
            const auto begin = baseline.begin() + lo;
            const auto end = baseline.begin() + hi;
            const auto pattern = capture->pcm.begin() + capture_offset;
            const auto match = std::search(begin, end, pattern, pattern + window);
            if (match == end) {
                std::fprintf(stderr, "%s: post-seek PCM does not match baseline near expected offset %zu\n",
                    label, expected);
                return false;
            }
            const size_t actual = static_cast<size_t>(match - baseline.begin());
            const size_t delta = actual > expected ? actual - expected : expected - actual;
            std::fprintf(stderr, "%s: expected=%zu actual=%zu delta_frames=%zu\n",
                label, expected, actual, delta / frame);
            return delta <= radius;
        };

        const REFERENCE_TIME stopped_target = std::min<REFERENCE_TIME>(10000000, duration / 4);
        capture->reset_capture();
        pos = stopped_target;
        hr = seek->SetPositions(&pos, AM_SEEKING_AbsolutePositioning, nullptr, AM_SEEKING_NoPositioning);
        if (FAILED(hr)) { std::fprintf(stderr, "WAVE stopped seek SetPositions failed: 0x%08lx\n", static_cast<unsigned long>(hr)); goto cleanup; }
        hr = run_to_eos(ctl, events);
        if (FAILED(hr)) { std::fprintf(stderr, "WAVE stopped seek playback failed: 0x%08lx\n", static_cast<unsigned long>(hr)); goto cleanup; }
        hr = ctl->Stop();
        if (FAILED(hr)) goto cleanup;
        if (!compare_seek_window(0, stopped_target, "WAVE stopped seek")) { hr = E_FAIL; goto cleanup; }
        if (capture->sample_discontinuities.empty() || !capture->sample_discontinuities.front()) {
            std::fprintf(stderr, "WAVE stopped seek did not mark the first PCM sample discontinuous\n");
            hr = E_FAIL;
            goto cleanup;
        }

        const REFERENCE_TIME active_target = std::min<REFERENCE_TIME>(50000000, duration / 2);
        capture->reset_capture();
        pos = 0;
        hr = seek->SetPositions(&pos, AM_SEEKING_AbsolutePositioning, nullptr, AM_SEEKING_NoPositioning);
        if (FAILED(hr)) goto cleanup;
        hr = ctl->Run();
        if (FAILED(hr)) goto cleanup;
        Sleep(500);
        const size_t pre_seek_samples = capture->sample_starts.size();
        pos = active_target;
        hr = seek->SetPositions(&pos, AM_SEEKING_AbsolutePositioning, nullptr, AM_SEEKING_NoPositioning);
        std::fprintf(stderr, "WAVE active seek SetPositions: hr=0x%08lx\n", static_cast<unsigned long>(hr));
        if (FAILED(hr)) goto cleanup;
        REFERENCE_TIME current = 0;
        hr = seek->GetCurrentPosition(&current);
        if (FAILED(hr) || current < active_target - 5000000 || current > active_target + 5000000) {
            std::fprintf(stderr, "WAVE active seek position mismatch: target=%lld current=%lld\n",
                static_cast<long long>(active_target), static_cast<long long>(current));
            hr = E_FAIL;
            goto cleanup;
        }
        {
            long event = 0;
            hr = events->WaitForCompletion(30000, &event);
            if (FAILED(hr) || event != EC_COMPLETE) {
                if (SUCCEEDED(hr)) hr = E_FAIL;
                std::fprintf(stderr, "WAVE active seek completion failed: hr=0x%08lx event=0x%08lx\n",
                    static_cast<unsigned long>(hr), static_cast<unsigned long>(event));
                goto cleanup;
            }
        }
        hr = ctl->Stop();
        if (FAILED(hr)) goto cleanup;
        size_t post_seek_offset = capture->pcm.size();
        for (size_t i = pre_seek_samples; i < capture->sample_starts.size(); ++i) {
            if (capture->sample_discontinuities[i]) {
                post_seek_offset = capture->sample_offsets[i];
                break;
            }
        }
        if (post_seek_offset == capture->pcm.size() ||
            !compare_seek_window(post_seek_offset, active_target, "WAVE active seek")) {
            std::fprintf(stderr, "WAVE active seek did not produce matching discontinuous PCM\n");
            hr = E_FAIL;
            goto cleanup;
        }
        std::fprintf(stderr, "WAVE Parser seek checks passed for tag 0x%04x\n", expected_tag);
        hr = S_OK;
        goto cleanup;
    }
    {
        LONGLONG pos = 0;
        if (!std::getenv("OVCM_SEGMENT_ONLY")) {
        hr = seek->SetPositions(&pos,AM_SEEKING_AbsolutePositioning,nullptr,AM_SEEKING_NoPositioning);
        if (FAILED(hr)) goto cleanup;
        hr = run_to_eos(ctl,events);
        if (FAILED(hr)) goto cleanup;
        hr = ctl->Stop(); if (FAILED(hr)) goto cleanup;
        if (capture->pcm.empty() || !capture->bytes_per_second || !capture->frame_bytes) { hr=E_FAIL; goto cleanup; }
        if (!capture->has_stereo_signal()) {
            std::fprintf(stderr,"Full-playback PCM is silent, incomplete, or not stereo PCM16\n");
            hr=E_FAIL; goto cleanup;
        }
        baseline = capture->pcm;
        baseline_audio_end = capture->last_end;
        if (assert_av_sync) {
            if (!video_capture || video_capture->sample_starts.empty() || capture->sample_starts.empty()) {
                std::fprintf(stderr,"A/V sync baseline has no audio or video samples\n");
                hr=E_FAIL; goto cleanup;
            }
            const REFERENCE_TIME tolerance=video_capture->frame_duration*2;
            const REFERENCE_TIME audio_start=capture->sample_starts.front();
            const REFERENCE_TIME video_start=video_capture->sample_starts.front();
            const REFERENCE_TIME start_delta=audio_start>video_start?audio_start-video_start:video_start-audio_start;
            const REFERENCE_TIME audio_end=capture->last_end;
            const REFERENCE_TIME video_end=video_capture->last_end;
            const REFERENCE_TIME end_delta=audio_end>video_end?audio_end-video_end:video_end-audio_end;
            std::fprintf(stderr,"A/V full-playback samples audio=%zu video=%zu start-delta=%lld end-delta=%lld tolerance=%lld\n",
                capture->sample_starts.size(),video_capture->sample_starts.size(),
                static_cast<long long>(start_delta),static_cast<long long>(end_delta),static_cast<long long>(tolerance));
            if (start_delta>tolerance || end_delta>tolerance) {
                std::fprintf(stderr,"Full-playback audio/video timelines diverge\n");
                hr=E_FAIL; goto cleanup;
            }
            if (!video_capture->has_frame_variation()) {
                std::fprintf(stderr,"Full-playback video samples contain no changing frame content\n");
                hr=E_FAIL; goto cleanup;
            }
            std::fprintf(stderr,"Full-playback changing video frames=%zu\n",video_capture->frame_hashes.size());
        }
        capture->reset_capture(); if (video_capture) video_capture->reset_capture();
        pos = 0;
        hr = seek->SetPositions(&pos,AM_SEEKING_AbsolutePositioning,nullptr,AM_SEEKING_NoPositioning);
        if (FAILED(hr)) goto cleanup;
        hr = run_to_eos(ctl,events);
        if (FAILED(hr)) goto cleanup;
        hr = ctl->Stop(); if (FAILED(hr)) goto cleanup;
        if (capture->pcm != baseline) { std::fprintf(stderr,"Loop PCM differs from initial playback\n"); hr=E_FAIL; goto cleanup; }
        capture->reset_capture(); if (video_capture) video_capture->reset_capture();
        pos = 10000000;
        hr = seek->SetPositions(&pos,AM_SEEKING_AbsolutePositioning,nullptr,AM_SEEKING_NoPositioning);
        if (FAILED(hr)) goto cleanup;
        hr = run_to_eos(ctl,events);
        if (FAILED(hr)) goto cleanup;
        hr = ctl->Stop(); if (FAILED(hr)) goto cleanup;
        {
            const size_t frame=capture->frame_bytes, rate=capture->bytes_per_second;
            if (!frame || !rate) { hr=E_FAIL; goto cleanup; }
            const size_t offset=(rate/2/frame)*frame, length=(4096/frame)*frame;
            const size_t lo=(rate/2/frame)*frame;
            const size_t hi=std::min(baseline.size(),(rate*3/frame)*frame);
            if (!length || capture->pcm.size()<offset+length || hi<lo+length) { hr=E_FAIL; goto cleanup; }
            auto it=std::search(baseline.begin()+lo,baseline.begin()+hi,
                                capture->pcm.begin()+offset,capture->pcm.begin()+offset+length);
            while (it!=baseline.begin()+hi && (static_cast<size_t>(it-baseline.begin())%frame)!=0)
                it=std::search(it+1,baseline.begin()+hi,capture->pcm.begin()+offset,capture->pcm.begin()+offset+length);
            if (it==baseline.begin()+hi) { std::fprintf(stderr,"Seek PCM window not found in baseline\n"); hr=E_FAIL; }
        }
        // Restart from zero before exercising a seek during active playback.
        pos=0;
        hr=seek->SetPositions(&pos,AM_SEEKING_AbsolutePositioning,nullptr,AM_SEEKING_NoPositioning);
        if (FAILED(hr)) goto cleanup;
        capture->reset_capture(); if (video_capture) video_capture->reset_capture();
        hr=ctl->Run(); if (FAILED(hr)) goto cleanup;
        Sleep(500);
        pos=50000000;
        const size_t pre_seek_samples=capture->sample_starts.size();
        hr=seek->SetPositions(&pos,AM_SEEKING_AbsolutePositioning,nullptr,AM_SEEKING_NoPositioning);
        std::fprintf(stderr,"Active seek SetPositions: hr=0x%08lx\n",static_cast<unsigned long>(hr));
        if (FAILED(hr)) goto cleanup;
        {
            REFERENCE_TIME current=0;
            hr=seek->GetCurrentPosition(&current);
            std::fprintf(stderr,"Active seek GetCurrentPosition: hr=0x%08lx position=%lld\n",static_cast<unsigned long>(hr),static_cast<long long>(current));
            if (FAILED(hr) || current<48000000 || current>52000000) {
                std::fprintf(stderr,"Running seek position was not applied: %lld\n",static_cast<long long>(current));
                hr=E_FAIL; goto cleanup;
            }
        }
        {
            long ev=0;
            hr=events->WaitForCompletion(30000,&ev);
            std::fprintf(stderr,"Active seek completion: hr=0x%08lx event=0x%08lx\n",static_cast<unsigned long>(hr),static_cast<unsigned long>(ev));
            if (FAILED(hr) || ev!=EC_COMPLETE) { if (SUCCEEDED(hr)) hr=E_FAIL; goto cleanup; }
        }
        hr=ctl->Stop();
        std::fprintf(stderr,"Active seek graph Stop: hr=0x%08lx\n",static_cast<unsigned long>(hr));
        if (FAILED(hr)) goto cleanup;
        {
            size_t post_seek_offset=capture->pcm.size();
            for (size_t i=pre_seek_samples;i<capture->sample_starts.size();++i) {
                if (capture->sample_discontinuities[i]) { post_seek_offset=capture->sample_offsets[i]; break; }
            }
            if (post_seek_offset==capture->pcm.size()) { std::fprintf(stderr,"Running seek did not deliver a discontinuous PCM segment; pre=%zu total=%zu\n",pre_seek_samples,capture->sample_starts.size()); hr=E_FAIL; goto cleanup; }
            const size_t frame=capture->frame_bytes, rate=capture->bytes_per_second;
            const size_t length=(4096/frame)*frame;
            // The filter trims page preroll to the requested segment boundary.
            // Keep this PCM match window tight so a one-second periodic-fixture
            // alias cannot make a mis-seek appear successful.
            const size_t lo=(rate*48/10/frame)*frame;
            const size_t hi=std::min(baseline.size(),(rate*52/10/frame)*frame);
            if (!length || capture->pcm.size()<post_seek_offset+length || hi<lo+length) { hr=E_FAIL; goto cleanup; }
            auto it=std::search(baseline.begin()+lo,baseline.begin()+hi,
                                capture->pcm.begin()+post_seek_offset,capture->pcm.begin()+post_seek_offset+length);
            if (it==baseline.begin()+hi) { std::fprintf(stderr,"Running-seek PCM does not match baseline\n"); hr=E_FAIL; }
        }
        // Stop and Run without moving the source position must resume the
        // existing decoder state: no duplicate/lost PCM and no new segment.
        pos=0;
        hr=seek->SetPositions(&pos,AM_SEEKING_AbsolutePositioning,nullptr,AM_SEEKING_NoPositioning);
        if (FAILED(hr)) goto cleanup;
        capture->reset_capture(); if (video_capture) video_capture->reset_capture();
        hr=ctl->Run(); if (FAILED(hr)) goto cleanup;
        Sleep(500);
        REFERENCE_TIME before_stop=0, after_stop=0;
        hr=seek->GetCurrentPosition(&before_stop); if (FAILED(hr)) goto cleanup;
        const size_t pre_stop_pcm_bytes=capture->pcm.size();
        const REFERENCE_TIME pre_stop_last_end=capture->last_end;
        hr=ctl->Stop(); if (FAILED(hr)) goto cleanup;
        hr=seek->GetCurrentPosition(&after_stop); if (FAILED(hr)) goto cleanup;
        std::fprintf(stderr,"Stop/Run position: before=%lld after=%lld pre-stop PCM=%zu\n",
            static_cast<long long>(before_stop),static_cast<long long>(after_stop),pre_stop_pcm_bytes);
        if (before_stop<2000000 || before_stop>20000000 ||
            after_stop<before_stop-10000000 || after_stop>before_stop+10000000) {
            std::fprintf(stderr,"Stop changed the source position: before=%lld after=%lld\n",
                static_cast<long long>(before_stop),static_cast<long long>(after_stop));
            hr=E_FAIL; goto cleanup;
        }
        hr=ctl->Run(); if (FAILED(hr)) goto cleanup;
        {
            long ev=0;
            hr=events->WaitForCompletion(30000,&ev);
            if (FAILED(hr) || ev!=EC_COMPLETE) { if (SUCCEEDED(hr)) hr=E_FAIL; goto cleanup; }
        }
        hr=ctl->Stop(); if (FAILED(hr)) goto cleanup;
        std::fprintf(stderr,"Stop/Run capture pre_stop_last_end=%lld pre_stop_bytes=%zu total_bytes=%zu samples=%zu\n",
            static_cast<long long>(pre_stop_last_end),pre_stop_pcm_bytes,capture->pcm.size(),capture->sample_starts.size());
        for (size_t i=0;i<capture->sample_starts.size();++i) {
            if (capture->sample_discontinuities[i] || (i && capture->sample_offsets[i]>=pre_stop_pcm_bytes && capture->sample_offsets[i-1]<pre_stop_pcm_bytes))
                std::fprintf(stderr,"Stop/Run sample i=%zu offset=%zu start=%lld discontinuity=%u\n",i,capture->sample_offsets[i],static_cast<long long>(capture->sample_starts[i]),unsigned(capture->sample_discontinuities[i]));
        }
        if (capture->pcm!=baseline) {
            size_t common=0;
            while (common<baseline.size() && common<capture->pcm.size() && baseline[common]==capture->pcm[common]) ++common;
            size_t match_offset=baseline.size();
            const size_t window=std::min<size_t>(4096,capture->pcm.size()>common?capture->pcm.size()-common:0);
            if (window) {
                auto it=std::search(baseline.begin(),baseline.end(),capture->pcm.begin()+common,capture->pcm.begin()+common+window);
                if (it!=baseline.end()) match_offset=static_cast<size_t>(it-baseline.begin());
            }
            const size_t frame=capture->frame_bytes;
            const size_t alignment_delta=common>match_offset?common-match_offset:match_offset-common;
            const size_t size_delta=capture->pcm.size()>baseline.size()?capture->pcm.size()-baseline.size():baseline.size()-capture->pcm.size();
            std::fprintf(stderr,"Stop/Run PCM alignment: common=%zu match=%zu delta=%zu frames size-delta=%zu frames\n",
                common,match_offset,frame?alignment_delta/frame:0,frame?size_delta/frame:0);
            // The AVI Splitter may replay part of its current VBR page on
            // Stop/Run. Bound that overlap to one 1024-sample Vorbis block;
            // require the resumed PCM to realign with the uninterrupted run.
            if (common<pre_stop_pcm_bytes || match_offset==baseline.size() ||
                alignment_delta>1024*frame || size_delta>1024*frame) {
                hr=E_FAIL; goto cleanup;
            }
        }
        std::fprintf(stderr,"Stop/Run without seek discontinuity samples=%zu\n",
            static_cast<size_t>(std::count(capture->sample_discontinuities.begin(),capture->sample_discontinuities.end(),BYTE(1))));
        }
        // Probe both the graph's seeking interface and the AVI Splitter
        // directly. The six generated fixtures and supplied legacy fixture
        // now share the same segment-stop PCM and timestamp assertions.
        pos=0;
        REFERENCE_TIME segment_stop=50000000;
        REFERENCE_TIME graph_duration=0, graph_current_before=0, graph_stop_before=0;
        HRESULT graph_duration_hr=seek->GetDuration(&graph_duration);
        HRESULT graph_current_before_hr=seek->GetCurrentPosition(&graph_current_before);
        HRESULT graph_stop_before_hr=seek->GetStopPosition(&graph_stop_before);
        IMediaSeeking* splitter_seek=nullptr;
        HRESULT splitter_qi=split ? split->QueryInterface(IID_PPV_ARGS(&splitter_seek)) : E_NOINTERFACE;
        HRESULT splitter_time_format_hr=SUCCEEDED(splitter_qi)
            ? splitter_seek->SetTimeFormat(&TIME_FORMAT_MEDIA_TIME) : E_NOINTERFACE;
        REFERENCE_TIME splitter_duration=0, splitter_stop_before=0;
        HRESULT splitter_duration_hr=E_NOINTERFACE, splitter_stop_before_hr=E_NOINTERFACE;
        if (SUCCEEDED(splitter_time_format_hr)) {
            splitter_duration_hr=splitter_seek->GetDuration(&splitter_duration);
            splitter_stop_before_hr=splitter_seek->GetStopPosition(&splitter_stop_before);
        }
        std::fprintf(stderr,"Segment-stop preflight graph_duration_hr=0x%08lx graph_duration=%lld graph_current_hr=0x%08lx graph_current=%lld graph_stop_hr=0x%08lx graph_stop=%lld splitter_qi=0x%08lx splitter_time_format_hr=0x%08lx splitter_duration_hr=0x%08lx splitter_duration=%lld splitter_stop_hr=0x%08lx splitter_stop=%lld\n",
            static_cast<unsigned long>(graph_duration_hr),static_cast<long long>(graph_duration),
            static_cast<unsigned long>(graph_current_before_hr),static_cast<long long>(graph_current_before),
            static_cast<unsigned long>(graph_stop_before_hr),static_cast<long long>(graph_stop_before),
            static_cast<unsigned long>(splitter_qi),static_cast<unsigned long>(splitter_time_format_hr),
            static_cast<unsigned long>(splitter_duration_hr),static_cast<long long>(splitter_duration),
            static_cast<unsigned long>(splitter_stop_before_hr),static_cast<long long>(splitter_stop_before));
        hr=seek->SetPositions(&pos,AM_SEEKING_AbsolutePositioning,
                              &segment_stop,AM_SEEKING_AbsolutePositioning);
        {
            REFERENCE_TIME current=0, actual_stop=0, splitter_actual_stop=0;
            HRESULT current_hr=seek->GetCurrentPosition(&current);
            HRESULT stop_hr=seek->GetStopPosition(&actual_stop);
            HRESULT splitter_actual_stop_hr=SUCCEEDED(splitter_qi)
                ? splitter_seek->GetStopPosition(&splitter_actual_stop) : E_NOINTERFACE;
            std::fprintf(stderr,"Segment-stop SetPositions hr=0x%08lx current_hr=0x%08lx current=%lld stop_hr=0x%08lx stop=%lld splitter_stop_hr=0x%08lx splitter_stop=%lld requested_stop=%lld\n",
                static_cast<unsigned long>(hr),static_cast<unsigned long>(current_hr),
                static_cast<long long>(current),static_cast<unsigned long>(stop_hr),
                static_cast<long long>(actual_stop),static_cast<unsigned long>(splitter_actual_stop_hr),
                static_cast<long long>(splitter_actual_stop),static_cast<long long>(segment_stop));
        }
        if (splitter_seek) splitter_seek->Release();
        {
        // Run the segment-stop path for every fixture and assert both the
        // requested time boundary and exact PCM-prefix identity against the
        // full-decode baseline.
        // Apply a five-second segment stop and verify both EOS and the
        // clamped PCM duration delivered by the transform.
        if (FAILED(hr)) goto cleanup;
        capture->reset_capture(); if (video_capture) video_capture->reset_capture();
        hr=ctl->Run(); if (FAILED(hr)) goto cleanup;
        // Exercise Pause->Run inside the bounded segment. The graph must
        // stop delivering samples while paused and resume the same PCM/A-V
        // timeline without a discontinuity or duplicated/lost audio.
        Sleep(500);
        REFERENCE_TIME pause_position_before=0, pause_position_after=0;
        hr=seek->GetCurrentPosition(&pause_position_before);
        if (FAILED(hr)) goto cleanup;
        const size_t pre_pause_audio_bytes=capture->pcm.size();
        const size_t pre_pause_video_samples=video_capture
            ? video_capture->sample_starts.size() : 0;
        if (!pre_pause_audio_bytes) {
            std::fprintf(stderr,"Pause/Run test reached Pause before any PCM was captured\n");
            hr=E_FAIL; goto cleanup;
        }
        hr=ctl->Pause(); if (FAILED(hr)) goto cleanup;
        OAFilterState pause_state=State_Stopped;
        hr=ctl->GetState(5000,&pause_state);
        if (FAILED(hr) || pause_state!=State_Paused) {
            std::fprintf(stderr,"Pause/Run graph did not reach State_Paused: hr=0x%08lx state=%d\n",
                static_cast<unsigned long>(hr),static_cast<int>(pause_state));
            hr=E_FAIL; goto cleanup;
        }
        // Allow one in-flight renderer sample to drain after the state change,
        // then require the paused graph to remain completely quiescent.
        Sleep(100);
        const size_t paused_audio_bytes=capture->pcm.size();
        const size_t paused_video_samples=video_capture
            ? video_capture->sample_starts.size() : 0;
        Sleep(250);
        if (capture->pcm.size()!=paused_audio_bytes ||
            (video_capture && video_capture->sample_starts.size()!=paused_video_samples)) {
            std::fprintf(stderr,"Pause/Run graph continued delivering samples after the pause settled\n");
            hr=E_FAIL; goto cleanup;
        }
        hr=seek->GetCurrentPosition(&pause_position_after);
        if (FAILED(hr)) goto cleanup;
        const REFERENCE_TIME pause_position_delta=
            pause_position_after>pause_position_before
                ? pause_position_after-pause_position_before
                : pause_position_before-pause_position_after;
        std::fprintf(stderr,"Pause/Run held graph position: before=%lld after=%lld delta=%lld audio_bytes=%zu->%zu video_samples=%zu->%zu\n",
            static_cast<long long>(pause_position_before),
            static_cast<long long>(pause_position_after),
            static_cast<long long>(pause_position_delta),
            pre_pause_audio_bytes,paused_audio_bytes,
            pre_pause_video_samples,paused_video_samples);
        if (pause_position_delta>1000000) {
            std::fprintf(stderr,"Pause/Run graph position advanced by more than 100 ms while paused\n");
            hr=E_FAIL; goto cleanup;
        }
        hr=ctl->Run(); if (FAILED(hr)) goto cleanup;
        {
            long ev=0;
            hr=events->WaitForCompletion(30000,&ev);
            if (FAILED(hr) || ev!=EC_COMPLETE) { if (SUCCEEDED(hr)) hr=E_FAIL; goto cleanup; }
        }
        {
            REFERENCE_TIME current=0;
            HRESULT current_hr=seek->GetCurrentPosition(&current);
            std::fprintf(stderr,"Segment-stop after completion current_hr=0x%08lx current=%lld\n",
                static_cast<unsigned long>(current_hr),static_cast<long long>(current));
        }
        hr=ctl->Stop(); if (FAILED(hr)) goto cleanup;
        if (assert_av_sync) {
            if (!video_capture || video_capture->sample_starts.empty() || capture->sample_starts.empty()) {
                std::fprintf(stderr,"A/V segment-stop has no audio or video samples\n");
                hr=E_FAIL; goto cleanup;
            }
            const REFERENCE_TIME tolerance=video_capture->frame_duration*2;
            const REFERENCE_TIME audio_start=capture->sample_starts.front();
            const REFERENCE_TIME video_start=video_capture->sample_starts.front();
            const REFERENCE_TIME start_delta=audio_start>video_start?audio_start-video_start:video_start-audio_start;
            const REFERENCE_TIME audio_end=capture->last_end;
            const REFERENCE_TIME video_end=video_capture->last_end;
            const REFERENCE_TIME source_duration=graph_duration>0?graph_duration:segment_stop;
            const REFERENCE_TIME expected_audio_end=baseline_audio_end>0
                ? std::min(segment_stop,baseline_audio_end)
                : std::min(segment_stop,source_duration);
            const REFERENCE_TIME expected_video_end=std::min(segment_stop,source_duration);
            const REFERENCE_TIME audio_end_delta=audio_end>expected_audio_end
                ? audio_end-expected_audio_end : expected_audio_end-audio_end;
            const REFERENCE_TIME video_end_delta=video_end>expected_video_end
                ? video_end-expected_video_end : expected_video_end-video_end;
            std::fprintf(stderr,"A/V segment-stop samples audio=%zu video=%zu start-delta=%lld audio-end=%lld expected-audio-end=%lld video-end=%lld expected-video-end=%lld tolerance=%lld\n",
                capture->sample_starts.size(),video_capture->sample_starts.size(),
                static_cast<long long>(start_delta),static_cast<long long>(audio_end),
                static_cast<long long>(expected_audio_end),static_cast<long long>(video_end),
                static_cast<long long>(expected_video_end),static_cast<long long>(tolerance));
            if (start_delta>tolerance || audio_end_delta>tolerance || video_end_delta>tolerance) {
                std::fprintf(stderr,"Segment-stop audio/video streams missed their own source/segment end boundaries\n");
                hr=E_FAIL; goto cleanup;
            }
            if (!video_capture->has_frame_variation()) {
                std::fprintf(stderr,"Segment-stop video samples contain no changing frame content\n");
                hr=E_FAIL; goto cleanup;
            }
            std::fprintf(stderr,"Segment-stop changing video frames=%zu\n",video_capture->frame_hashes.size());
        }
        {
            const size_t requested=static_cast<size_t>(capture->bytes_per_second)*5;
            const size_t expected=baseline.empty()?requested:std::min(requested,baseline.size());
            const size_t tolerance=std::max(static_cast<size_t>(capture->frame_bytes)*1024,
                                            static_cast<size_t>(capture->bytes_per_second)*15/100);
            const size_t delta=capture->pcm.size()>expected?capture->pcm.size()-expected:expected-capture->pcm.size();
            const REFERENCE_TIME expected_audio_end=baseline_audio_end>0
                ? std::min(segment_stop,baseline_audio_end) : segment_stop;
            const REFERENCE_TIME time_delta=capture->last_end>expected_audio_end
                ? capture->last_end-expected_audio_end : expected_audio_end-capture->last_end;
            std::fprintf(stderr,"Segment-stop PCM bytes=%zu expected=%zu baseline=%zu final-time=%lld expected-time=%lld\n",
                capture->pcm.size(),expected,baseline.size(),static_cast<long long>(capture->last_end),
                static_cast<long long>(expected_audio_end));
            if (assert_segment_stop && (delta>tolerance || capture->last_end>segment_stop+10000 ||
                time_delta>1500000)) {
                std::fprintf(stderr,"Segment-stop PCM did not match the available source prefix within the requested boundary\n");
                hr=E_FAIL; goto cleanup;
            }
            // The full-decode capture is the reference timeline. A segment
            // beginning at zero must reproduce its PCM prefix exactly; byte
            // count and final timestamps alone can hide packet-content errors.
            if (assert_segment_stop && !baseline.empty()) {
                if (capture->pcm.size()>baseline.size()) {
                    std::fprintf(stderr,"Segment-stop PCM exceeds full-decode baseline: %zu > %zu\n",
                        capture->pcm.size(),baseline.size());
                    hr=E_FAIL; goto cleanup;
                }
                size_t matched=0;
                while (matched<capture->pcm.size() && capture->pcm[matched]==baseline[matched])
                    ++matched;
                std::fprintf(stderr,"Segment-stop PCM baseline prefix match=%zu/%zu bytes (%zu frames)\n",
                    matched,capture->pcm.size(),capture->frame_bytes?matched/capture->frame_bytes:0);
                if (matched!=capture->pcm.size()) {
                    std::fprintf(stderr,"Segment-stop PCM differs from full-decode baseline at byte %zu\n",matched);
                    hr=E_FAIL; goto cleanup;
                }
            }
        }
        }
        if (!assert_segment_stop) std::fprintf(stderr,"Generated AVI segment-stop: diagnostic only; PCM clamp assertion skipped\n");
    }
cleanup:
    if (ctl) { ctl->Stop(); ctl->Release(); }
    if (events) events->Release();
    if (seek) seek->Release();
    if (a) a->Release(); if (b) b->Release();
    if (sink) sink->Release(); if (video_sink) video_sink->Release(); if (dec) dec->Release();
    if (split) split->Release(); if (src) src->Release(); if (g) g->Release();
    return hr;
}
}
int wmain(int argc, wchar_t** argv) {
    if (argc < 2) return 2;
    HRESULT hr=CoInitializeEx(nullptr,COINIT_MULTITHREADED);
    if (FAILED(hr)) return 1;
    if (argc >= 3 && argc <= 7) {
        const WORD expected_tag=static_cast<WORD>(std::wcstoul(argv[2],nullptr,0));
        const wchar_t* mode=argc>=4 ? argv[3] : L"";
        const bool diagnostic_stop=std::wcscmp(mode,L"--diagnostic-segment-stop")==0;
        const bool assert_av_sync=std::wcscmp(mode,L"--av-sync")==0;
        const bool wav_source=std::wcscmp(mode,L"--wav")==0 ||
                              std::wcscmp(mode,L"--wav-decode-only")==0;
        const bool wav_decode_only=std::wcscmp(mode,L"--wav-decode-only")==0;
        const wchar_t* reference_file=nullptr;
        bool require_exact_frames=false;
        if (argc==6 && wav_source && std::wcscmp(argv[4],L"--reference")==0)
            reference_file=argv[5];
        else if (argc==7 && wav_source && std::wcscmp(argv[4],L"--reference")==0 &&
                 std::wcscmp(argv[6],L"--require-exact-frames")==0) {
            reference_file=argv[5];
            require_exact_frames=true;
        } else if (argc!=3 && argc!=4) {
            std::fwprintf(stderr,L"Invalid DirectShow graph test arguments\\n");
            CoUninitialize();
            return 2;
        }
        if ((argc==6 || argc==7) && !reference_file) {
            std::fwprintf(stderr,L"Expected --reference <input.wav> [--require-exact-frames]\\n");
            CoUninitialize();
            return 2;
        }
        if (argc==4 && !(diagnostic_stop || assert_av_sync || wav_source)) {
            std::fwprintf(stderr,L"Unknown DirectShow graph test mode\\n");
            CoUninitialize();
            return 2;
        }
        std::wprintf(L"DirectShow %ls fixture tag=0x%04x: %ls\\n",
            wav_source?L"WAV":L"AVI",expected_tag,argv[1]);
        hr=test(argv[1],expected_tag,!diagnostic_stop,assert_av_sync,wav_source,reference_file,wav_decode_only,require_exact_frames);
        if (FAILED(hr))
            std::fwprintf(stderr,L"DirectShow graph test failed for %ls: 0x%08lx\\n",argv[1],static_cast<unsigned long>(hr));
    } else {
        for (int i=1;i<argc;++i) {
            const wchar_t* tag_text=std::wcsstr(argv[i],L"OVCM-");
            WORD expected_tag=tag_text ? static_cast<WORD>(std::wcstoul(tag_text+5,nullptr,16)) : 0;
            std::wprintf(L"DirectShow fixture tag=0x%04x running-seek: %ls\\n",expected_tag,argv[i]);
            hr=test(argv[i],expected_tag,true);
            if (FAILED(hr)) {
                std::fwprintf(stderr,L"DirectShow graph seek test failed for %ls: 0x%08lx\\n",argv[i],static_cast<unsigned long>(hr));
                break;
            }
        }
    }
    CoUninitialize();
    return FAILED(hr) ? 1 : 0;
}
