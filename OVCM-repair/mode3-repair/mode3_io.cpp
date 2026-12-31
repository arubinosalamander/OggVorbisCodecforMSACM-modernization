#include "mode3_io.hpp"
#include "repair_io.hpp"
namespace ovcm::repair {
namespace {
void validate_mode3_file(const Bytes& bytes) { (void)parse_mode3_wave(bytes); }
}
Mode3WaveInput read_mode3_wave_file(const std::filesystem::path& input) {
    return parse_mode3_wave(read_wave_file(input));
}
void write_mode3_wave_file(const std::filesystem::path& output, const Bytes& mode3_wave) {
    validate_mode3_file(mode3_wave);
    write_validated_file(output, mode3_wave, validate_mode3_file);
}
} // namespace ovcm::repair
