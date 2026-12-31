#pragma once

#include "profile/header_profile.hpp"

#include <vector>

namespace ovcm::repair::mode_converter {

std::vector<profile::HeaderProfile> load_header_profile_catalog();

} // namespace ovcm::repair::mode_converter
