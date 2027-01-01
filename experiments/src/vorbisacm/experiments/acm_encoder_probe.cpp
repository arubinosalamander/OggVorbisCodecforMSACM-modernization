#define NOMINMAX
#include <windows.h>
#include <mmsystem.h>
#include <mmreg.h>
#include <msacm.h>

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <vector>

struct WaveInput {
    std::vector<uint8_t> format;
    std::vector<uint8_t> data;
};

static uint16_t read_u16(const uint8_t* p) {
    return uint16_t(p[0]) | (uint16_t(p[1]) << 8);
}

static uint32_t read_u32(const uint8_t* p) {
    return uint32_t(p[0]) | (uint32_t(p[1]) << 8) |
           (uint32_t(p[2]) << 16) | (uint32_t(p[3]) << 24);
}

static void append_u16(std::vector<uint8_t>& out, uint16_t value) {
    out.push_back(uint8_t(value));
    out.push_back(uint8_t(value >> 8));
}

static void append_u32(std::vector<uint8_t>& out, uint32_t value) {
    for (unsigned i = 0; i < 4; ++i)
        out.push_back(uint8_t(value >> (8 * i)));
}

static void append_bytes(std::vector<uint8_t>& out, const uint8_t* data, size_t size) {
    if (size)
        out.insert(out.end(), data, data + size);
}

static WaveInput read_wave(const std::string& path) {
    std::ifstream file(path.c_str(), std::ios::binary);
    if (!file)
        throw std::runtime_error("cannot open WAV: " + path);
    std::vector<uint8_t> bytes(
        (std::istreambuf_iterator<char>(file)),
        std::istreambuf_iterator<char>());
    if (bytes.size() < 12 ||
        std::memcmp(bytes.data(), "RIFF", 4) != 0 ||
        std::memcmp(bytes.data() + 8, "WAVE", 4) != 0)
        throw std::runtime_error("not a RIFF/WAVE file: " + path);

    const size_t riff_end = std::min<size_t>(
        bytes.size(), size_t(read_u32(bytes.data() + 4)) + 8);
    WaveInput wave;
    size_t pos = 12;
    while (pos + 8 <= riff_end) {
        const uint32_t size = read_u32(bytes.data() + pos + 4);
        const size_t payload = pos + 8;
        if (size > riff_end - payload)
            throw std::runtime_error("truncated RIFF chunk in " + path);
        if (std::memcmp(bytes.data() + pos, "fmt ", 4) == 0)
            wave.format.assign(bytes.begin() + payload, bytes.begin() + payload + size);
        else if (std::memcmp(bytes.data() + pos, "data", 4) == 0)
            wave.data.assign(bytes.begin() + payload, bytes.begin() + payload + size);
        pos = payload + size + (size & 1);
    }
    if (wave.format.size() < 16 || wave.data.empty())
        throw std::runtime_error("missing fmt/data chunk in " + path);
    return wave;
}

static void write_file(const std::string& path, const std::vector<uint8_t>& bytes) {
    std::ofstream file(path.c_str(), std::ios::binary | std::ios::trunc);
    if (!file)
        throw std::runtime_error("cannot create output: " + path);
    if (!bytes.empty())
        file.write(reinterpret_cast<const char*>(bytes.data()),
                   static_cast<std::streamsize>(bytes.size()));
    if (!file)
        throw std::runtime_error("failed writing output: " + path);
}

static void write_ovcm_wave(
    const std::string& path,
    const std::vector<uint8_t>& format,
    const std::vector<uint8_t>& data,
    uint32_t sample_frames) {
    if (format.size() < sizeof(WAVEFORMATEX) ||
        data.size() > UINT32_MAX - 128 || sample_frames == 0)
        throw std::runtime_error("invalid output WAVE sizes/sample count");

    std::vector<uint8_t> out;
    append_bytes(out, reinterpret_cast<const uint8_t*>("RIFF"), 4);
    append_u32(out, 0);
    append_bytes(out, reinterpret_cast<const uint8_t*>("WAVEfmt "), 8);
    append_u32(out, static_cast<uint32_t>(format.size()));
    append_bytes(out, format.data(), format.size());
    if (format.size() & 1)
        out.push_back(0);
    append_bytes(out, reinterpret_cast<const uint8_t*>("fact"), 4);
    append_u32(out, 4);
    append_u32(out, sample_frames);
    append_bytes(out, reinterpret_cast<const uint8_t*>("data"), 4);
    append_u32(out, static_cast<uint32_t>(data.size()));
    append_bytes(out, data.data(), data.size());
    if (data.size() & 1)
        out.push_back(0);
    const uint32_t riff_size = static_cast<uint32_t>(out.size() - 8);
    for (unsigned i = 0; i < 4; ++i)
        out[4 + i] = uint8_t(riff_size >> (8 * i));
    write_file(path, out);
}

struct OggSummary {
    bool first_audio_page_bos = false;
    bool first_packet_is_vorbis_id = false;
    bool eos = false;
    uint64_t final_granule = 0;
    size_t audio_pages = 0;
};

static uint64_t read_u64(const uint8_t* p) {
    return uint64_t(read_u32(p)) | (uint64_t(read_u32(p + 4)) << 32);
}

static OggSummary inspect_audio_ogg(const std::vector<uint8_t>& data) {
    OggSummary summary;
    size_t pos = 0;
    while (pos + 27 <= data.size()) {
        if (std::memcmp(data.data() + pos, "OggS", 4) != 0)
            throw std::runtime_error("invalid Ogg capture pattern in encoder output");
        const size_t segments = data[pos + 26];
        if (pos + 27 + segments > data.size())
            throw std::runtime_error("truncated Ogg lacing table");
        size_t body_size = 0;
        for (size_t i = 0; i < segments; ++i)
            body_size += data[pos + 27 + i];
        const size_t page_size = 27 + segments + body_size;
        if (page_size > data.size() - pos)
            throw std::runtime_error("truncated Ogg page in encoder output");

        const uint32_t serial = read_u32(data.data() + pos + 14);
        if (serial == 0) {
            if (summary.audio_pages == 0) {
                summary.first_audio_page_bos = (data[pos + 5] & 0x02) != 0;
                const size_t body = pos + 27 + segments;
                summary.first_packet_is_vorbis_id =
                    body_size >= 7 && data[body] == 0x01 &&
                    std::memcmp(data.data() + body + 1, "vorbis", 6) == 0;
            }
            ++summary.audio_pages;
            summary.final_granule = read_u64(data.data() + pos + 6);
            if ((data[pos + 5] & 0x04) != 0)
                summary.eos = true;
        }
        pos += page_size;
    }
    if (summary.audio_pages == 0)
        throw std::runtime_error("no audio logical-stream pages in ACM output");
    return summary;
}

static size_t count_extra_ogg_pages(const std::vector<uint8_t>& format) {
    if (format.size() < sizeof(WAVEFORMATEX) + 8)
        return 0;
    const auto* wfx = reinterpret_cast<const WAVEFORMATEX*>(format.data());
    size_t pos = sizeof(WAVEFORMATEX) + 8;
    const size_t end = sizeof(WAVEFORMATEX) + wfx->cbSize;
    size_t pages = 0;
    while (pos + 27 <= end && pos + 27 <= format.size() &&
           std::memcmp(format.data() + pos, "OggS", 4) == 0) {
        const size_t segments = format[pos + 26];
        if (pos + 27 + segments > end || pos + 27 + segments > format.size())
            break;
        size_t body = 0;
        for (size_t i = 0; i < segments; ++i)
            body += format[pos + 27 + i];
        const size_t page_size = 27 + segments + body;
        if (page_size > end - pos || page_size > format.size() - pos)
            break;
        ++pages;
        pos += page_size;
    }
    return pages;
}

static std::vector<uint8_t> get_destination_format(HACMDRIVER driver, DWORD tag, DWORD profile_index) {
    std::vector<uint8_t> storage(65536, 0);
    auto* wfx = reinterpret_cast<WAVEFORMATEX*>(storage.data());

    ACMFORMATDETAILS details{};
    details.cbStruct = sizeof(details);
    if (profile_index >= 88)
        throw std::runtime_error("profile index must be in the range 0..87");
    details.dwFormatIndex = profile_index;
    details.dwFormatTag = tag;
    details.pwfx = wfx;
    details.cbwfx = static_cast<DWORD>(storage.size());

    const MMRESULT result = acmFormatDetails(driver, &details, ACM_FORMATDETAILSF_INDEX);
    if (result != MMSYSERR_NOERROR)
        throw std::runtime_error("acmFormatDetails failed for tag " +
                                 std::to_string(tag) + ": " + std::to_string(result));
    static const DWORD rates[] = {48000, 44100, 22050, 11025};
    static const WORD channels[] = {2, 1};
    const DWORD group = profile_index / 11;
    if (wfx->wFormatTag != tag || wfx->nSamplesPerSec != rates[group / 2] ||
        wfx->nChannels != channels[group % 2] || wfx->wBitsPerSample != 16 ||
        wfx->cbSize > storage.size() - sizeof(WAVEFORMATEX))
        throw std::runtime_error("ACM returned an unexpected destination profile");
    storage.resize(sizeof(WAVEFORMATEX) + wfx->cbSize);
    return storage;
}

static std::vector<uint8_t> encode(
    HACMDRIVER driver,
    const WAVEFORMATEX& source_format,
    const std::vector<uint8_t>& source_data,
    const std::vector<uint8_t>& destination_format) {
    auto* destination_wfx =
        reinterpret_cast<WAVEFORMATEX*>(const_cast<uint8_t*>(destination_format.data()));
    auto* mutable_source = const_cast<WAVEFORMATEX*>(&source_format);
    HACMSTREAM stream = nullptr;
    MMRESULT result = acmStreamOpen(
        &stream, driver, mutable_source, destination_wfx,
        nullptr, 0, 0, ACM_STREAMOPENF_NONREALTIME);
    if (result != MMSYSERR_NOERROR)
        throw std::runtime_error("acmStreamOpen encode failed: " + std::to_string(result));

    std::vector<uint8_t> source_buffer(4096);
    std::vector<uint8_t> destination_buffer(65536);
    ACMSTREAMHEADER header{};
    header.cbStruct = sizeof(header);
    header.pbSrc = source_buffer.data();
    header.cbSrcLength = static_cast<DWORD>(source_buffer.size());
    header.pbDst = destination_buffer.data();
    header.cbDstLength = static_cast<DWORD>(destination_buffer.size());

    result = acmStreamPrepareHeader(stream, &header, 0);
    if (result != MMSYSERR_NOERROR) {
        acmStreamClose(stream, 0);
        throw std::runtime_error("acmStreamPrepareHeader failed: " + std::to_string(result));
    }

    std::vector<uint8_t> encoded;
    size_t source_offset = 0;
    size_t buffered_source = 0;
    bool first_call = true;
    size_t calls = 0;
    try {
        for (;;) {
            if (buffered_source == 0 && source_offset < source_data.size()) {
                buffered_source = std::min(source_buffer.size(),
                                           source_data.size() - source_offset);
                std::memcpy(source_buffer.data(),
                            source_data.data() + source_offset, buffered_source);
                source_offset += buffered_source;
            }

            const bool final_input_loaded = source_offset == source_data.size();
            header.cbSrcLength = static_cast<DWORD>(buffered_source);
            header.cbSrcLengthUsed = 0;
            header.cbDstLength = static_cast<DWORD>(destination_buffer.size());
            header.cbDstLengthUsed = 0;

            DWORD flags = first_call ? ACM_STREAMCONVERTF_START : 0;
            if (final_input_loaded)
                flags |= ACM_STREAMCONVERTF_END;

            result = acmStreamConvert(stream, &header, flags);
            ++calls;
            if (result != MMSYSERR_NOERROR)
                throw std::runtime_error("acmStreamConvert encode failed: " +
                                         std::to_string(result));
            if (header.cbSrcLengthUsed > buffered_source ||
                header.cbDstLengthUsed > destination_buffer.size())
                throw std::runtime_error("ACM Manager reported an invalid buffer length");

            const size_t consumed = header.cbSrcLengthUsed;
            if (consumed != 0) {
                buffered_source -= consumed;
                if (buffered_source != 0)
                    std::memmove(source_buffer.data(),
                                 source_buffer.data() + consumed, buffered_source);
            }
            if (header.cbDstLengthUsed != 0) {
                encoded.insert(encoded.end(), destination_buffer.begin(),
                    destination_buffer.begin() + header.cbDstLengthUsed);
            }

            first_call = false;
            if (calls > 100000)
                throw std::runtime_error("ACM encoder exceeded drain-call safety limit");
            if (consumed == 0 && header.cbDstLengthUsed == 0) {
                if (buffered_source == 0 && source_offset == source_data.size())
                    break;
                throw std::runtime_error("ACM Manager encoder made no progress");
            }
        }
    } catch (...) {
        header.cbSrcLength = static_cast<DWORD>(source_buffer.size());
        header.cbDstLength = static_cast<DWORD>(destination_buffer.size());
        acmStreamUnprepareHeader(stream, &header, 0);
        acmStreamClose(stream, 0);
        throw;
    }

    header.cbSrcLength = static_cast<DWORD>(source_buffer.size());
    header.cbDstLength = static_cast<DWORD>(destination_buffer.size());
    result = acmStreamUnprepareHeader(stream, &header, 0);
    if (result != MMSYSERR_NOERROR) {
        acmStreamClose(stream, 0);
        throw std::runtime_error("acmStreamUnprepareHeader failed: " +
                                 std::to_string(result));
    }
    result = acmStreamClose(stream, 0);
    if (result != MMSYSERR_NOERROR)
        throw std::runtime_error("acmStreamClose failed: " + std::to_string(result));

    if (encoded.empty())
        throw std::runtime_error("ACM encoder produced no output");
    std::cout << "ACM encoder calls=" << calls
              << " source_bytes=" << source_data.size()
              << " compressed_bytes=" << encoded.size() << "\n";
    return encoded;
}

int main(int argc, char** argv) {
    HMODULE module = nullptr;
    HACMDRIVERID driver_id = nullptr;
    HACMDRIVER driver = nullptr;
    try {
        if (argc != 6 && argc != 7) {
            std::cerr << "Usage: acm_encoder_probe.exe <driver.acm> <input-pcm.wav> <tag-hex> <output.wav> <profile-index> [mode1|mode2|mode3]\\n";
            return 2;
        }
        const std::string driver_path = argv[1];
        const std::string input_path = argv[2];
        const std::string tag_text = argv[3];
        const std::string output_path = argv[4];
        const DWORD tag = static_cast<DWORD>(std::stoul(tag_text, nullptr, 16));
        const DWORD profile_index = static_cast<DWORD>(std::stoul(argv[5]));
        const DWORD valid_tags[] = {0x674f, 0x6750, 0x6751, 0x676f, 0x6770, 0x6771};
        if (std::find(std::begin(valid_tags), std::end(valid_tags), tag) == std::end(valid_tags))
            throw std::runtime_error("unsupported Vorbis ACM tag");

        const WaveInput input = read_wave(input_path);
        WAVEFORMATEX source{};
        source.wFormatTag = read_u16(input.format.data());
        source.nChannels = read_u16(input.format.data() + 2);
        source.nSamplesPerSec = read_u32(input.format.data() + 4);
        source.nAvgBytesPerSec = read_u32(input.format.data() + 8);
        source.nBlockAlign = read_u16(input.format.data() + 12);
        source.wBitsPerSample = read_u16(input.format.data() + 14);
        source.cbSize = input.format.size() >= sizeof(WAVEFORMATEX)
            ? read_u16(input.format.data() + 16) : 0;
        if (source.wFormatTag != WAVE_FORMAT_PCM ||
            (source.nChannels != 1 && source.nChannels != 2) ||
            source.wBitsPerSample != 16 || source.nBlockAlign != source.nChannels * 2 ||
            input.data.size() % source.nBlockAlign != 0)
            throw std::runtime_error("input must be mono/stereo PCM16 WAVE");

        module = LoadLibraryA(driver_path.c_str());
        if (!module)
            throw std::runtime_error("LoadLibrary failed: " + std::to_string(GetLastError()));
        auto driver_proc = reinterpret_cast<ACMDRIVERPROC>(GetProcAddress(module, "DriverProc"));
        if (!driver_proc)
            throw std::runtime_error("DriverProc export not found");

        MMRESULT result = acmDriverAdd(
            &driver_id, reinterpret_cast<HINSTANCE>(module),
            reinterpret_cast<LPARAM>(driver_proc), 0,
            ACM_DRIVERADDF_FUNCTION | ACM_DRIVERADDF_LOCAL);
        if (result != MMSYSERR_NOERROR)
            throw std::runtime_error("acmDriverAdd failed: " + std::to_string(result));
        result = acmDriverOpen(&driver, driver_id, 0);
        if (result != MMSYSERR_NOERROR)
            throw std::runtime_error("acmDriverOpen failed: " + std::to_string(result));

        const std::vector<uint8_t> format = get_destination_format(driver, tag, profile_index);
        const auto* destination_wfx = reinterpret_cast<const WAVEFORMATEX*>(format.data());
        if (source.nSamplesPerSec != destination_wfx->nSamplesPerSec ||
            source.nChannels != destination_wfx->nChannels ||
            source.wBitsPerSample != destination_wfx->wBitsPerSample)
            throw std::runtime_error("PCM fixture does not match selected ACM profile index");
        const std::vector<uint8_t> encoded =
            encode(driver, source, input.data, format);
        const size_t expected_frames = input.data.size() / source.nBlockAlign;
        if (expected_frames > UINT32_MAX)
            throw std::runtime_error("PCM fixture exceeds the WAVE fact sample-count limit");
        // Preserve the checked-in legacy corpus' fact convention: PLUS tags
        // carry 9792, while non-PLUS tags carry the full PCM sample count.
        // The PLUS fact value is not the stream duration; the Ogg EOS granule
        // and the source PCM fixture are the duration authorities.
        const uint32_t fact_count = (tag == 0x676f || tag == 0x6770 || tag == 0x6771)
            ? 9792u : static_cast<uint32_t>(expected_frames);
        write_ovcm_wave(output_path, format, encoded, fact_count);

        const auto* output_wfx =
            reinterpret_cast<const WAVEFORMATEX*>(format.data());
        const bool first_page_is_ogg = encoded.size() >= 27 &&
            std::memcmp(encoded.data(), "OggS", 4) == 0;
        if (!first_page_is_ogg)
            throw std::runtime_error("encoded payload does not begin with an Ogg page");
        const size_t extra_pages = count_extra_ogg_pages(format);
        const OggSummary ogg = inspect_audio_ogg(encoded);
        const size_t expected_extra_pages =
            (tag == 0x6750 || tag == 0x6770) ? 2u : 0u;
        const bool inband_headers = ogg.first_audio_page_bos && ogg.first_packet_is_vorbis_id;
        if (argc == 7) {
            const std::string expected = argv[6];
            // Historical COggVorbisEncode::Create() derives its mode flags from
            // the PCM source tag, not the compressed destination tag. In the
            // normal PCM->ACM path those flags remain clear, so all six tags
            // retain their in-band BOS/header pages. Mode 2 alone duplicates
            // the two header pages in WAVEFORMATEX extra data.
            if (!inband_headers)
                throw std::runtime_error("all six historical ACM tags must retain in-band Vorbis headers");
            if (expected == "mode1" && extra_pages != 0)
                throw std::runtime_error("Mode 1 must carry no duplicate header pages in WAVE extra data");
            if (expected == "mode2" && extra_pages != 2)
                throw std::runtime_error("Mode 2 must carry two duplicate header pages in WAVE extra data");
            if (expected == "mode3" && extra_pages != 0)
                throw std::runtime_error("Mode 3 must carry no duplicate header pages in WAVE extra data");
            if (expected != "mode1" && expected != "mode2" && expected != "mode3")
                throw std::runtime_error("unknown expected header layout");
        }
        if (extra_pages != expected_extra_pages)
            throw std::runtime_error("historical ACM WAVEFORMATEX extra-page count disagrees with tag"); else if (!inband_headers) {
            throw std::runtime_error("historical baseline encoder did not emit in-band Vorbis BOS/header pages");
        }
        if (extra_pages != expected_extra_pages)
            throw std::runtime_error("unexpected number of Ogg pages in WAVEFORMATEX extra data");
        if (!ogg.eos || ogg.final_granule != expected_frames)
            throw std::runtime_error("original ACM encoder did not flush the complete PCM duration: granule=" +
                                     std::to_string(ogg.final_granule) +
                                     " expected=" + std::to_string(expected_frames));

        std::cout << "PASS profile_index=" << profile_index
                  << " rate=" << destination_wfx->nSamplesPerSec
                  << " channels=" << destination_wfx->nChannels
                  << " quality=" << (profile_index % 11) / 10.0
                  << " tag=0x" << tag_text
                  << " nAvgBytesPerSec=" << output_wfx->nAvgBytesPerSec
                  << " cbSize=" << output_wfx->cbSize
                  << " extra_ogg_pages=" << extra_pages
                  << " inband_BOS=" << (ogg.first_audio_page_bos ? "true" : "false")
                  << " inband_VorbisID=" << (ogg.first_packet_is_vorbis_id ? "true" : "false")
                  << " audio_pages=" << ogg.audio_pages
                  << " audio_EOS=true"
                  << " final_granule=" << ogg.final_granule
                  << " expected_frames=" << expected_frames
                  << " output=" << output_path << "\n";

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
    } catch (const std::exception& error) {
        if (driver)
            acmDriverClose(driver, 0);
        if (driver_id)
            acmDriverRemove(driver_id, 0);
        if (module)
            FreeLibrary(module);
        std::cerr << "FAIL: " << error.what() << "\n";
        return 1;
    }
}
