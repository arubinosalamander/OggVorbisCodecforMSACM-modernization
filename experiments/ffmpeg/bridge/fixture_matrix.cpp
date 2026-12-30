#include "ovcm_ffmpeg_bridge.h"
#include "legacy_modes.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
using Bytes = std::vector<uint8_t>;

void require(bool condition, const std::string& message) {
    if (!condition)
        throw std::runtime_error(message);
}

uint16_t get16(const uint8_t* p) {
    return uint16_t(p[0]) | (uint16_t(p[1]) << 8);
}

uint32_t get32(const uint8_t* p) {
    return uint32_t(p[0]) | (uint32_t(p[1]) << 8) |
           (uint32_t(p[2]) << 16) | (uint32_t(p[3]) << 24);
}

void put16(Bytes& out, uint16_t value) {
    out.push_back(uint8_t(value));
    out.push_back(uint8_t(value >> 8));
}

void put32(Bytes& out, uint32_t value) {
    for (unsigned i = 0; i < 4; ++i)
        out.push_back(uint8_t(value >> (8 * i)));
}

void append(Bytes& out, const uint8_t* data, size_t size) {
    if (size)
        out.insert(out.end(), data, data + size);
}

void write_file(const std::filesystem::path& path, const Bytes& bytes) {
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    require(bool(file), "cannot open output: " + path.string());
    file.write(reinterpret_cast<const char*>(bytes.data()),
               static_cast<std::streamsize>(bytes.size()));
    require(bool(file), "cannot write output: " + path.string());
}

Bytes read_file(const std::filesystem::path& path) {
    std::ifstream file(path, std::ios::binary);
    require(bool(file), "cannot open input: " + path.string());
    return Bytes(std::istreambuf_iterator<char>(file),
                 std::istreambuf_iterator<char>());
}

struct Wave {
    Bytes format;
    Bytes data;
};

Wave read_wave(const std::filesystem::path& path) {
    const Bytes raw = read_file(path);
    require(raw.size() >= 12 &&
                std::equal(raw.begin(), raw.begin() + 4, "RIFF") &&
                std::equal(raw.begin() + 8, raw.begin() + 12, "WAVE"),
            path.string() + ": not RIFF/WAVE");
    const size_t riff_end = size_t(get32(raw.data() + 4)) + 8;
    require(riff_end <= raw.size() && riff_end >= 12,
            path.string() + ": invalid RIFF size");

    Wave result;
    size_t pos = 12;
    while (pos + 8 <= riff_end) {
        const uint32_t size = get32(raw.data() + pos + 4);
        const size_t payload = pos + 8;
        require(size <= riff_end - payload,
                path.string() + ": truncated RIFF chunk");
        if (std::equal(raw.begin() + static_cast<std::ptrdiff_t>(pos),
                       raw.begin() + static_cast<std::ptrdiff_t>(pos + 4), "fmt "))
            result.format.assign(raw.begin() + static_cast<std::ptrdiff_t>(payload),
                                 raw.begin() + static_cast<std::ptrdiff_t>(payload + size));
        else if (std::equal(raw.begin() + static_cast<std::ptrdiff_t>(pos),
                            raw.begin() + static_cast<std::ptrdiff_t>(pos + 4), "data"))
            result.data.assign(raw.begin() + static_cast<std::ptrdiff_t>(payload),
                               raw.begin() + static_cast<std::ptrdiff_t>(payload + size));
        pos = payload + size + (size & 1);
    }
    require(!result.format.empty() && !result.data.empty(),
            path.string() + ": missing fmt or data chunk");
    return result;
}

void write_wave(const std::filesystem::path& path, uint16_t tag,
                unsigned channels, unsigned rate, uint32_t average,
                const Bytes& extra, const Bytes& data) {
    require(extra.size() <= UINT16_MAX, "WAVEFORMATEX extra data too large");
    require(data.size() <= std::numeric_limits<uint32_t>::max() - 128,
            "WAVE data too large");
    Bytes format;
    put16(format, tag);
    put16(format, static_cast<uint16_t>(channels));
    put32(format, rate);
    put32(format, average);
    put16(format, tag == 1 ? static_cast<uint16_t>(channels * 2) : 1);
    put16(format, 16);
    put16(format, static_cast<uint16_t>(extra.size()));
    append(format, extra.data(), extra.size());

    Bytes out;
    append(out, reinterpret_cast<const uint8_t*>("RIFF"), 4);
    put32(out, 0);
    append(out, reinterpret_cast<const uint8_t*>("WAVEfmt "), 8);
    put32(out, static_cast<uint32_t>(format.size()));
    append(out, format.data(), format.size());
    if (format.size() & 1)
        out.push_back(0);
    append(out, reinterpret_cast<const uint8_t*>("data"), 4);
    put32(out, static_cast<uint32_t>(data.size()));
    append(out, data.data(), data.size());
    if (data.size() & 1)
        out.push_back(0);
    const uint32_t riff_size = static_cast<uint32_t>(out.size() - 8);
    for (unsigned i = 0; i < 4; ++i)
        out[4 + i] = uint8_t(riff_size >> (8 * i));
    write_file(path, out);
}

void bridge_check(int result, const std::string& operation) {
    if (result != 0)
        throw std::runtime_error(operation + ": " + ovcm_bridge_last_error());
}

Bytes decode_ovcm(const Wave& wave, const std::filesystem::path& path) {
    require(wave.format.size() >= 18,
            path.string() + ": short WAVEFORMATEX");
    const uint16_t tag = get16(wave.format.data());
    const unsigned channels = get16(wave.format.data() + 2);
    const unsigned rate = get32(wave.format.data() + 4);
    const uint32_t average = get32(wave.format.data() + 8);
    const uint16_t bits = get16(wave.format.data() + 14);
    const uint16_t extra_size = get16(wave.format.data() + 16);
    require(bits == 16 && extra_size <= wave.format.size() - 18,
            path.string() + ": invalid WAVEFORMATEX fields");

    ovcm_decoder* decoder = nullptr;
    bridge_check(ovcm_decoder_create(tag, rate, channels, average,
        wave.format.data() + 18, extra_size, &decoder), "decoder create");

    Bytes pcm;
    int64_t previous_end = -1;
    constexpr size_t chunk_size = 137;
    try {
        for (size_t offset = 0; offset < wave.data.size(); offset += chunk_size) {
            const size_t count = std::min(chunk_size, wave.data.size() - offset);
            uint8_t* output = nullptr;
            size_t output_size = 0;
            int64_t first_sample = -1;
            bridge_check(ovcm_decoder_push(decoder, wave.data.data() + offset,
                count, &output, &output_size, &first_sample), "decoder push");
            if (output_size) {
                require(first_sample >= 0, "decoder output has no granule position");
                require(output_size % (channels * 2) == 0,
                        "decoder returned an incomplete PCM frame");
                if (previous_end >= 0)
                    require(first_sample == previous_end,
                            "decoder PCM granule positions are discontinuous");
                previous_end = first_sample +
                    static_cast<int64_t>(output_size / (channels * 2));
                append(pcm, output, output_size);
            }
            ovcm_bridge_free(output);
        }
        bridge_check(ovcm_decoder_finish(decoder), "decoder finish");
    } catch (...) {
        ovcm_decoder_destroy(decoder);
        throw;
    }
    ovcm_decoder_destroy(decoder);
    require(!pcm.empty(), path.string() + ": decoded PCM is empty");
    return pcm;
}

Bytes encode_ovcm(const Bytes& pcm, uint16_t tag, unsigned rate,
                  unsigned channels, uint32_t average, Bytes& extra) {
    ovcm_encoder* encoder = nullptr;
    uint8_t* extra_data = nullptr;
    size_t extra_size = 0;
    bridge_check(ovcm_encoder_create(tag, rate, channels, average,
        &encoder, &extra_data, &extra_size), "encoder create");
    append(extra, extra_data, extra_size);
    ovcm_bridge_free(extra_data);

    Bytes compressed;
    constexpr size_t chunk_size = 4096 * 4;
    try {
        for (size_t offset = 0; offset < pcm.size(); offset += chunk_size) {
            const size_t count = std::min(chunk_size, pcm.size() - offset);
            uint8_t* output = nullptr;
            size_t output_size = 0;
            bridge_check(ovcm_encoder_push(encoder, pcm.data() + offset,
                count, 0, &output, &output_size), "encoder push");
            append(compressed, output, output_size);
            ovcm_bridge_free(output);

            output = nullptr;
            output_size = 0;
            bridge_check(ovcm_encoder_pad_to_rate(encoder, rate * channels * 2,
                average, 65536, 0, &output, &output_size), "encoder padding");
            append(compressed, output, output_size);
            ovcm_bridge_free(output);
        }

        uint8_t* output = nullptr;
        size_t output_size = 0;
        bridge_check(ovcm_encoder_push(encoder, nullptr, 0, 1,
            &output, &output_size), "encoder drain");
        append(compressed, output, output_size);
        ovcm_bridge_free(output);

        output = nullptr;
        output_size = 0;
        bridge_check(ovcm_encoder_pad_to_rate(encoder, rate * channels * 2,
            average, 65536, 1, &output, &output_size), "encoder final padding");
        append(compressed, output, output_size);
        ovcm_bridge_free(output);
    } catch (...) {
        ovcm_encoder_destroy(encoder);
        throw;
    }
    ovcm_encoder_destroy(encoder);
    require(!compressed.empty(), "encoder produced no compressed data");
    return compressed;
}

void write_pcm(const std::filesystem::path& path, unsigned channels,
               unsigned rate, const Bytes& pcm) {
    write_wave(path, 1, channels, rate, rate * channels * 2, {}, pcm);
}
}

int main(int argc, char** argv) {
    try {
        require(argc == 4,
            "usage: bridge_fixture_matrix <input-pcm.wav> <fixture-dir> <output-dir>");
        const std::filesystem::path input_path(argv[1]);
        const std::filesystem::path fixture_dir(argv[2]);
        const std::filesystem::path output_dir(argv[3]);
        std::filesystem::create_directories(output_dir);

        const Wave input = read_wave(input_path);
        require(input.format.size() >= 16 && get16(input.format.data()) == 1,
                "encode source is not PCM WAVE");
        const unsigned channels = get16(input.format.data() + 2);
        const unsigned rate = get32(input.format.data() + 4);
        require(get16(input.format.data() + 14) == 16 &&
                    channels == 2 && rate == 44100,
                "encode source must be stereo PCM16/44.1 kHz");
        const int profile_row = vorbis_mf::row(rate, channels);
        require(profile_row >= 0, "encode source profile is unsupported");
        const uint32_t average = vorbis_mf::bytes_per_sec[profile_row][10];

        const uint16_t tags[] = {0x674f, 0x6750, 0x6751,
                                 0x676f, 0x6770, 0x6771};
        for (uint16_t tag : tags) {
            char tag_text[5]{};
            std::snprintf(tag_text, sizeof(tag_text), "%04x", tag);
            const std::string name(tag_text);

            const auto original_path = fixture_dir / ("ovcm-" + name + ".wav");
            const Wave original = read_wave(original_path);
            const Bytes original_pcm = decode_ovcm(original, original_path);
            write_pcm(output_dir / ("fixture-decoded-" + name + ".wav"),
                      channels, rate, original_pcm);

            Bytes extra;
            const Bytes compressed = encode_ovcm(input.data, tag, rate,
                channels, average, extra);
            const auto encoded_path = output_dir / ("encoded-" + name + ".wav");
            write_wave(encoded_path, tag, channels, rate, average, extra, compressed);

            const Wave encoded = read_wave(encoded_path);
            const Bytes encoded_pcm = decode_ovcm(encoded, encoded_path);
            write_pcm(output_dir / ("encoded-decoded-" + name + ".wav"),
                      channels, rate, encoded_pcm);

            std::cout << "tag=0x" << name
                      << " original_fixture_pcm_frames=" << original_pcm.size() / 4
                      << " encoded_pcm_frames=" << encoded_pcm.size() / 4
                      << " compressed_bytes=" << compressed.size()
                      << " result=PASS\n";
        }
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << "\n";
        return 1;
    }
}
