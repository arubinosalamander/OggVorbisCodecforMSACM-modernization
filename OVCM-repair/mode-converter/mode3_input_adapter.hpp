#pragma once

#include "mode2_profile_adapter.hpp"

namespace ovcm::repair::mode_converter {

Mode2ProfileIdentification identify_mode3_wave_with_profile(
    const Bytes& mode3_wave,
    const Bytes& profile_bundle,
    const std::vector<profile::HeaderProfile>& catalog);

Bytes build_mode2_wave_from_mode3(
    const Mode2ProfileIdentification& identified,
    const profile::HeaderProfile& selected_profile);

} // namespace ovcm::repair::mode_converter
