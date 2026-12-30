#pragma once

#include "repair_format.hpp"
#include "mode3_wave.hpp"

#include <filesystem>
#include <optional>

namespace ovcm::repair {

Bytes read_wave_file(const std::filesystem::path& input);

void write_mode1_wave_file(const std::filesystem::path& output,
                           const Bytes& mode1_wave, bool overwrite = false);
void write_mode2_wave_file(const std::filesystem::path& output,
                           const Bytes& mode2_wave, bool overwrite = false);
void write_mode3_wave_file(const std::filesystem::path& output,
                           const Bytes& mode3_wave, bool overwrite = false);

Mode3WaveInput read_mode3_wave_file(const std::filesystem::path& input);

void write_profile_sidecar_file(const std::filesystem::path& output,
                                const Bytes& profile_bundle, bool overwrite = false);

void repair_mode1_wave_file(const std::filesystem::path& input,
                            const std::filesystem::path& output,
                            const std::optional<std::filesystem::path>& profile_output = std::nullopt,
                            bool overwrite = false);
void repair_mode1_avi_file(const std::filesystem::path& input,
                           const std::filesystem::path& output,
                           int stream_index = -1,
                           const std::optional<std::filesystem::path>& profile_output = std::nullopt,
                           bool overwrite = false);

} // namespace ovcm::repair
