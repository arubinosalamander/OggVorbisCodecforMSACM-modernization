#include "mode3_profile_tables.hpp"

#include <cstdlib>
#include <iostream>
#include <stdexcept>

using namespace ovcm::repair;

int main() {
    try {
        Mode3ProfileCatalog catalog;
        load_upstream_mode3_profiles(catalog);
        if (catalog.size() != 88U)
            throw std::runtime_error("upstream Mode 3 table did not load exactly 88 records");
        if (!upstream_mode3_profile_table_version() ||
            upstream_mode3_profile_table_version()[0] == '\0')
            throw std::runtime_error("upstream Mode 3 table version is missing");
        std::cout << "Repair upstream Mode 3 table tests passed for libvorbis "
                  << upstream_mode3_profile_table_version() << "\n";
        return EXIT_SUCCESS;
    } catch (const std::exception& error) {
        std::cerr << "Repair upstream Mode 3 table tests failed: " << error.what() << '\n';
        return EXIT_FAILURE;
    }
}
