#include "legacy_wave_format.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {
using namespace vorbis_mf;

Bytes make_pcm(unsigned frames, unsigned rate) {
    Bytes pcm;
    pcm.reserve(size_t(frames) * 2);
    for (unsigned i = 0; i < frames; ++i) {
        const double t = double(i) / rate;
        const int value = int(12000.0 * std::sin(2.0 * 3.14159265358979323846 * 440.0 * t) +
                              3000.0 * std::sin(2.0 * 3.14159265358979323846 * 997.0 * t));
        const uint16_t sample = uint16_t(int16_t(std::max(-32768, std::min(32767, value))));
        pcm.push_back(uint8_t(sample));
        pcm.push_back(uint8_t(sample >> 8));
    }
    return pcm;
}

Bytes decode(const Bytes& headers, const Bytes& compressed) {
    Decoder decoder(22050, 1, headers);
    Bytes pcm;
    for (size_t offset = 0; offset < compressed.size();) {
        const size_t count = std::min<size_t>(113, compressed.size() - offset);
        Bytes part = decoder.push(compressed.data() + offset, count);
        append(pcm, part.data(), part.size());
        offset += count;
    }
    decoder.finish();
    return pcm;
}
}

int main() {
    try {
        // This is the one legacy Mode 3+ profile currently retained as a
        // fixed-header fixture. Its header was captured from the original
        // Mode 2+ format details, where the same setup pages are in-band.
        constexpr unsigned rate = 22050;
        constexpr unsigned channels = 1;
        constexpr uint32_t average = 21000;
        const Mode* mode = find_mode(0x6771);
        require(mode != nullptr, "Mode 3+ tag not found");

        const Bytes extra = make_extra(*mode, rate, channels, average);
        const Bytes fixed_headers = decoder_headers(
            *mode, rate, channels, average, extra.data(), extra.size(), true);
        const Bytes generated_headers = decoder_headers(
            *mode, rate, channels, average, extra.data(), extra.size(), false);
        require(fixed_headers.size() == sizeof(mode3plus_mono_22050_21000_headers),
                "fixed Mode 3+ header size changed");
        require(!generated_headers.empty(), "generated Mode 3+ headers are empty");

        Encoder encoder(rate, channels, average, *mode);
        const Bytes input = make_pcm(22050 * 2, rate);
        const Bytes compressed = encoder.push(input.data(), input.size(), true);
        require(!compressed.empty(), "Mode 3+ encoder produced no audio pages");

        const Bytes fixed_pcm = decode(fixed_headers, compressed);
        const Bytes generated_pcm = decode(generated_headers, compressed);
        require(!fixed_pcm.empty() && !generated_pcm.empty(),
                "one of the Mode 3+ decode paths produced no PCM");
        require(fixed_pcm.size() == generated_pcm.size(),
                "fixed-header and generated-header PCM lengths differ");
        require(fixed_pcm == generated_pcm,
                "fixed-header and generated-header PCM samples differ");
        require(fixed_headers == generated_headers,
                "fixed and generated Mode 3+ setup headers are not byte-identical");
        require(std::any_of(fixed_pcm.begin(), fixed_pcm.end(),
                            [](uint8_t value) { return value != 0; }),
                "Mode 3+ decode produced only zero PCM");

        std::cout << "Mode 3+ table ON/OFF: fixed_header_bytes="
                  << fixed_headers.size()
                  << " generated_header_bytes=" << generated_headers.size()
                  << " headers_byte_identical=yes"
                  << " decoded_pcm_bytes=" << fixed_pcm.size()
                  << " pcm_identical=yes\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << "\n";
        return 1;
    }
}
