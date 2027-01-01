#define NOMINMAX
#include <windows.h>
#include <mmsystem.h>
#include <mmreg.h>
#include <msacm.h>

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <vector>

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

static std::vector<uint8_t> convert_pass(
    HACMSTREAM stream,
    ACMSTREAMHEADER& header,
    std::vector<uint8_t>& source_buffer,
    std::vector<uint8_t>& destination_buffer,
    const WaveInput& wave,
    size_t source_chunk_bytes)
{
    std::vector<uint8_t> decoded;
    size_t source_offset = 0;
    size_t buffered_source = 0;
    bool first_call = true;
    size_t calls = 0;

    for (;;)
    {
        if (buffered_source == 0 && source_offset < wave.data.size())
        {
            buffered_source = std::min(source_chunk_bytes, wave.data.size() - source_offset);
            std::memcpy(source_buffer.data(), wave.data.data() + source_offset, buffered_source);
            source_offset += buffered_source;
        }

        const bool final_input_loaded = source_offset == wave.data.size();
        header.cbSrcLength = static_cast<DWORD>(buffered_source);
        header.cbSrcLengthUsed = 0;
        header.cbDstLength = static_cast<DWORD>(destination_buffer.size());
        header.cbDstLengthUsed = 0;

        DWORD flags = first_call ? ACM_STREAMCONVERTF_START : 0;
        if (final_input_loaded)
            flags |= ACM_STREAMCONVERTF_END;

        const MMRESULT result = acmStreamConvert(stream, &header, flags);
        ++calls;
        if (result != MMSYSERR_NOERROR)
            throw std::runtime_error("acmStreamConvert failed: " + std::to_string(result));
        if (header.cbSrcLengthUsed > buffered_source)
            throw std::runtime_error("ACM Manager reported consuming more source than supplied");
        if (header.cbDstLengthUsed > destination_buffer.size())
            throw std::runtime_error("ACM Manager reported writing beyond the destination buffer");

        const size_t consumed = header.cbSrcLengthUsed;
        if (consumed != 0)
        {
            buffered_source -= consumed;
            if (buffered_source != 0)
                std::memmove(source_buffer.data(), source_buffer.data() + consumed, buffered_source);
        }

        if (header.cbDstLengthUsed != 0)
        {
            decoded.insert(
                decoded.end(),
                destination_buffer.begin(),
                destination_buffer.begin() + header.cbDstLengthUsed);
        }

        first_call = false;
        if (calls > 100000)
            throw std::runtime_error("ACM Manager decoder exceeded drain-call safety limit");

        if (consumed == 0 && header.cbDstLengthUsed == 0)
        {
            if (buffered_source == 0 && source_offset == wave.data.size())
                break;
            throw std::runtime_error("ACM Manager conversion made no progress");
        }
    }

    const size_t frame_bytes = size_t(reinterpret_cast<const WAVEFORMATEX*>(wave.format.data())->nChannels) * 2u;
    if (decoded.size() % frame_bytes != 0)
        throw std::runtime_error("ACM Manager returned a partial PCM frame");

    std::cout << "ACM Manager conversion: source_chunk_bytes=" << source_chunk_bytes
              << " destination_buffer_bytes=" << destination_buffer.size()
              << " calls=" << calls << " output_bytes=" << decoded.size() << "\n";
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
    if (argc != 6 && argc != 7 && argc != 8 && argc != 9)
    {
        std::cerr << "Usage: acm_manager_probe.exe <driver.dll> <input.wav> <initial.pcm> <replay.pcm> "
                     "<expect-restart|expect-no-restart> [chunk-bytes] [destination-bytes] [allow-truncated|allow-partial|allow-any-duration|allow-empty]\n";
        return 2;
    }

    HMODULE module = nullptr;
    HACMDRIVERID driver_id = nullptr;
    HACMDRIVER driver = nullptr;
    HACMSTREAM stream = nullptr;
    ACMSTREAMHEADER header{};
    bool header_prepared = false;
    DWORD prepared_source_capacity = 0;
    DWORD prepared_destination_capacity = 0;

    try
    {
        const std::string driver_path = argv[1];
        const std::string input_path = argv[2];
        const std::string initial_path = argv[3];
        const std::string replay_path = argv[4];
        const std::string expectation = argv[5];
        if (expectation != "expect-restart" && expectation != "expect-no-restart")
            throw std::runtime_error("invalid restart expectation");

        const size_t source_chunk_bytes = argc >= 7 ? static_cast<size_t>(std::stoul(argv[6])) : 4096u;
        const size_t requested_destination_bytes = argc >= 8 ? static_cast<size_t>(std::stoul(argv[7])) : 4096u;
        const std::string output_policy = argc == 9 ? std::string(argv[8]) : std::string();
        const bool allow_truncated = output_policy == "allow-truncated";
        const bool allow_partial = output_policy == "allow-partial";
        const bool allow_any_duration = output_policy == "allow-any-duration";
        const bool allow_empty = output_policy == "allow-empty";
        if (argc == 9 && !allow_truncated && !allow_partial && !allow_any_duration && !allow_empty)
            throw std::runtime_error("ninth argument must be allow-truncated, allow-partial, or allow-any-duration");
        if (source_chunk_bytes == 0 || source_chunk_bytes > 65536u)
            throw std::runtime_error("chunk-bytes must be in the range 1..65536");
        if (requested_destination_bytes == 0 || requested_destination_bytes > 65536u)
            throw std::runtime_error("destination-bytes must be in the range 1..65536");

        WaveInput wave = read_wave(input_path);
        auto* source_format = reinterpret_cast<WAVEFORMATEX*>(wave.format.data());

        WAVEFORMATEX pcm{};
        pcm.wFormatTag = WAVE_FORMAT_PCM;
        pcm.nChannels = source_format->nChannels;
        pcm.nSamplesPerSec = source_format->nSamplesPerSec;
        pcm.wBitsPerSample = 16;
        pcm.nBlockAlign = static_cast<WORD>(pcm.nChannels * 2);
        pcm.nAvgBytesPerSec = pcm.nSamplesPerSec * pcm.nBlockAlign;
        pcm.cbSize = 0;

        module = LoadLibraryA(driver_path.c_str());
        if (!module)
            throw std::runtime_error("LoadLibrary failed: " + std::to_string(GetLastError()));

        auto driver_proc = reinterpret_cast<ACMDRIVERPROC>(GetProcAddress(module, "DriverProc"));
        if (!driver_proc)
            throw std::runtime_error("DriverProc export not found");

        // FUNCTION + LOCAL adds the callback only to this process; no registry or system install is used.
        MMRESULT result = acmDriverAdd(
            &driver_id,
            reinterpret_cast<HINSTANCE>(module),
            reinterpret_cast<LPARAM>(driver_proc),
            0,
            ACM_DRIVERADDF_FUNCTION | ACM_DRIVERADDF_LOCAL);
        if (result != MMSYSERR_NOERROR)
            throw std::runtime_error("acmDriverAdd failed: " + std::to_string(result));

        result = acmDriverOpen(&driver, driver_id, 0);
        if (result != MMSYSERR_NOERROR)
            throw std::runtime_error("acmDriverOpen failed: " + std::to_string(result));

        result = acmStreamOpen(
            &stream,
            driver,
            source_format,
            &pcm,
            nullptr,
            0,
            0,
            ACM_STREAMOPENF_NONREALTIME);
        if (result != MMSYSERR_NOERROR)
            throw std::runtime_error("acmStreamOpen failed: " + std::to_string(result));

        std::vector<uint8_t> source_buffer(source_chunk_bytes);
        std::vector<uint8_t> destination_buffer(requested_destination_bytes);
        header.cbStruct = sizeof(header);
        header.pbSrc = source_buffer.data();
        header.cbSrcLength = static_cast<DWORD>(source_buffer.size());
        header.pbDst = destination_buffer.data();
        header.cbDstLength = static_cast<DWORD>(destination_buffer.size());
        prepared_source_capacity = header.cbSrcLength;
        prepared_destination_capacity = header.cbDstLength;

        result = acmStreamPrepareHeader(stream, &header, 0);
        if (result != MMSYSERR_NOERROR)
            throw std::runtime_error("acmStreamPrepareHeader failed: " + std::to_string(result));
        header_prepared = true;

        std::vector<uint8_t> initial = convert_pass(
            stream, header, source_buffer, destination_buffer, wave, source_chunk_bytes);
        const uint64_t frame_bytes = uint64_t(pcm.nChannels) * 2u;
        const double duration = double(initial.size() / frame_bytes) / pcm.nSamplesPerSec;
        if (allow_empty) {
            // Zero-output cells are recorded as legacy decoder limitations.
        } else if (allow_any_duration) {
            if (duration < 0.1)
                throw std::runtime_error("expected a non-empty complete decode, duration: " + std::to_string(duration));
        } else if (allow_truncated) {
            if (duration < 0.1 || duration >= 0.95)
                throw std::runtime_error("expected a partial truncated-stream decode, duration: " + std::to_string(duration));
        } else if (allow_partial) {
            if (duration < 0.1 || duration > 1.05)
                throw std::runtime_error("expected a non-empty partial/corrupt-stream decode, duration: " + std::to_string(duration));
        } else if (duration < 0.95 || duration > 1.05) {
            throw std::runtime_error("expected a one-second profile fixture, decoded duration: " + std::to_string(duration));
        }

        std::vector<uint8_t> replay = convert_pass(
            stream, header, source_buffer, destination_buffer, wave, source_chunk_bytes);

        if (expectation == "expect-restart")
        {
            if (replay != initial)
                throw std::runtime_error("ACM Manager START replay differs from initial sequential decode");
        }
        else if (!replay.empty())
        {
            throw std::runtime_error("ACM Manager baseline unexpectedly replayed after EOS");
        }

        write_file(initial_path, initial);
        write_file(replay_path, replay);

        std::cout << (allow_empty && initial.empty() ? "OBSERVED_EMPTY " : "PASS ")
                  << input_path
                  << " initial_bytes=" << initial.size()
                  << " replay_bytes=" << replay.size()
                  << " duration_seconds=" << duration
                  << " restart_variant=" << expectation
                  << " output_policy=" << (output_policy.empty() ? "complete" : output_policy) << "\n";

        header.cbSrcLength = prepared_source_capacity;
        header.cbDstLength = prepared_destination_capacity;
        result = acmStreamUnprepareHeader(stream, &header, 0);
        if (result != MMSYSERR_NOERROR)
            throw std::runtime_error("acmStreamUnprepareHeader failed: " + std::to_string(result));
        header_prepared = false;

        result = acmStreamClose(stream, 0);
        if (result != MMSYSERR_NOERROR)
            throw std::runtime_error("acmStreamClose failed: " + std::to_string(result));
        stream = nullptr;

        result = acmDriverClose(driver, 0);
        if (result != MMSYSERR_NOERROR)
            throw std::runtime_error("acmDriverClose failed: " + std::to_string(result));
        driver = nullptr;

        result = acmDriverRemove(driver_id, 0);
        if (result != MMSYSERR_NOERROR)
            throw std::runtime_error("acmDriverRemove failed: " + std::to_string(result));
        driver_id = nullptr;

        FreeLibrary(module);
        module = nullptr;
        return 0;
    }
    catch (const std::exception& e)
    {
        if (header_prepared && stream)
        {
            header.cbSrcLength = prepared_source_capacity;
            header.cbDstLength = prepared_destination_capacity;
            acmStreamUnprepareHeader(stream, &header, 0);
        }
        if (stream)
            acmStreamClose(stream, 0);
        if (driver)
            acmDriverClose(driver, 0);
        if (driver_id)
            acmDriverRemove(driver_id, 0);
        if (module)
            FreeLibrary(module);
        std::cerr << "FAIL: " << e.what() << "\n";
        return 1;
    }
}
