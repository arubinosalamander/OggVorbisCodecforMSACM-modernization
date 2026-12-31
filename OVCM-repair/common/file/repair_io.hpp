#pragma once

#include "repair_format.hpp"

#include <filesystem>
#include <optional>

namespace ovcm::repair {

Bytes read_wave_file(const std::filesystem::path& input);

void write_mode2_wave_file(const std::filesystem::path& output,
                           const Bytes& mode2_wave);
void write_validated_file(const std::filesystem::path& output, const Bytes& bytes,
                          void (*validator)(const Bytes&));
void write_profile_sidecar_file(const std::filesystem::path& output,
                                const Bytes& profile_bundle);
void write_profile_and_validated_file(
    const std::filesystem::path& profile_output, const Bytes& profile_bundle,
    const std::filesystem::path& audio_output, const Bytes& audio_bytes,
    void (*audio_validator)(const Bytes&));


} // namespace ovcm::repair
