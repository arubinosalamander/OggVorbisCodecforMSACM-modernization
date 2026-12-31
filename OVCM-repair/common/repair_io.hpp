#pragma once

#include "repair_format.hpp"
#include "mode3_wave.hpp"

#include <filesystem>
#include <optional>

namespace ovcm::repair {

Bytes read_wave_file(const std::filesystem::path& input);

void write_mode2_wave_file(const std::filesystem::path& output,
                           const Bytes& mode2_wave);
void write_mode3_wave_file(const std::filesystem::path& output,
                           const Bytes& mode3_wave);

Mode3WaveInput read_mode3_wave_file(const std::filesystem::path& input);

void write_validated_file(const std::filesystem::path& output, const Bytes& bytes,
                          void (*validator)(const Bytes&));
void write_profile_sidecar_file(const std::filesystem::path& output,
                                const Bytes& profile_bundle);


} // namespace ovcm::repair
