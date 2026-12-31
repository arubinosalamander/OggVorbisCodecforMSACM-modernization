#include "ovcm_ffmpeg_bridge.h"
#include "legacy_modes.h"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <vector>

using namespace vorbis_mf;

namespace {
void append(std::vector<uint8_t>& dst, uint8_t *src, size_t size) {
    if (size)
        dst.insert(dst.end(), src, src + size);
    ovcm_bridge_free(src);
}

void check(int result, const char *operation) {
    if (result == 0)
        return;
    std::fprintf(stderr, "%s: %s\n", operation, ovcm_bridge_last_error());
    std::exit(1);
}

size_t rewrite_audio_serial(std::vector<uint8_t>& data, uint32_t serial) {
    size_t pos = 0;
    size_t rewritten = 0;
    while (pos + 27 <= data.size()) {
        if (std::memcmp(data.data() + pos, "OggS", 4) != 0) {
            ++pos;
            continue;
        }
        const size_t segments = data[pos + 26];
        if (pos + 27 + segments > data.size())
            break;
        size_t body = 0;
        for (size_t i = 0; i < segments; ++i)
            body += data[pos + 27 + i];
        const size_t header_size = 27 + segments;
        const size_t page_size = header_size + body;
        if (page_size > data.size() - pos)
            break;

        const uint32_t old_serial =
            uint32_t(data[pos + 14]) |
            (uint32_t(data[pos + 15]) << 8) |
            (uint32_t(data[pos + 16]) << 16) |
            (uint32_t(data[pos + 17]) << 24);
        if (old_serial != UINT32_MAX) {
            for (unsigned i = 0; i < 4; ++i)
                data[pos + 14 + i] = uint8_t(serial >> (8 * i));

            uint32_t crc = 0;
            for (size_t i = 0; i < page_size; ++i) {
                const uint8_t byte = (i >= 22 && i < 26)
                    ? 0 : data[pos + i];
                crc ^= uint32_t(byte) << 24;
                for (unsigned bit = 0; bit < 8; ++bit)
                    crc = (crc & 0x80000000u)
                        ? (crc << 1) ^ 0x04c11db7u : crc << 1;
            }
            for (unsigned i = 0; i < 4; ++i)
                data[pos + 22 + i] = uint8_t(crc >> (8 * i));
            ++rewritten;
        }
        pos += page_size;
    }
    return rewritten;
}

std::vector<size_t> page_offsets(const std::vector<uint8_t>& data) {
    std::vector<size_t> pages;
    size_t pos = 0;
    while (pos + 27 <= data.size()) {
        if (std::memcmp(data.data() + pos, "OggS", 4) != 0) {
            ++pos;
            continue;
        }
        const size_t segments = data[pos + 26];
        if (pos + 27 + segments > data.size())
            break;
        size_t body = 0;
        for (size_t i = 0; i < segments; ++i)
            body += data[pos + 27 + i];
        const size_t page_size = 27 + segments + body;
        if (page_size > data.size() - pos)
            break;
        pages.push_back(pos);
        pos += page_size;
    }
    return pages;
}

bool corrupt_middle_audio_page_crc(std::vector<uint8_t>& data,
    size_t& damaged_page_end) {
    const std::vector<size_t> pages = page_offsets(data);
    std::vector<size_t> audio_pages;
    for (size_t pos : pages) {
        const uint32_t serial =
            uint32_t(data[pos + 14]) |
            (uint32_t(data[pos + 15]) << 8) |
            (uint32_t(data[pos + 16]) << 16) |
            (uint32_t(data[pos + 17]) << 24);
        if (serial != UINT32_MAX)
            audio_pages.push_back(pos);
    }
    if (audio_pages.size() < 5)
        return false;
    const size_t pos = audio_pages[audio_pages.size() / 2];
    const size_t segments = data[pos + 26];
    size_t body = 0;
    for (size_t i = 0; i < segments; ++i)
        body += data[pos + 27 + i];
    const size_t page_size = 27 + segments + body;
    if (body == 0 || page_size > data.size() - pos)
        return false;
    // The checksum is the little-endian field at bytes 22..25 of the page
    // header. Corrupt that field (not the last payload byte) so this test
    // specifically exercises libogg's page-CRC rejection and resynchronization.
    damaged_page_end = pos + page_size;
    data[pos + 22] ^= 0x01;
    return true;
}


bool corrupt_middle_audio_page_capture(std::vector<uint8_t>& data,
    size_t& damaged_page_end) {
    const std::vector<size_t> pages = page_offsets(data);
    std::vector<size_t> audio_pages;
    for (size_t pos : pages) {
        const uint32_t serial =
            uint32_t(data[pos + 14]) |
            (uint32_t(data[pos + 15]) << 8) |
            (uint32_t(data[pos + 16]) << 16) |
            (uint32_t(data[pos + 17]) << 24);
        if (serial != UINT32_MAX)
            audio_pages.push_back(pos);
    }
    if (audio_pages.size() < 5)
        return false;
    const size_t pos = audio_pages[audio_pages.size() / 2];
    const size_t segments = data[pos + 26];
    size_t body = 0;
    for (size_t i = 0; i < segments; ++i)
        body += data[pos + 27 + i];
    const size_t page_size = 27 + segments + body;
    if (page_size > data.size() - pos)
        return false;
    damaged_page_end = pos + page_size;
    data[pos] = 'X'; // Force libogg to scan forward for the next OggS page.
    return true;
}

void expect_truncated_page_tail(ovcm_decoder *decoder, const Mode& mode,
    const std::vector<uint8_t>& compressed,
    const std::vector<uint8_t>& reference_pcm, size_t cut,
    const char *description) {
    if (cut == 0 || cut >= compressed.size()) {
        std::fprintf(stderr, "mode %04x: invalid %s cut offset %zu\n",
            mode.tag, description, cut);
        std::exit(1);
    }
    check(ovcm_decoder_reset(decoder, 0), "malformed-tail decoder reset");
    std::vector<uint8_t> truncated;
    constexpr size_t chunk_size = 137;
    for (size_t offset = 0; offset < cut; offset += chunk_size) {
        const size_t count = std::min(chunk_size, cut - offset);
        uint8_t *pcm = nullptr;
        size_t pcm_size = 0;
        int64_t first_sample = -1;
        check(ovcm_decoder_push(decoder, compressed.data() + offset, count,
            &pcm, &pcm_size, &first_sample), "malformed-tail push");
        append(truncated, pcm, pcm_size);
    }
    if (ovcm_decoder_finish(decoder) == 0) {
        std::fprintf(stderr, "mode %04x: accepted %s\n",
            mode.tag, description);
        std::exit(1);
    }
    if (truncated.empty() || truncated.size() > reference_pcm.size() ||
        !std::equal(truncated.begin(), truncated.end(), reference_pcm.begin())) {
        std::fprintf(stderr, "mode %04x: %s changed complete PCM prefix\n",
            mode.tag, description);
        std::exit(1);
    }
    check(ovcm_decoder_reset(decoder, 0), "post-malformed-tail reset");
}

void test_mode(const Mode& mode) {
    constexpr unsigned rate = 22050;
    constexpr unsigned channels = 1;
    const unsigned quality = (mode.number == 3 && mode.plus) ? 10 : 5;
    const uint32_t average = bytes_per_sec[row(rate, channels)][quality];

    ovcm_encoder *encoder = nullptr;
    uint8_t *extra = nullptr;
    size_t extra_size = 0;
    check(ovcm_encoder_create(mode.tag, rate, channels, average,
        &encoder, &extra, &extra_size), "encoder create");

    const std::vector<uint8_t> format_extra(extra, extra + extra_size);
    std::vector<uint8_t> external_profile;
    if (mode.number == 3) {
        uint8_t *profile_data = nullptr;
        size_t profile_size = 0;
        check(ovcm_encoder_get_profile(encoder, &profile_data, &profile_size),
            "Mode 3 profile export");
        append(external_profile, profile_data, profile_size);
        if (external_profile.empty()) {
            std::fprintf(stderr, "mode %04x: encoder exported an empty profile\n",
                mode.tag);
            std::exit(1);
        }
    }

    std::vector<uint8_t> compressed;
    std::vector<uint8_t> input;
    constexpr unsigned total_frames = 88200;
    input.reserve(total_frames * channels * 2);
    for (unsigned i = 0; i < total_frames; ++i) {
        const int16_t sample = static_cast<int16_t>(
            12000.0 * std::sin(6.283185307179586 * 440.0 * i / rate));
        const uint16_t value = static_cast<uint16_t>(sample);
        input.push_back(static_cast<uint8_t>(value));
        input.push_back(static_cast<uint8_t>(value >> 8));
    }

    const size_t input_chunk = 512 * channels * 2;
    for (size_t offset = 0; offset < input.size(); offset += input_chunk) {
        const size_t count = (offset + input_chunk <= input.size())
            ? input_chunk : input.size() - offset;
        uint8_t *out = nullptr;
        size_t out_size = 0;
        check(ovcm_encoder_push(encoder, input.data() + offset, count, 0,
            &out, &out_size), "encoder push");
        append(compressed, out, out_size);

        out = nullptr;
        out_size = 0;
        check(ovcm_encoder_pad_to_rate(encoder, rate * channels * 2,
            average, 65536, 0, &out, &out_size), "encoder padding");
        append(compressed, out, out_size);
    }

    uint8_t *out = nullptr;
    size_t out_size = 0;
    check(ovcm_encoder_push(encoder, nullptr, 0, 1, &out, &out_size),
        "encoder drain");
    append(compressed, out, out_size);

    out = nullptr;
    out_size = 0;
    check(ovcm_encoder_pad_to_rate(encoder, rate * channels * 2,
        average, 65536, 1, &out, &out_size), "encoder final padding");
    append(compressed, out, out_size);
    ovcm_encoder_destroy(encoder);

    // Real Ogg serial numbers are not guaranteed to match the serial used by
    // reconstructed/extradata header pages. Keep padding stream -1 unchanged.
    const size_t rewritten_pages =
        rewrite_audio_serial(compressed, 0x12345678);
    if (rewritten_pages < 3) {
        std::fprintf(stderr,
            "mode %04x: expected multiple Ogg audio pages, rewrote %zu\n",
            mode.tag, rewritten_pages);
        std::exit(1);
    }

    // Reject truncated mode-specific WAVEFORMATEX extra data.
    if (extra_size > 1) {
        ovcm_decoder *invalid_extra_decoder = nullptr;
        const int status = ovcm_decoder_create(mode.tag, rate, channels, average,
            extra, extra_size - 2, &invalid_extra_decoder);
        if (status == 0) {
            if (invalid_extra_decoder)
                ovcm_decoder_destroy(invalid_extra_decoder);
            std::fprintf(stderr, "mode %04x: accepted truncated extra data\n",
                mode.tag);
            std::exit(1);
        }
        if (invalid_extra_decoder)
            ovcm_decoder_destroy(invalid_extra_decoder);
    }

    ovcm_decoder *invalid_tag_decoder = nullptr;
    if (ovcm_decoder_create(0x1234, rate, channels, average,
        extra, extra_size, &invalid_tag_decoder) == 0) {
        if (invalid_tag_decoder)
            ovcm_decoder_destroy(invalid_tag_decoder);
        std::fprintf(stderr, "mode %04x: accepted unknown WAVE tag\n",
            mode.tag);
        std::exit(1);
    }
    if (invalid_tag_decoder)
        ovcm_decoder_destroy(invalid_tag_decoder);

    // A bad page checksum must not permanently poison the logical stream.
    // The decoder should discard the damaged page and resume on a later page.
    std::vector<uint8_t> damaged = compressed;
    size_t damaged_page_end = 0;
    if (!corrupt_middle_audio_page_crc(damaged, damaged_page_end)) {
        std::fprintf(stderr, "mode %04x: unable to select audio page for CRC test\n",
            mode.tag);
        std::exit(1);
    }
    ovcm_decoder *recovery_decoder = nullptr;
    check(ovcm_decoder_create(mode.tag, rate, channels, average,
        extra, extra_size, &recovery_decoder), "CRC recovery decoder create");
    std::vector<uint8_t> recovered_pcm;
    bool recovered_after_damaged_page = false;
    constexpr size_t recovery_chunk = 137;
    for (size_t offset = 0; offset < damaged.size(); offset += recovery_chunk) {
        const size_t count = (offset + recovery_chunk <= damaged.size())
            ? recovery_chunk : damaged.size() - offset;
        uint8_t *pcm = nullptr;
        size_t pcm_size = 0;
        int64_t first_sample = -1;
        check(ovcm_decoder_push(recovery_decoder, damaged.data() + offset,
            count, &pcm, &pcm_size, &first_sample), "CRC recovery push");
        if (pcm_size && first_sample < 0) {
            std::fprintf(stderr, "mode %04x: recovered PCM has no granule position\n",
                mode.tag);
            std::exit(1);
        }
        if (offset >= damaged_page_end && pcm_size &&
            first_sample >= static_cast<int64_t>(total_frames / 4))
            recovered_after_damaged_page = true;
        append(recovered_pcm, pcm, pcm_size);
    }
    check(ovcm_decoder_finish(recovery_decoder), "CRC recovery finish");
    ovcm_decoder_destroy(recovery_decoder);
    if (recovered_pcm.empty() || recovered_pcm.size() % 2 ||
        !recovered_after_damaged_page) {
        std::fprintf(stderr, "mode %04x: decoder did not recover later PCM after bad page CRC\n",
            mode.tag);
        std::exit(1);
    }

    // Corrupt a middle page's capture pattern. The parser must skip the
    // malformed page and recover PCM from a later valid page for every tag.
    std::vector<uint8_t> bad_capture = compressed;
    size_t bad_capture_page_end = 0;
    if (!corrupt_middle_audio_page_capture(bad_capture, bad_capture_page_end)) {
        std::fprintf(stderr, "mode %04x: unable to select page for capture-pattern test\n",
            mode.tag);
        std::exit(1);
    }
    ovcm_decoder *capture_decoder = nullptr;
    check(ovcm_decoder_create(mode.tag, rate, channels, average,
        extra, extra_size, &capture_decoder), "capture recovery decoder create");
    std::vector<uint8_t> capture_pcm;
    bool capture_recovered = false;
    for (size_t offset = 0; offset < bad_capture.size(); offset += recovery_chunk) {
        const size_t count = std::min(recovery_chunk, bad_capture.size() - offset);
        uint8_t *pcm = nullptr;
        size_t pcm_size = 0;
        int64_t first_sample = -1;
        check(ovcm_decoder_push(capture_decoder, bad_capture.data() + offset,
            count, &pcm, &pcm_size, &first_sample), "capture recovery push");
        if (offset >= bad_capture_page_end && pcm_size && first_sample >= 0 &&
            first_sample >= static_cast<int64_t>(total_frames / 4))
            capture_recovered = true;
        append(capture_pcm, pcm, pcm_size);
    }
    check(ovcm_decoder_finish(capture_decoder), "capture recovery finish");
    ovcm_decoder_destroy(capture_decoder);
    if (capture_pcm.empty() || !capture_recovered) {
        std::fprintf(stderr, "mode %04x: decoder did not recover after malformed capture pattern\n",
            mode.tag);
        std::exit(1);
    }

    // A fresh Mode 1 decoder has no original setup until it consumes the
    // in-band BOS/header pages. Starting it at a later page is intentionally
    // unsupported, matching the legacy ACM decoder. Modes 2/3 have
    // out-of-band setup and retain direct-start seek coverage.
    const std::vector<size_t> all_pages = page_offsets(compressed);
    std::vector<size_t> initial_seek_pages;
    for (size_t page : all_pages) {
        const uint32_t serial =
            uint32_t(compressed[page + 14]) |
            (uint32_t(compressed[page + 15]) << 8) |
            (uint32_t(compressed[page + 16]) << 16) |
            (uint32_t(compressed[page + 17]) << 24);
        if (serial != UINT32_MAX)
            initial_seek_pages.push_back(page);
    }
    if (initial_seek_pages.size() < 4) {
        std::fprintf(stderr, "mode %04x: insufficient audio pages for initial seek\n",
            mode.tag);
        std::exit(1);
    }
    constexpr size_t compressed_chunk = 137;
    const size_t initial_seek_offset =
        initial_seek_pages[initial_seek_pages.size() / 2];
    if (mode.number == 1) {
        ovcm_decoder *initial_seek_decoder = nullptr;
        check(ovcm_decoder_create(mode.tag, rate, channels, average,
            extra, extra_size, &initial_seek_decoder), "initial seek decoder create");
        check(ovcm_decoder_reset(initial_seek_decoder, 1), "initial seek reset");
        uint8_t *pcm = nullptr;
        size_t pcm_size = 0;
        int64_t first_sample = -1;
        const int status = ovcm_decoder_push(initial_seek_decoder,
            compressed.data() + initial_seek_offset,
            compressed.size() - initial_seek_offset,
            &pcm, &pcm_size, &first_sample);
        ovcm_bridge_free(pcm);
        const bool rejected_without_bos = status < 0 &&
            std::strstr(ovcm_bridge_last_error(), "missing BOS") != nullptr;
        ovcm_decoder_destroy(initial_seek_decoder);
        if (!rejected_without_bos) {
            std::fprintf(stderr,
                "mode %04x: fresh Mode 1 decoder did not reject a non-BOS start\n",
                mode.tag);
            std::exit(1);
        }
    } else {
        ovcm_decoder *initial_seek_decoder = nullptr;
        check(ovcm_decoder_create(mode.tag, rate, channels, average,
            extra, extra_size, &initial_seek_decoder), "initial seek decoder create");
        check(ovcm_decoder_reset(initial_seek_decoder, 1), "initial seek reset");
        std::vector<uint8_t> initial_seek_pcm;
        for (size_t offset = initial_seek_offset; offset < compressed.size();
             offset += compressed_chunk) {
            const size_t count = (offset + compressed_chunk <= compressed.size())
                ? compressed_chunk : compressed.size() - offset;
            uint8_t *pcm = nullptr;
            size_t pcm_size = 0;
            int64_t first_sample = -1;
            check(ovcm_decoder_push(initial_seek_decoder, compressed.data() + offset,
                count, &pcm, &pcm_size, &first_sample), "initial seek push");
            append(initial_seek_pcm, pcm, pcm_size);
        }
        check(ovcm_decoder_finish(initial_seek_decoder), "initial seek finish");
        if (initial_seek_pcm.empty() || initial_seek_pcm.size() % 2) {
            std::fprintf(stderr, "mode %04x: empty output on initial seek\n",
                mode.tag);
            std::exit(1);
        }
        ovcm_decoder_destroy(initial_seek_decoder);
    }

    ovcm_decoder *decoder = nullptr;
    check(ovcm_decoder_create(mode.tag, rate, channels, average,
        extra, extra_size, &decoder), "decoder create");
    ovcm_bridge_free(extra);

    std::vector<uint8_t> decoded;
    for (size_t offset = 0; offset < compressed.size();
         offset += compressed_chunk) {
        const size_t count = (offset + compressed_chunk <= compressed.size())
            ? compressed_chunk : compressed.size() - offset;
        uint8_t *pcm = nullptr;
        size_t pcm_size = 0;
        int64_t first_sample = -1;
        check(ovcm_decoder_push(decoder, compressed.data() + offset, count,
            &pcm, &pcm_size, &first_sample), "decoder push");
        if (pcm_size && first_sample < 0) {
            std::fprintf(stderr, "mode %04x: PCM has no granule position\n",
                mode.tag);
            std::exit(1);
        }
        append(decoded, pcm, pcm_size);
    }
    if (compressed.empty() || decoded.empty() || decoded.size() % 2) {
        std::fprintf(stderr, "mode %04x: empty or unaligned round trip\n",
            mode.tag);
        std::exit(1);
    }

    if (mode.number == 3) {
        ovcm_decoder *external_decoder = nullptr;
        check(ovcm_decoder_create_with_profile(mode.tag, rate, channels, average,
            format_extra.data(), format_extra.size(), external_profile.data(),
            external_profile.size(), &external_decoder),
            "external-profile decoder create");
        std::vector<uint8_t> external_decoded;
        for (size_t offset = 0; offset < compressed.size();
             offset += compressed_chunk) {
            const size_t count = std::min(compressed_chunk,
                compressed.size() - offset);
            uint8_t *pcm = nullptr;
            size_t pcm_size = 0;
            int64_t first_sample = -1;
            check(ovcm_decoder_push(external_decoder, compressed.data() + offset,
                count, &pcm, &pcm_size, &first_sample),
                "external-profile decoder push");
            append(external_decoded, pcm, pcm_size);
        }
        check(ovcm_decoder_finish(external_decoder),
            "external-profile decoder finish");
        ovcm_decoder_destroy(external_decoder);
        if (external_decoded != decoded) {
            std::fprintf(stderr,
                "mode %04x: external profile changed decoded PCM\n", mode.tag);
            std::exit(1);
        }

        ovcm_decoder *invalid_profile_decoder = nullptr;
        const int truncated_status = ovcm_decoder_create_with_profile(
            mode.tag, rate, channels, average, format_extra.data(),
            format_extra.size(), external_profile.data(),
            external_profile.size() - 1, &invalid_profile_decoder);
        if (truncated_status == 0) {
            ovcm_decoder_destroy(invalid_profile_decoder);
            std::fprintf(stderr, "mode %04x: accepted truncated external profile\n",
                mode.tag);
            std::exit(1);
        }
        const int mismatch_status = ovcm_decoder_create_with_profile(
            mode.tag, 44100, channels, average, format_extra.data(),
            format_extra.size(), external_profile.data(),
            external_profile.size(), &invalid_profile_decoder);
        if (mismatch_status == 0) {
            ovcm_decoder_destroy(invalid_profile_decoder);
            std::fprintf(stderr, "mode %04x: accepted profile sample-rate mismatch\n",
                mode.tag);
            std::exit(1);
        }

        std::vector<uint8_t> bad_signature = external_profile;
        bad_signature[0] = 'X';
        const int signature_status = ovcm_decoder_create_with_profile(
            mode.tag, rate, channels, average, format_extra.data(),
            format_extra.size(), bad_signature.data(), bad_signature.size(),
            &invalid_profile_decoder);
        if (signature_status == 0) {
            ovcm_decoder_destroy(invalid_profile_decoder);
            std::fprintf(stderr, "mode %04x: accepted invalid external Ogg signature\n",
                mode.tag);
            std::exit(1);
        }
        std::vector<uint8_t> oversized_profile(1024 * 1024 + 1, 0);
        const int oversized_status = ovcm_decoder_create_with_profile(
            mode.tag, rate, channels, average, format_extra.data(),
            format_extra.size(), oversized_profile.data(), oversized_profile.size(),
            &invalid_profile_decoder);
        if (oversized_status == 0) {
            ovcm_decoder_destroy(invalid_profile_decoder);
            std::fprintf(stderr, "mode %04x: accepted oversized external profile\n",
                mode.tag);
            std::exit(1);
        }
        const int wrong_mode_status = ovcm_decoder_create_with_profile(
            0x674f, rate, channels, average, format_extra.data(),
            format_extra.size(), external_profile.data(), external_profile.size(),
            &invalid_profile_decoder);
        if (wrong_mode_status == 0) {
            ovcm_decoder_destroy(invalid_profile_decoder);
            std::fprintf(stderr, "mode %04x: accepted external profile for Mode 1\n",
                mode.tag);
            std::exit(1);
        }
        // A second valid profile with the same rate/channels is a deliberate
        // wrong-profile probe. Mode 3 has no in-band setup fingerprint, so
        // initialization may accept it; record the actual decoder behavior.
        const unsigned alternate_quality = quality == 5 ? 10 : 0;
        const uint32_t alternate_average =
            bytes_per_sec[row(rate, channels)][alternate_quality];
        ovcm_encoder *alternate_encoder = nullptr;
        uint8_t *alternate_extra = nullptr;
        size_t alternate_extra_size = 0;
        check(ovcm_encoder_create(mode.tag, rate, channels, alternate_average,
            &alternate_encoder, &alternate_extra, &alternate_extra_size),
            "alternate-profile encoder create");
        uint8_t *alternate_data = nullptr;
        size_t alternate_size = 0;
        check(ovcm_encoder_get_profile(alternate_encoder,
            &alternate_data, &alternate_size), "alternate-profile export");
        std::vector<uint8_t> alternate_profile;
        append(alternate_profile, alternate_data, alternate_size);
        ovcm_bridge_free(alternate_extra);
        ovcm_encoder_destroy(alternate_encoder);
        if (alternate_profile == external_profile) {
            std::fprintf(stderr,
                "mode %04x: alternate quality unexpectedly produced identical profile bytes\n",
                mode.tag);
            std::exit(1);
        }
        ovcm_decoder *wrong_profile_decoder = nullptr;
        const int wrong_profile_status = ovcm_decoder_create_with_profile(
            mode.tag, rate, channels, average, format_extra.data(),
            format_extra.size(), alternate_profile.data(),
            alternate_profile.size(), &wrong_profile_decoder);
        if (wrong_profile_status < 0) {
            std::printf("mode %04x: same-format alternate profile rejected at header initialization\n",
                mode.tag);
        } else {
            bool wrong_profile_audio_accepted = true;
            for (size_t offset = 0; offset < compressed.size();
                 offset += compressed_chunk) {
                const size_t count = std::min(compressed_chunk,
                    compressed.size() - offset);
                uint8_t *pcm = nullptr;
                size_t pcm_size = 0;
                int64_t first_sample = -1;
                const int status = ovcm_decoder_push(wrong_profile_decoder,
                    compressed.data() + offset, count, &pcm, &pcm_size,
                    &first_sample);
                ovcm_bridge_free(pcm);
                if (status < 0) {
                    wrong_profile_audio_accepted = false;
                    break;
                }
            }
            if (wrong_profile_audio_accepted &&
                ovcm_decoder_finish(wrong_profile_decoder) < 0)
                wrong_profile_audio_accepted = false;
            std::printf("mode %04x: same-format alternate profile %s during audio decode; "
                "the stream has no independent profile fingerprint\n",
                mode.tag, wrong_profile_audio_accepted ? "was accepted" : "was rejected");
            ovcm_decoder_destroy(wrong_profile_decoder);
        }
        std::printf("mode %04x: external profile parity and rejection checks passed\n",
            mode.tag);
    }

    // Truncate the final complete audio page at three distinct Ogg layers:
    // fixed header, segment/lacing table, and page body. Each malformed tail
    // must fail at finish while preserving PCM from all preceding pages.
    const std::vector<size_t> terminal_pages = page_offsets(compressed);
    size_t terminal_audio_pos = SIZE_MAX;
    for (size_t pos : terminal_pages) {
        const uint32_t serial =
            uint32_t(compressed[pos + 14]) |
            (uint32_t(compressed[pos + 15]) << 8) |
            (uint32_t(compressed[pos + 16]) << 16) |
            (uint32_t(compressed[pos + 17]) << 24);
        if (serial != UINT32_MAX)
            terminal_audio_pos = pos;
    }
    if (terminal_audio_pos == SIZE_MAX) {
        std::fprintf(stderr, "mode %04x: no terminal audio page for truncation tests\n",
            mode.tag);
        std::exit(1);
    }
    const size_t terminal_segments = compressed[terminal_audio_pos + 26];
    size_t terminal_body = 0;
    for (size_t i = 0; i < terminal_segments; ++i)
        terminal_body += compressed[terminal_audio_pos + 27 + i];
    if (terminal_segments < 1 || terminal_body < 1) {
        std::fprintf(stderr, "mode %04x: terminal audio page has no lacing/body data\n",
            mode.tag);
        std::exit(1);
    }
    expect_truncated_page_tail(decoder, mode, compressed, decoded,
        terminal_audio_pos + 10, "incomplete fixed Ogg page header");
    expect_truncated_page_tail(decoder, mode, compressed, decoded,
        terminal_audio_pos + 27 + terminal_segments - 1,
        "incomplete Ogg segment/lacing table");
    expect_truncated_page_tail(decoder, mode, compressed, decoded,
        terminal_audio_pos + 27 + terminal_segments + terminal_body - 1,
        "incomplete Ogg page body");
    expect_truncated_page_tail(decoder, mode, compressed, decoded,
        compressed.size() - 1, "one-byte terminal Ogg truncation");

    // Model a transport reconnect/discontinuity: discard all old parser,
    // packet and synthesis state, then feed a fresh stream from its beginning.
    // The restarted stream must reproduce the original PCM byte-for-byte.
    std::vector<uint8_t> reconnected;
    for (size_t offset = 0; offset < compressed.size();
         offset += compressed_chunk) {
        const size_t count = (offset + compressed_chunk <= compressed.size())
            ? compressed_chunk : compressed.size() - offset;
        uint8_t *pcm = nullptr;
        size_t pcm_size = 0;
        int64_t first_sample = -1;
        check(ovcm_decoder_push(decoder, compressed.data() + offset, count,
            &pcm, &pcm_size, &first_sample), "reconnected stream push");
        if (pcm_size && first_sample < 0) {
            std::fprintf(stderr,
                "mode %04x: reconnected PCM has no granule position\n",
                mode.tag);
            std::exit(1);
        }
        append(reconnected, pcm, pcm_size);
    }
    check(ovcm_decoder_finish(decoder), "reconnected stream finish");
    if (reconnected != decoded) {
        std::fprintf(stderr,
            "mode %04x: discontinuity reset changed restarted PCM\n",
            mode.tag);
        std::exit(1);
    }
    check(ovcm_decoder_reset(decoder, 0),
        "post-reconnect decoder reset");

    // Exercise repeated decoder resets as FFmpeg does after timestamp seeks.
    // Each reset begins at a complete Ogg page; the first audio page is preroll.
    const std::vector<size_t> pages = page_offsets(compressed);
    if (pages.size() < 4) {
        std::fprintf(stderr, "mode %04x: insufficient pages for seek tests\n",
            mode.tag);
        std::exit(1);
    }
    const size_t seek_offsets[] = {
        pages[pages.size() / 3],
        pages[(pages.size() * 2) / 3]
    };
    // Leave a partial page buffered, then reset to verify stale sync bytes vanish.
    uint8_t *partial_pcm = nullptr;
    size_t partial_pcm_size = 0;
    int64_t partial_first_sample = -1;
    check(ovcm_decoder_push(decoder, compressed.data(), 19,
        &partial_pcm, &partial_pcm_size, &partial_first_sample),
        "decoder partial-page push");
    append(decoded, partial_pcm, partial_pcm_size);
    for (size_t seek_offset : seek_offsets) {
        check(ovcm_decoder_reset(decoder, 1), "decoder seek reset");
        decoded.clear();
        for (size_t offset = seek_offset; offset < compressed.size();
             offset += compressed_chunk) {
            const size_t count = (offset + compressed_chunk <= compressed.size())
                ? compressed_chunk : compressed.size() - offset;
            uint8_t *pcm = nullptr;
            size_t pcm_size = 0;
            int64_t first_sample = -1;
            check(ovcm_decoder_push(decoder, compressed.data() + offset, count,
                &pcm, &pcm_size, &first_sample), "decoder seek push");
            append(decoded, pcm, pcm_size);
        }
        if (decoded.empty() || decoded.size() % 2) {
            std::fprintf(stderr, "mode %04x: empty output after seek reset\n",
                mode.tag);
            std::exit(1);
        }
    }
    check(ovcm_decoder_finish(decoder), "decoder seek finish");
    ovcm_decoder_destroy(decoder);

    if (decoded.empty() || decoded.size() % 2) {
        std::fprintf(stderr, "mode %04x: empty or unaligned round trip\n",
            mode.tag);
        std::exit(1);
    }
    std::printf("FFmpeg bridge mode=%04x compressed=%zu decoded=%zu\n",
        mode.tag, compressed.size(), decoded.size());
}
}


void test_mode3_canonical_rate(const Mode& mode) {
    if (mode.number != 3)
        return;
    constexpr unsigned rate = 22050;
    constexpr unsigned channels = 1;
    constexpr uint32_t requested_average = 450000;

    ovcm_encoder *encoder = nullptr;
    uint8_t *extra = nullptr;
    size_t extra_size = 0;
    check(ovcm_encoder_create(mode.tag, rate, channels, requested_average,
        &encoder, &extra, &extra_size), "canonical-rate encoder create");

    uint32_t selected_average = 0;
    check(ovcm_encoder_get_average_bytes_per_second(encoder,
        &selected_average), "canonical-rate query");
    const uint32_t expected = canonical_average_bytes_per_second(
        rate, channels, requested_average);
    if (!expected || selected_average != expected ||
        selected_average == requested_average) {
        std::fprintf(stderr,
            "mode %04x: requested average %u was not normalized to profile key %u (got %u)\n",
            mode.tag, requested_average, expected, selected_average);
        std::exit(1);
    }

    // Without the OVM3 profile extension, a legacy Mode 3 file still needs
    // its nominal profile selector in nAvgBytesPerSec. With OVM3 present, the
    // container byte clock may be normalized independently.
    ovcm_decoder *decoder = nullptr;
    const std::vector<uint8_t> legacy_extra(extra, extra + 8);
    if (ovcm_decoder_create(mode.tag, rate, channels, requested_average,
        legacy_extra.data(), legacy_extra.size(), &decoder) == 0) {
        if (decoder)
            ovcm_decoder_destroy(decoder);
        std::fprintf(stderr,
            "mode %04x: legacy extra data unexpectedly accepted noncanonical average %u\n",
            mode.tag, requested_average);
        std::exit(1);
    }
    check(ovcm_decoder_create(mode.tag, rate, channels, requested_average,
        extra, extra_size, &decoder),
        "duration-normalized byte-clock decoder create");
    ovcm_decoder_destroy(decoder);
    check(ovcm_decoder_create(mode.tag, rate, channels, selected_average,
        extra, extra_size, &decoder), "canonical-rate fixed-table decoder create");
    ovcm_decoder_destroy(decoder);

    // External-profile mode must bypass that table key entirely.
    uint8_t *profile = nullptr;
    size_t profile_size = 0;
    check(ovcm_encoder_get_profile(encoder, &profile, &profile_size),
        "canonical-rate profile export");
    check(ovcm_decoder_create_with_profile(mode.tag, rate, channels,
        requested_average, extra, extra_size, profile, profile_size, &decoder),
        "canonical-rate external-profile decoder create");
    ovcm_decoder_destroy(decoder);
    ovcm_bridge_free(profile);
    ovcm_bridge_free(extra);
    ovcm_encoder_destroy(encoder);
    std::printf("Mode 3 profile rate mode=%04x requested=%u canonical=%u\n",
        mode.tag, requested_average, selected_average);
}

int main() {
    for (const Mode& mode : modes)
        test_mode(mode);
    for (const Mode& mode : modes)
        test_mode3_canonical_rate(mode);
    return 0;
}
