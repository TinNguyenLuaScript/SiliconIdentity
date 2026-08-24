#include <iostream>
#include <iomanip>
#include "silicon_identity.hpp"

int main(int argument_count, char *argument_vector[]) {
    std::cout << "=========================================================================" << std::endl;
    std::cout << "  Silicon Identity - Immutable Hardware Identifier Inspector (ARM64/C++)" << std::endl;
    std::cout << "=========================================================================" << std::endl;
    auto retrieved_hardware_properties = silicon::SiliconIdentity::retrieve_raw_hardware_properties();
    std::cout << "[1] Physical Silicon Properties Retrieved (" << retrieved_hardware_properties.size() << " properties):" << std::endl;
    std::cout << "-------------------------------------------------------------------------" << std::endl;
    if (retrieved_hardware_properties.empty()) {
        std::cout << "  [!] No Android system properties found (Non-Android host or empty environment)." << std::endl;
    } else {
        for (const auto &property_entry : retrieved_hardware_properties) {
            std::cout << "  * " << std::left << std::setw(26) << property_entry.property_name
                      << " = " << property_entry.property_value << std::endl;
        }
    }
    std::cout << "-------------------------------------------------------------------------" << std::endl;
    std::string accumulated_entropy_string = silicon::SiliconIdentity::build_entropy_string(retrieved_hardware_properties);
    std::cout << "[2] Accumulated Hardware Entropy String (" << accumulated_entropy_string.length() << " chars):" << std::endl;
    std::cout << "  " << accumulated_entropy_string << std::endl;
    std::cout << "-------------------------------------------------------------------------" << std::endl;
    std::string unique_identifier_16_hex = silicon::SiliconIdentity::get_unique_identifier_16_hex();
    std::string unique_identifier_full_sha256 = silicon::SiliconIdentity::get_unique_identifier_full_sha256();
    std::cout << "[3] Silicon Identity Hardware Keys:" << std::endl;
    std::cout << "  * Compact 16-Hex Key: " << unique_identifier_16_hex << std::endl;
    std::cout << "  * Full 256-Bit SHA:   " << unique_identifier_full_sha256 << std::endl;
    std::cout << "=========================================================================" << std::endl;
    return 0;
}
