#include <windows.h>
#include <mmsystem.h>
#include <mmreg.h>
#include <msacm.h>
#include <msacmdrv.h>

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <vector>

using DriverProcFn = LRESULT(WINAPI*)(DWORD, HDRVR, UINT, LPARAM, LPARAM);

struct WaveInput
{
    std::vector<uint8_t> format;
    std::vector<uint8_t> data;
};

static uint32_t read_u32(const uint8_t* p)
{
    return uint32_t(p[0]) | (uint32_t(p[1]) << 8) |
           (uint32_t(p[2]) << 16) | (uint32_t(p[3]) << 24);
}

static WaveInput read_wave(const std::string& path)
{
    std::ifstream file(path.c_str(), std::ios::binary);
    if (!file)
        throw std::runtime_error("cannot open WAV: " + path);

    std::vector<uint8_t> bytes(
        (std::istreambuf_iterator<char>(file)),
        std::istreambuf_iterator<char>());

    if (bytes.size() < 12 || std::string(reinterpret_cast<const char*>(bytes.data()), 4) != "RIFF" ||
        std::string(reinterpret_cast<const char*>(bytes.data() + 8), 4) != "WAVE")
        throw std::runtime_error("not a RIFF/WAVE file: " + path);

    const size_t riff_end = std::min<size_t>(bytes.size(), size_t(read_u32(bytes.data() + 4)) + 8);
    WaveInput wave;
    size_t pos = 12;
    while (pos + 8 <= riff_end)
    {
        const uint8_t* name = bytes.data() + pos;
        const uint32_t size = read_u32(bytes.data() + pos + 4);
        const size_t payload = pos + 8;
        if (size > riff_end - payload)
            throw std::runtime_error("truncated RIFF chunk in " + path);

        if (std::memcmp(name, "fmt ", 4) == 0)
            wave.format.assign(bytes.begin() + payload, bytes.begin() + payload + size);
        else if (std::memcmp(name, "data", 4) == 0)
            wave.data.assign(bytes.begin() + payload, bytes.begin() + payload + size);

        pos = payload + size + (size & 1);
    }

    if (wave.format.size() < sizeof(WAVEFORMATEX) || wave.data.empty())
        throw std::runtime_error("missing fmt/data chunk in " + path);

    const auto* fmt = reinterpret_cast<const WAVEFORMATEX*>(wave.format.data());
    if (size_t(fmt->cbSize) > wave.format.size() - sizeof(WAVEFORMATEX))
        throw std::runtime_error("invalid WAVEFORMATEX cbSize in " + path);
    if (fmt->wBitsPerSample != 16 || fmt->nChannels == 0 || fmt->nSamplesPerSec == 0)
        throw std::runtime_error("unsupported fixture PCM tuple in " + path);

    return wave;
}

static std::vector<uint8_t> convert(
    DriverProcFn driver_proc,
    DWORD driver_id,
    HDRVR driver_handle,
    ACMDRVSTREAMINSTANCE& stream,
    const WaveInput& wave,
    WAVEFORMATEX& pcm_format,
    bool require_full_input,
    size_t source_chunk_bytes,
    size_t destination_buffer_bytes)
{
    const size_t frame_bytes = size_t(pcm_format.nChannels) * 2u;
    if (destination_buffer_bytes < frame_bytes ||
        destination_buffer_bytes % frame_bytes != 0 ||
        destination_buffer_bytes > 0xffffffffu)
        throw std::runtime_error("invalid PCM destination buffer size");

    // Exercise the synchronous ACM streaming contract rather than passing the
    // entire compressed file in one conversion call. START is sent only on
    // the first chunk and END only on the final chunk.
    std::vector<uint8_t> decoded;
    size_t source_offset = 0;
    size_t conversion_calls = 0;
    bool first_call = true;
    bool end_flush_pending = false;
    bool drain_output = false;
    while (source_offset < wave.data.size() || end_flush_pending || drain_output)
    {
        const bool flush_call = source_offset == wave.data.size();
        const size_t remaining = wave.data.size() - source_offset;
        const size_t chunk_size = remaining < source_chunk_bytes ? remaining : source_chunk_bytes;
        const bool last_chunk = !flush_call && chunk_size != 0 && source_offset + chunk_size == wave.data.size();
        std::vector<uint8_t> output(destination_buffer_bytes);

        ACMDRVSTREAMHEADER header{};
        header.cbStruct = sizeof(header);
        // Keep a valid one-past-end pointer for the zero-length END flush call.
        header.pbSrc = const_cast<LPBYTE>(wave.data.data() + source_offset);
        header.cbSrcLength = static_cast<DWORD>(chunk_size);
        header.pbDst = output.data();
        header.cbDstLength = static_cast<DWORD>(output.size());
        header.fdwConvert = (first_call ? ACM_STREAMCONVERTF_START : 0) |
                            ((last_chunk || (flush_call && end_flush_pending)) ? ACM_STREAMCONVERTF_END : 0);

        ++conversion_calls;
        const LRESULT result = driver_proc(
            driver_id, driver_handle, ACMDM_STREAM_CONVERT,
            reinterpret_cast<LPARAM>(&stream), reinterpret_cast<LPARAM>(&header));
        if (result != MMSYSERR_NOERROR)
            throw std::runtime_error("ACMDM_STREAM_CONVERT failed: " + std::to_string(result));
        if (header.cbSrcLengthUsed > chunk_size)
            throw std::runtime_error("driver reported consuming more input than supplied");
        if (header.cbDstLengthUsed > destination_buffer_bytes)
            throw std::runtime_error("driver reported writing beyond the destination buffer");
        if (header.cbSrcLengthUsed == 0 && header.cbDstLengthUsed == 0) {
            if (source_offset == wave.data.size())
                break;
            throw std::runtime_error("ACM conversion made no progress");
        }

        source_offset += header.cbSrcLengthUsed;
        first_call = false;
        if (source_offset == wave.data.size() && !flush_call)
            end_flush_pending = true;
        const bool destination_full = header.cbDstLengthUsed == destination_buffer_bytes;
        output.resize(header.cbDstLengthUsed);
        if (!output.empty()) {
            if (output.size() % frame_bytes != 0)
                throw std::runtime_error("decoder returned a partial PCM frame");
            decoded.insert(decoded.end(), output.begin(), output.end());
        }
        if (flush_call && !destination_full)
            end_flush_pending = false;
        drain_output = source_offset == wave.data.size() && destination_full;
    }

    if (require_full_input && source_offset != wave.data.size())
        throw std::runtime_error("driver did not consume the complete compressed input");
    std::cout << "ACM chunked conversion: source_chunk_bytes=" << source_chunk_bytes
              << " destination_buffer_bytes=" << destination_buffer_bytes
              << " calls=" << conversion_calls << " output_bytes=" << decoded.size() << "\n";
    return decoded;
}

static void write_file(const std::string& path, const std::vector<uint8_t>& bytes)
{
    std::ofstream file(path.c_str(), std::ios::binary);
    if (!file)
        throw std::runtime_error("cannot create output: " + path);
    if (!bytes.empty())
        file.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    if (!file)
        throw std::runtime_error("failed writing output: " + path);
}

int main(int argc, char** argv)
{
    if (argc != 6 && argc != 7 && argc != 8)
    {
        std::cerr << "Usage: acm_seek_probe.exe <driver.dll> <input.wav> <initial.pcm> <replay.pcm> <expect-restart|expect-no-restart> [chunk-bytes] [destination-bytes]\n";
        return 2;
    }

    try
    {
        const std::string driver_path = argv[1];
        const std::string input_path = argv[2];
        const std::string initial_path = argv[3];
        const std::string replay_path = argv[4];
        const bool expect_restart = std::string(argv[5]) == "expect-restart";
        if (!expect_restart && std::string(argv[5]) != "expect-no-restart")
            throw std::runtime_error("invalid restart expectation");
        const size_t source_chunk_bytes = argc >= 7 ? static_cast<size_t>(std::stoul(argv[6])) : 4096u;
        const size_t requested_destination_bytes = argc == 8 ? static_cast<size_t>(std::stoul(argv[7])) : 0u;
        if (source_chunk_bytes == 0 || source_chunk_bytes > 65536u)
            throw std::runtime_error("chunk-bytes must be in the range 1..65536");

        WaveInput wave = read_wave(input_path);
        auto* source_format = reinterpret_cast<WAVEFORMATEX*>(wave.format.data());
        const size_t destination_buffer_bytes = requested_destination_bytes
            ? requested_destination_bytes
            : size_t(source_format->nSamplesPerSec) * source_format->nChannels * 2u * 16u;

        WAVEFORMATEX pcm{};
        pcm.wFormatTag = WAVE_FORMAT_PCM;
        pcm.nChannels = source_format->nChannels;
        pcm.nSamplesPerSec = source_format->nSamplesPerSec;
        pcm.wBitsPerSample = 16;
        pcm.nBlockAlign = static_cast<WORD>(pcm.nChannels * 2);
        pcm.nAvgBytesPerSec = pcm.nSamplesPerSec * pcm.nBlockAlign;
        pcm.cbSize = 0;

        HMODULE module = LoadLibraryA(driver_path.c_str());
        if (!module)
            throw std::runtime_error("LoadLibrary failed: " + std::to_string(GetLastError()));

        DriverProcFn driver_proc = reinterpret_cast<DriverProcFn>(GetProcAddress(module, "DriverProc"));
        if (!driver_proc)
        {
            FreeLibrary(module);
            throw std::runtime_error("DriverProc export not found");
        }

        HDRVR driver_handle = reinterpret_cast<HDRVR>(static_cast<ULONG_PTR>(0x1234));
        if (driver_proc(0, driver_handle, DRV_LOAD, 0, 0) == 0)
        {
            FreeLibrary(module);
            throw std::runtime_error("DRV_LOAD failed");
        }

        ACMDRVOPENDESC open_desc{};
        open_desc.cbStruct = sizeof(open_desc);
        open_desc.fccType = ACMDRIVERDETAILS_FCCTYPE_AUDIOCODEC;
        const LRESULT opened = driver_proc(
            0, driver_handle, DRV_OPEN, 0, reinterpret_cast<LPARAM>(&open_desc));
        if (opened == 0)
        {
            FreeLibrary(module);
            throw std::runtime_error("DRV_OPEN failed: " + std::to_string(open_desc.dwError));
        }
        const DWORD driver_id = static_cast<DWORD>(opened);

        ACMDRVSTREAMINSTANCE stream{};
        stream.cbStruct = sizeof(stream);
        stream.pwfxSrc = source_format;
        stream.pwfxDst = &pcm;
        stream.fdwOpen = 0;

        const LRESULT stream_opened = driver_proc(
            driver_id, driver_handle, ACMDM_STREAM_OPEN,
            reinterpret_cast<LPARAM>(&stream), 0);
        if (stream_opened != MMSYSERR_NOERROR)
        {
            driver_proc(driver_id, driver_handle, DRV_CLOSE, 0, 0);
            FreeLibrary(module);
            throw std::runtime_error("ACMDM_STREAM_OPEN failed: " + std::to_string(stream_opened));
        }

        std::vector<uint8_t> initial = convert(
            driver_proc, driver_id, driver_handle, stream, wave, pcm, true, source_chunk_bytes, destination_buffer_bytes);
        const uint64_t frame_bytes = uint64_t(pcm.nChannels) * 2u;
        const double duration = double(initial.size() / frame_bytes) / pcm.nSamplesPerSec;
        if (duration < 10.0 || duration > 13.0)
            throw std::runtime_error("unexpected decoded duration: " + std::to_string(duration));

        std::vector<uint8_t> replay = convert(
            driver_proc, driver_id, driver_handle, stream, wave, pcm, expect_restart, source_chunk_bytes, destination_buffer_bytes);

        if (expect_restart)
        {
            if (replay != initial)
                throw std::runtime_error("START replay PCM differs from the initial sequential decode");
        }
        else if (!replay.empty())
        {
            throw std::runtime_error("baseline unexpectedly restarted after EOS when START was sent");
        }

        write_file(initial_path, initial);
        write_file(replay_path, replay);

        std::cout << "PASS " << input_path
                  << " initial_bytes=" << initial.size()
                  << " replay_bytes=" << replay.size()
                  << " duration_seconds=" << duration
                  << " restart_variant=" << (expect_restart ? "START" : "baseline") << "\n";

        const LRESULT closed = driver_proc(
            driver_id, driver_handle, ACMDM_STREAM_CLOSE,
            reinterpret_cast<LPARAM>(&stream), 0);
        if (closed != MMSYSERR_NOERROR)
            throw std::runtime_error("ACMDM_STREAM_CLOSE failed: " + std::to_string(closed));
        driver_proc(driver_id, driver_handle, DRV_CLOSE, 0, 0);
        driver_proc(0, driver_handle, DRV_FREE, 0, 0);
        FreeLibrary(module);
        return 0;
    }
    catch (const std::exception& e)
    {
        std::cerr << "FAIL: " << e.what() << "\n";
        return 1;
    }
}
