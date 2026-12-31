#pragma once

#include "mode2_profile_adapter.hpp"

namespace ovcm::repair::mode_converter {

Bytes build_mode3_wave_from_mode2(
    const Mode2ProfileIdentification& identified,
    const profile::HeaderProfile& selected_profile);

} // namespace ovcm::repair::mode_converter
