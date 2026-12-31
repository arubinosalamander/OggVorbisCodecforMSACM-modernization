#include "repair_io.hpp"
#include "avi_repair.hpp"
#include "repair_format.hpp"

#include <algorithm>
#include <atomic>
#include <fstream>
#include <limits>
#include <random>
#include <system_error>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <cerrno>
#include <fcntl.h>
#include <unistd.h>
#endif

namespace ovcm::repair {
namespace {

std::uint16_t u16(const Bytes& b, std::size_t p) {
    if (p > b.size() || b.size() - p < 2) throw FormatError("truncated WAVE 16-bit field");
    return static_cast<std::uint16_t>(
        static_cast<std::uint16_t>(b[p]) |
        static_cast<std::uint16_t>(static_cast<std::uint16_t>(b[p + 1]) << 8U));
}
std::uint32_t u32(const Bytes& b, std::size_t p) {
    if (p > b.size() || b.size() - p < 4) throw FormatError("truncated WAVE 32-bit field");
    return static_cast<std::uint32_t>(b[p]) |
        (static_cast<std::uint32_t>(b[p + 1]) << 8U) |
        (static_cast<std::uint32_t>(b[p + 2]) << 16U) |
        (static_cast<std::uint32_t>(b[p + 3]) << 24U);
}
Bytes read_file(const std::filesystem::path& path) {
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file) throw FormatError("cannot open input or validation file");
    const std::streamoff end = file.tellg();
    constexpr std::uint64_t maximum = static_cast<std::uint64_t>(
        std::numeric_limits<std::uint32_t>::max()) + 8U;
    if (end <= 0 || static_cast<std::uint64_t>(end) > maximum)
        throw FormatError("file size is outside RIFF/WAVE limits");
    file.seekg(0, std::ios::beg);
    Bytes bytes(static_cast<std::size_t>(end));
    file.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    if (!file) throw FormatError("could not read complete file");
    return bytes;
}
std::vector<std::size_t> root_chunks(const RiffDocument& riff) {
    std::vector<std::size_t> result;
    const auto no_parent = static_cast<std::size_t>(-1);
    for (std::size_t i = 0; i < riff.chunks.size(); ++i)
        if (riff.chunks[i].parent == no_parent) result.push_back(i);
    return result;
}
void ensure_distinct_paths(const std::filesystem::path& input,
                           const std::filesystem::path& output) {
    std::error_code ec;
    const auto in = std::filesystem::weakly_canonical(input, ec);
    if (ec) throw FormatError("cannot canonicalize input path");
    const auto out = std::filesystem::weakly_canonical(output, ec);
    if (ec) throw FormatError("cannot canonicalize output path");
    if (in == out) throw FormatError("input and output paths must be different");
    if (std::filesystem::exists(output, ec) && !ec &&
        std::filesystem::equivalent(input, output, ec) && !ec)
        throw FormatError("input and output refer to the same file");
}
void preflight_output_path(const std::filesystem::path& output, bool overwrite) {
    std::error_code ec;
    const bool exists = std::filesystem::exists(output, ec);
    if (ec) throw FormatError("cannot inspect output destination");
    if (exists && !overwrite)
        throw FormatError("output already exists; pass --overwrite to replace it");
    if (exists && overwrite) {
        const bool directory = std::filesystem::is_directory(output, ec);
        if (ec) throw FormatError("cannot inspect existing output destination");
        if (directory)
            throw FormatError("output destination is a directory");
    }
}
std::filesystem::path temporary_sibling(const std::filesystem::path& output) {
    static std::atomic<std::uint64_t> counter{0};
    std::random_device random;
    for (unsigned attempt = 0; attempt < 64; ++attempt) {
        const auto suffix = std::to_string(random()) + "-" +
                            std::to_string(counter.fetch_add(1));
        auto candidate = output;
        candidate += ".ovcm-tmp-" + suffix;
        std::error_code ec;
        if (!std::filesystem::exists(candidate, ec) && !ec) return candidate;
    }
    throw FormatError("cannot allocate a unique temporary output path");
}
void write_temp_exclusive(const std::filesystem::path& path, const Bytes& bytes) {
#ifdef _WIN32
    HANDLE file = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW,
                              FILE_ATTRIBUTE_NORMAL | FILE_FLAG_WRITE_THROUGH, nullptr);
    if (file == INVALID_HANDLE_VALUE) throw FormatError("cannot create temporary output file");
    std::size_t offset = 0;
    bool ok = true;
    while (offset < bytes.size()) {
        const DWORD amount = static_cast<DWORD>(std::min<std::size_t>(
            bytes.size() - offset, static_cast<std::size_t>(MAXDWORD)));
        DWORD written = 0;
        if (!WriteFile(file, bytes.data() + offset, amount, &written, nullptr) ||
            written != amount) { ok = false; break; }
        offset += written;
    }
    if (ok && !FlushFileBuffers(file)) ok = false;
    if (!CloseHandle(file)) ok = false;
    if (!ok) {
        DeleteFileW(path.c_str());
        throw FormatError("failed to write and flush temporary output file");
    }
#else
    const int fd = ::open(path.c_str(), O_WRONLY | O_CREAT | O_EXCL, 0600);
    if (fd < 0) throw FormatError("cannot create temporary output file");
    std::size_t offset = 0;
    bool ok = true;
    while (offset < bytes.size()) {
        const std::size_t amount = std::min<std::size_t>(bytes.size() - offset, 1U << 20U);
        const ssize_t written = ::write(fd, bytes.data() + offset, amount);
        if (written < 0 && errno == EINTR) continue;
        if (written <= 0) { ok = false; break; }
        offset += static_cast<std::size_t>(written);
    }
    if (ok && ::fsync(fd) != 0) ok = false;
    if (::close(fd) != 0) ok = false;
    if (!ok) {
        ::unlink(path.c_str());
        throw FormatError("failed to write and flush temporary output file");
    }
#endif
}
void atomic_replace(const std::filesystem::path& temporary,
                    const std::filesystem::path& output,
                    bool overwrite) {
#ifdef _WIN32
    const DWORD flags = MOVEFILE_WRITE_THROUGH |
        (overwrite ? MOVEFILE_REPLACE_EXISTING : 0U);
    if (!MoveFileExW(temporary.c_str(), output.c_str(), flags))
        throw FormatError(overwrite ? "atomic output replacement failed"
                                    : "output already exists; pass --overwrite to replace it");
#else
    if (overwrite) {
        std::error_code ec;
        std::filesystem::rename(temporary, output, ec);
        if (ec) throw FormatError("atomic output rename failed: " + ec.message());
    } else {
        if (::link(temporary.c_str(), output.c_str()) != 0)
            throw FormatError(errno == EEXIST
                ? "output already exists; pass --overwrite to replace it"
                : "atomic no-clobber output link failed");
        if (::unlink(temporary.c_str()) != 0) {
            (void)::unlink(output.c_str());
            throw FormatError("could not remove temporary output after no-clobber install");
        }
    }
    const auto parent = output.has_parent_path() ? output.parent_path() : std::filesystem::path(".");
    const int dirfd = ::open(parent.c_str(), O_RDONLY);
    if (dirfd >= 0) {
        (void)::fsync(dirfd);
        (void)::close(dirfd);
    }
#endif
}
template <typename Validator>
void atomic_write_validated(const std::filesystem::path& output,
                            const Bytes& bytes,
                            Validator&& validator,
                            bool overwrite) {
    const auto temporary = temporary_sibling(output);
    bool exists = false;
    try {
        write_temp_exclusive(temporary, bytes);
        exists = true;
        const Bytes reopened = read_file(temporary);
        if (reopened != bytes) throw FormatError("temporary output differs from generated bytes");
        validator(reopened);
        atomic_replace(temporary, output, overwrite);
        exists = false;
    } catch (...) {
        if (exists) {
            std::error_code ignored;
            std::filesystem::remove(temporary, ignored);
        }
        throw;
    }
}
void atomic_write_mode1(const std::filesystem::path& output, const Bytes& bytes,
                        bool overwrite) {
    atomic_write_validated(output, bytes, [](const Bytes& reopened) {
        (void)parse_mode1_wave(reopened);
    }, overwrite);
}
void atomic_write_mode2(const std::filesystem::path& output, const Bytes& bytes,
                        bool overwrite) {
    atomic_write_validated(output, bytes, [](const Bytes& reopened) {
        validate_mode2_wave(reopened);
    }, overwrite);
}
void atomic_write_mode3(const std::filesystem::path& output, const Bytes& bytes,
                        bool overwrite) {
    atomic_write_validated(output, bytes, [](const Bytes& reopened) {
        (void)parse_mode3_wave(reopened);
    }, overwrite);
}

} // namespace

void validate_mode2_wave(const Bytes& bytes) {
    const RiffDocument riff = RiffDocument::parse(bytes, "WAVE");
    const auto indices = root_chunks(riff);
    std::size_t fmt_index = static_cast<std::size_t>(-1);
    std::vector<std::size_t> data_indices;
    std::vector<std::size_t> fact_indices;
    for (const auto index : indices) {
        const auto& chunk = riff.chunks[index];
        if (chunk.id_string() == "fmt ") {
            if (fmt_index != static_cast<std::size_t>(-1))
                throw FormatError("Mode 2 WAVE contains multiple fmt chunks");
            fmt_index = index;
        } else if (chunk.id_string() == "data") data_indices.push_back(index);
        else if (chunk.id_string() == "fact") fact_indices.push_back(index);
    }
    if (fmt_index == static_cast<std::size_t>(-1) || data_indices.empty())
        throw FormatError("Mode 2 WAVE is missing fmt or data");
    const auto& fmt = riff.chunks[fmt_index];
    if (fmt.payload_size < 26U) throw FormatError("Mode 2 fmt chunk is too short");
    const auto fp = static_cast<std::size_t>(fmt.payload_offset);
    const auto tag = u16(bytes, fp);
    const auto channels = u16(bytes, fp + 2);
    const auto rate = u32(bytes, fp + 4);
    const auto average = u32(bytes, fp + 8);
    const auto align = u16(bytes, fp + 12);
    const auto bits = u16(bytes, fp + 14);
    const auto cb = u16(bytes, fp + 16);
    if ((tag != 0x6750U && tag != 0x6770U) || channels == 0 || channels > 2 ||
        !is_supported_mode1_sample_rate(rate) || average == 0 || align != 1 || bits != 16 ||
        cb < 10U || (cb & 1U) != 0 || fmt.payload_size != 18U + cb)
        throw FormatError("invalid Mode 2 WAVEFORMATEX");
    if (u32(bytes, fp + 18) != 0x20020201U ||
        u32(bytes, fp + 22) != 0x20011231U)
        throw FormatError("unsupported Mode 2 WAVEFORMATEX version prefix");

    const auto extra_begin = fp + 26U;
    const auto extra_end = fp + 18U + cb;
    Bytes stored_profile(bytes.begin() + static_cast<std::ptrdiff_t>(extra_begin),
                         bytes.begin() + static_cast<std::ptrdiff_t>(extra_end));
    Bytes profile;
    try {
        const auto parsed = parse_vorbis_headers(stored_profile, false);
        profile = parsed.bundle;
        if (profile.size() != stored_profile.size())
            throw FormatError("trailing bytes in Mode 2 profile extension");
    } catch (const FormatError&) {
        if (stored_profile.empty() || stored_profile.back() != 0)
            throw;
        stored_profile.pop_back();
        const auto parsed = parse_vorbis_headers(stored_profile, false);
        profile = parsed.bundle;
        if (profile.size() != stored_profile.size())
            throw FormatError("trailing bytes in Mode 2 profile extension");
    }

    Bytes audio;
    for (const auto index : data_indices) {
        const auto& data = riff.chunks[index];
        const auto begin = static_cast<std::size_t>(data.payload_offset);
        const auto end = static_cast<std::size_t>(data.payload_offset + data.payload_size);
        audio.insert(audio.end(), bytes.begin() + static_cast<std::ptrdiff_t>(begin),
                     bytes.begin() + static_cast<std::ptrdiff_t>(end));
    }
    const auto profile_headers = parse_vorbis_headers(profile, false);
    if (profile_headers.bundle != profile || profile_headers.has_audio_page ||
        profile_headers.has_terminal_granule ||
        profile_headers.sample_rate != rate || profile_headers.channels != channels)
        throw FormatError("Mode 2 external profile does not match WAVE format metadata");
    // The Mode 2 external profile may have a different Ogg serial from the
    // audio transport stream. Validate each independently; the data validator
    // also checks the legacy auxiliary padding stream when present.
    const auto stream = validate_ogg_audio_pages(audio);
    if (fact_indices.size() > 1U) throw FormatError("Mode 2 WAVE contains multiple fact chunks");
    if (!fact_indices.empty()) {
        const auto& fact = riff.chunks[fact_indices.front()];
        if (fact.payload_size != 4U ||
            stream.terminal_granule > std::numeric_limits<std::uint32_t>::max() ||
            u32(bytes, static_cast<std::size_t>(fact.payload_offset)) !=
                static_cast<std::uint32_t>(stream.terminal_granule))
            throw FormatError("Mode 2 fact sample count does not match Ogg EOS granule");
    }
}

Bytes read_wave_file(const std::filesystem::path& input) {
    return read_file(input);
}
void write_mode1_wave_file(const std::filesystem::path& output,
                           const Bytes& mode1_wave, bool overwrite) {
    (void)parse_mode1_wave(mode1_wave);
    atomic_write_mode1(output, mode1_wave, overwrite);
}
void write_mode2_wave_file(const std::filesystem::path& output,
                           const Bytes& mode2_wave, bool overwrite) {
    validate_mode2_wave(mode2_wave);
    atomic_write_mode2(output, mode2_wave, overwrite);
}
void write_mode3_wave_file(const std::filesystem::path& output,
                           const Bytes& mode3_wave, bool overwrite) {
    (void)parse_mode3_wave(mode3_wave);
    atomic_write_mode3(output, mode3_wave, overwrite);
}

Mode3WaveInput read_mode3_wave_file(const std::filesystem::path& input) {
    return parse_mode3_wave(read_file(input));
}

void write_profile_sidecar_file(const std::filesystem::path& output,
                                const Bytes& profile_bundle, bool overwrite) {
    if (profile_bundle.empty() || profile_bundle.size() > 1024U * 1024U)
        throw FormatError("profile sidecar is empty or exceeds 1 MiB");
    const auto parsed = parse_vorbis_headers(profile_bundle, false);
    if (parsed.bundle != profile_bundle || parsed.has_audio_page ||
        parsed.has_terminal_granule)
        throw FormatError("profile sidecar must contain only the complete three-header bundle");

    const auto temporary = temporary_sibling(output);
    bool exists = false;
    try {
        write_temp_exclusive(temporary, profile_bundle);
        exists = true;
        const Bytes reopened = read_file(temporary);
        if (reopened != profile_bundle)
            throw FormatError("temporary profile sidecar differs from source bundle");
        const auto verified = parse_vorbis_headers(reopened, false);
        if (verified.bundle != reopened || verified.has_audio_page ||
            verified.has_terminal_granule)
            throw FormatError("temporary profile sidecar failed validation");
        atomic_replace(temporary, output, overwrite);
        exists = false;
    } catch (...) {
        if (exists) {
            std::error_code ignored;
            std::filesystem::remove(temporary, ignored);
        }
        throw;
    }
}

void repair_mode1_wave_file(const std::filesystem::path& input,
                            const std::filesystem::path& output,
                            const std::optional<std::filesystem::path>& profile_output,
                            bool overwrite) {
    ensure_distinct_paths(input, output);
    preflight_output_path(output, overwrite);
    if (profile_output.has_value()) {
        ensure_distinct_paths(input, *profile_output);
        ensure_distinct_paths(output, *profile_output);
        preflight_output_path(*profile_output, overwrite);
    }
    const Bytes source_bytes = read_file(input);
    const Mode1Wave source = parse_mode1_wave(source_bytes);
    const Bytes output_bytes = build_mode2_wave(source);
    validate_mode2_wave(output_bytes);
    atomic_write_mode2(output, output_bytes, overwrite);
    if (profile_output.has_value())
        write_profile_sidecar_file(*profile_output, source.profile_bundle, overwrite);
}

void repair_mode1_avi_file(const std::filesystem::path& input,
                           const std::filesystem::path& output,
                           int stream_index,
                           const std::optional<std::filesystem::path>& profile_output,
                           bool overwrite) {
    ensure_distinct_paths(input, output);
    preflight_output_path(output, overwrite);
    if (profile_output.has_value()) {
        ensure_distinct_paths(input, *profile_output);
        ensure_distinct_paths(output, *profile_output);
        preflight_output_path(*profile_output, overwrite);
    }
    const Bytes source_bytes = read_file(input);
    const Mode1Wave source = parse_mode1_avi(source_bytes, stream_index);
    const Bytes output_bytes = build_mode2_wave(source);
    validate_mode2_wave(output_bytes);
    atomic_write_mode2(output, output_bytes, overwrite);
    if (profile_output.has_value())
        write_profile_sidecar_file(*profile_output, source.profile_bundle, overwrite);
}

} // namespace ovcm::repair
