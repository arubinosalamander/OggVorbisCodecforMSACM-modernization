#include "repair_io.hpp"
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
                    const std::filesystem::path& output) {
#ifdef _WIN32
    if (!MoveFileExW(temporary.c_str(), output.c_str(), MOVEFILE_WRITE_THROUGH))
        throw FormatError("output already exists or atomic no-clobber installation failed");
#else
    if (::link(temporary.c_str(), output.c_str()) != 0)
        throw FormatError(errno == EEXIST
            ? "output already exists; overwriting is prohibited"
            : "atomic no-clobber output link failed");
    if (::unlink(temporary.c_str()) != 0) {
        (void)::unlink(output.c_str());
        throw FormatError("could not remove temporary output after no-clobber install");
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
                            Validator&& validator) {
    const auto temporary = temporary_sibling(output);
    bool exists = false;
    try {
        write_temp_exclusive(temporary, bytes);
        exists = true;
        const Bytes reopened = read_file(temporary);
        if (reopened != bytes) throw FormatError("temporary output differs from generated bytes");
        validator(reopened);
        atomic_replace(temporary, output);
        exists = false;
    } catch (...) {
        if (exists) {
            std::error_code ignored;
            std::filesystem::remove(temporary, ignored);
        }
        throw;
    }
}


void atomic_write_mode2(const std::filesystem::path& output, const Bytes& bytes) {
    atomic_write_validated(output, bytes, [](const Bytes& reopened) {
        validate_mode2_wave(reopened);
    });
}
} // namespace

void write_validated_file(const std::filesystem::path& output, const Bytes& bytes, void (*validator)(const Bytes&)) {
    if (!validator) throw FormatError("output validator is missing");
    atomic_write_validated(output, bytes, validator);
}



Bytes read_wave_file(const std::filesystem::path& input) {
    return read_file(input);
}


void write_mode2_wave_file(const std::filesystem::path& output, const Bytes& mode2_wave) {
    validate_mode2_wave(mode2_wave);
    atomic_write_mode2(output, mode2_wave);
}

void write_profile_sidecar_file(const std::filesystem::path& output,
                                const Bytes& profile_bundle) {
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
        atomic_replace(temporary, output);
        exists = false;
    } catch (...) {
        if (exists) {
            std::error_code ignored;
            std::filesystem::remove(temporary, ignored);
        }
        throw;
    }
}



void write_profile_and_validated_file(
    const std::filesystem::path& profile_output, const Bytes& profile_bundle,
    const std::filesystem::path& audio_output, const Bytes& audio_bytes,
    void (*audio_validator)(const Bytes&)) {
    if (!audio_validator) throw FormatError("audio output validator is missing");
    std::error_code path_error;
    const auto canonical_profile = std::filesystem::weakly_canonical(profile_output, path_error);
    if (path_error) throw FormatError("cannot canonicalize profile output path");
    const auto canonical_audio = std::filesystem::weakly_canonical(audio_output, path_error);
    if (path_error) throw FormatError("cannot canonicalize audio output path");
    if (canonical_profile == canonical_audio)
        throw FormatError("profile and audio output paths must refer to different files");
    write_profile_sidecar_file(profile_output, profile_bundle);
    try {
        write_validated_file(audio_output, audio_bytes, audio_validator);
    } catch (...) {
        std::error_code cleanup_error;
        std::filesystem::remove(profile_output, cleanup_error);
        if (cleanup_error)
            throw FormatError("audio output failed and the newly created profile sidecar could not be removed");
        throw;
    }
}



} // namespace ovcm::repair
