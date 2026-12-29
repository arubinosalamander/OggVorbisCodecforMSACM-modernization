#include "legacy_wave_format.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>

namespace {
using vorbis_mf::Bytes;

Bytes read_file(const char* path) {
    std::ifstream file(path, std::ios::binary);
    if (!file) throw std::runtime_error(std::string("cannot open ") + path);
    return Bytes(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
}

uint32_t le32(const uint8_t* p) {
    return uint32_t(p[0]) | (uint32_t(p[1]) << 8) |
           (uint32_t(p[2]) << 16) | (uint32_t(p[3]) << 24);
}

Bytes wav_chunk(const char* path, const char* wanted) {
    const Bytes file = read_file(path);
    if (file.size() < 12 || std::memcmp(file.data(), "RIFF", 4) != 0 ||
        std::memcmp(file.data() + 8, "WAVE", 4) != 0)
        throw std::runtime_error(std::string(path) + " is not RIFF/WAVE");
    Bytes result;
    size_t offset = 12;
    while (offset + 8 <= file.size()) {
        const uint32_t size = le32(file.data() + offset + 4);
        const size_t payload = offset + 8;
        if (size > file.size() - payload)
            throw std::runtime_error(std::string(path) + " has a truncated chunk");
        if (std::memcmp(file.data() + offset, wanted, 4) == 0)
            result.insert(result.end(), file.begin() + payload,
                          file.begin() + payload + size);
        offset = payload + size + (size & 1);
    }
    if (result.empty()) throw std::runtime_error(std::string(path) + " has no requested chunk");
    return result;
}

void validate_pcm_format(const char* path) {
    const Bytes fmt = wav_chunk(path, "fmt ");
    if (fmt.size() < 16 || fmt[0] != 1 || fmt[1] != 0 ||
        fmt[2] != 2 || fmt[3] != 0 || le32(fmt.data() + 4) != 44100 ||
        fmt[14] != 16 || fmt[15] != 0)
        throw std::runtime_error(std::string(path) + " is not stereo PCM16/44.1 kHz");
}

void validate_mode3_format(const char* path) {
    const Bytes fmt = wav_chunk(path, "fmt ");
    const uint16_t tag = fmt.size() >= 2
        ? uint16_t(fmt[0]) | (uint16_t(fmt[1]) << 8) : 0;
    if (fmt.size() < 26 || (tag != 0x6751 && tag != 0x6771) ||
        fmt[2] != 2 || fmt[3] != 0 || le32(fmt.data() + 4) != 44100 ||
        fmt[14] != 16 || fmt[15] != 0)
        throw std::runtime_error(std::string(path) + " is not a Mode 3/3p stereo 44.1 kHz WAVE");
}

bool compare(const Bytes& decoded, const Bytes& reference) {
    if (decoded.size() != reference.size() || decoded.size() < 44100u * 4u ||
        decoded.size() % 4 != 0)
        return false;
    const size_t samples = decoded.size() / 2;
    long double mean_x = 0, mean_y = 0;
    for (size_t i = 0; i < samples; ++i) {
        const int16_t x = static_cast<int16_t>(uint16_t(reference[2*i]) |
                                               (uint16_t(reference[2*i+1]) << 8));
        const int16_t y = static_cast<int16_t>(uint16_t(decoded[2*i]) |
                                               (uint16_t(decoded[2*i+1]) << 8));
        mean_x += x;
        mean_y += y;
    }
    mean_x /= samples;
    mean_y /= samples;
    long double error2 = 0, var_x = 0, var_y = 0, covariance = 0;
    for (size_t i = 0; i < samples; ++i) {
        const int16_t x = static_cast<int16_t>(uint16_t(reference[2*i]) |
                                               (uint16_t(reference[2*i+1]) << 8));
        const int16_t y = static_cast<int16_t>(uint16_t(decoded[2*i]) |
                                               (uint16_t(decoded[2*i+1]) << 8));
        const long double dx = x - mean_x, dy = y - mean_y;
        const long double error = y - x;
        error2 += error * error;
        var_x += dx * dx;
        var_y += dy * dy;
        covariance += dx * dy;
    }
    const double rmse = std::sqrt(static_cast<double>(error2 / samples));
    const double correlation = var_x > 0 && var_y > 0
        ? static_cast<double>(covariance / std::sqrt(var_x * var_y)) : 0.0;
    std::cout << "decoded_frames=" << decoded.size() / 4
              << " RMSE=" << rmse << " correlation=" << correlation << "\n";
    return rmse < 100.0 && correlation > 0.9999;
}
}

int main(int argc, char** argv) {
    if (argc == 5 && std::strcmp(argv[1], "--validate-headers") == 0) {
        char* rate_end = nullptr;
        char* channels_end = nullptr;
        const unsigned long rate = std::strtoul(argv[2], &rate_end, 10);
        const unsigned long channels = std::strtoul(argv[3], &channels_end, 10);
        if (!rate_end || *rate_end != '\0' || !channels_end ||
            *channels_end != '\0' || rate > 0xffffffffUL || channels > 0xffffffffUL) {
            std::cerr << "invalid header profile arguments\n";
            return 2;
        }
        try {
            const Bytes headers = read_file(argv[4]);
            vorbis_mf::Decoder decoder(static_cast<unsigned>(rate),
                                       static_cast<unsigned>(channels), headers);
            decoder.finish();
            std::cout << "Upstream accepted RC3 setup headers for rate=" << rate
                      << " channels=" << channels << " bytes=" << headers.size() << "\n";
            return 0;
        } catch (const std::exception& error) {
            std::cerr << "Upstream rejected setup headers: " << error.what() << "\n";
            return 1;
        }
    }
    if (argc != 4) {
        std::cerr << "usage: mode3_legacy_decode_probe <compressed.wav> <reference.wav> <rc3-headers.ogg|--production-table>\n";
        return 2;
    }
    try {
        validate_mode3_format(argv[1]);
        validate_pcm_format(argv[2]);
        const Bytes compressed = wav_chunk(argv[1], "data");
        const Bytes reference = wav_chunk(argv[2], "data");
        Bytes headers;
        unsigned rate = 44100;
        unsigned channels = 2;
        if (std::strcmp(argv[3], "--production-table") == 0) {
            const Bytes fmt = wav_chunk(argv[1], "fmt ");
            if (fmt.size() < 26)
                throw std::runtime_error("Mode 3 WAVEFORMATEX is truncated");
            const uint16_t tag = uint16_t(fmt[0]) | (uint16_t(fmt[1]) << 8);
            channels = uint16_t(fmt[2]) | (uint16_t(fmt[3]) << 8);
            const uint16_t cb_size = uint16_t(fmt[16]) | (uint16_t(fmt[17]) << 8);
            rate = le32(fmt.data() + 4);
            const uint32_t average = le32(fmt.data() + 8);
            if (cb_size < 8 || cb_size > fmt.size() - 18)
                throw std::runtime_error("Mode 3 WAVEFORMATEX extra data is invalid");
            const vorbis_mf::Mode* mode = vorbis_mf::find_mode(tag);
            if (!mode || mode->number != 3)
                throw std::runtime_error("Mode 3 WAVE tag is not recognized");
            headers = vorbis_mf::decoder_headers(*mode, rate, channels, average,
                fmt.data() + 18, cb_size);
        } else {
            headers = read_file(argv[3]);
        }
        if (headers.empty())
            throw std::runtime_error("Mode 3 setup header lookup returned empty data");
        vorbis_mf::Decoder decoder(rate, channels, headers);
        const Bytes decoded = decoder.push(compressed.data(), compressed.size());
        decoder.finish();
        if (!compare(decoded, reference)) {
            std::cerr << "Upstream decoder did not reproduce the canonical Mode 3 PCM\n";
            return 1;
        }
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << "\n";
        return 1;
    }
}
