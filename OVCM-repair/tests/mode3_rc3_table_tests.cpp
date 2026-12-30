#include "mode3_profile_tables.hpp"

#include <cstdlib>
#include <iostream>
#include <stdexcept>

using namespace ovcm::repair;

int main() {
    try {
        Mode3ProfileCatalog catalog;
        load_product_rc3_mode3_profiles(catalog);
        if (catalog.size() != 176U)
            throw std::runtime_error("product RC3 table did not load exactly 176 records");
        std::cout << "Repair RC3 Mode 3 table tests passed\n";
        return EXIT_SUCCESS;
    } catch (const std::exception& error) {
        std::cerr << "Repair RC3 Mode 3 table tests failed: " << error.what() << '\n';
        return EXIT_FAILURE;
    }
}
