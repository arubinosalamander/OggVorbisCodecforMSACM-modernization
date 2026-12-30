#pragma once

#include "mode3_profile_catalog.hpp"

namespace ovcm::repair {

// Adds the preserved 176-entry product RC3 Mode 3/3+ table to the catalog.
// This function is available when OVCM_REPAIR_ENABLE_MODE3_RC3_TABLE is ON.
#ifdef OVCM_REPAIR_ENABLE_MODE3_RC3_TABLE
void load_product_rc3_mode3_profiles(Mode3ProfileCatalog& catalog);
#endif

} // namespace ovcm::repair
