#ifndef SILICON_IDENTITY_HPP
#define SILICON_IDENTITY_HPP

#include <cstdint>
#include <cstddef>
#include <string>
#include <vector>
#include <array>
#include <iomanip>
#include <sstream>

#if defined(__ANDROID__)
#include <sys/system_properties.h>
#elif defined(__linux__)
#include <fstream>
#endif

namespace silicon {
    namespace detail {
        static inline uint32_t right_rotate_uint32(uint32_t value, uint32_t shift_amount) noexcept {
            return (value >> shift_amount) | (value << (32 - shift_amount));
        }

        static inline std::string trim_string(const std::string &source_string) {
            size_t first_non_space = source_string.find_first_not_of(" \t\r\n");
            if (first_non_space == std::string::npos) {
                return "";
            }
            size_t last_non_space = source_string.find_last_not_of(" \t\r\n");
            return source_string.substr(first_non_space, (last_non_space - first_non_space + 1));
        }

        static inline std::string compute_sha256_hexadecimal_digest(const std::string &input_text, size_t character_count = 16) {
            static const uint32_t initial_hash_values[8] = {
                0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
                0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19
            };
            static const uint32_t round_constants[64] = {
                0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
                0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
                0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
                0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
                0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
                0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
                0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
                0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2
            };
            std::vector<uint8_t> message_byte_buffer(input_text.begin(), input_text.end());
            uint64_t original_bit_length = static_cast<uint64_t>(message_byte_buffer.size()) * 8ULL;
            message_byte_buffer.push_back(0x80);
            while ((message_byte_buffer.size() % 64) != 56) {
                message_byte_buffer.push_back(0x00);
            }
            for (int bit_shift_offset = 56; bit_shift_offset >= 0; bit_shift_offset -= 8) {
                message_byte_buffer.push_back(static_cast<uint8_t>((original_bit_length >> bit_shift_offset) & 0xFF));
            }
            uint32_t state_hash_registers[8];
            for (size_t state_index = 0; state_index < 8; ++state_index) {
                state_hash_registers[state_index] = initial_hash_values[state_index];
            }
            for (size_t chunk_byte_offset = 0; chunk_byte_offset < message_byte_buffer.size(); chunk_byte_offset += 64) {
                uint32_t message_schedule_words[64];
                for (size_t word_index = 0; word_index < 16; ++word_index) {
                    size_t base_index = chunk_byte_offset + (word_index * 4);
                    message_schedule_words[word_index] = (static_cast<uint32_t>(message_byte_buffer[base_index]) << 24) |
                                                         (static_cast<uint32_t>(message_byte_buffer[base_index + 1]) << 16) |
                                                         (static_cast<uint32_t>(message_byte_buffer[base_index + 2]) << 8) |
                                                         (static_cast<uint32_t>(message_byte_buffer[base_index + 3]));
                }
                for (size_t word_index = 16; word_index < 64; ++word_index) {
                    uint32_t s0 = right_rotate_uint32(message_schedule_words[word_index - 15], 7) ^
                                  right_rotate_uint32(message_schedule_words[word_index - 15], 18) ^
                                  (message_schedule_words[word_index - 15] >> 3);
                    uint32_t s1 = right_rotate_uint32(message_schedule_words[word_index - 2], 17) ^
                                  right_rotate_uint32(message_schedule_words[word_index - 2], 19) ^
                                  (message_schedule_words[word_index - 2] >> 10);
                    message_schedule_words[word_index] = message_schedule_words[word_index - 16] + s0 + message_schedule_words[word_index - 7] + s1;
                }
                uint32_t temporary_a = state_hash_registers[0];
                uint32_t temporary_b = state_hash_registers[1];
                uint32_t temporary_c = state_hash_registers[2];
                uint32_t temporary_d = state_hash_registers[3];
                uint32_t temporary_e = state_hash_registers[4];
                uint32_t temporary_f = state_hash_registers[5];
                uint32_t temporary_g = state_hash_registers[6];
                uint32_t temporary_h = state_hash_registers[7];
                for (size_t round_index = 0; round_index < 64; ++round_index) {
                    uint32_t sigma1 = right_rotate_uint32(temporary_e, 6) ^ right_rotate_uint32(temporary_e, 11) ^ right_rotate_uint32(temporary_e, 25);
                    uint32_t choose = (temporary_e & temporary_f) ^ ((~temporary_e) & temporary_g);
                    uint32_t temp1 = temporary_h + sigma1 + choose + round_constants[round_index] + message_schedule_words[round_index];
                    uint32_t sigma0 = right_rotate_uint32(temporary_a, 2) ^ right_rotate_uint32(temporary_a, 13) ^ right_rotate_uint32(temporary_a, 22);
                    uint32_t majority = (temporary_a & temporary_b) ^ (temporary_a & temporary_c) ^ (temporary_b & temporary_c);
                    uint32_t temp2 = sigma0 + majority;
                    temporary_h = temporary_g;
                    temporary_g = temporary_f;
                    temporary_f = temporary_e;
                    temporary_e = temporary_d + temp1;
                    temporary_d = temporary_c;
                    temporary_c = temporary_b;
                    temporary_b = temporary_a;
                    temporary_a = temp1 + temp2;
                }
                state_hash_registers[0] += temporary_a;
                state_hash_registers[1] += temporary_b;
                state_hash_registers[2] += temporary_c;
                state_hash_registers[3] += temporary_d;
                state_hash_registers[4] += temporary_e;
                state_hash_registers[5] += temporary_f;
                state_hash_registers[6] += temporary_g;
                state_hash_registers[7] += temporary_h;
            }
            char hexadecimal_character_buffer[65] = {0};
            snprintf(hexadecimal_character_buffer, sizeof(hexadecimal_character_buffer),
                     "%08x%08x%08x%08x%08x%08x%08x%08x",
                     state_hash_registers[0], state_hash_registers[1], state_hash_registers[2], state_hash_registers[3],
                     state_hash_registers[4], state_hash_registers[5], state_hash_registers[6], state_hash_registers[7]);
            std::string final_digest_string(hexadecimal_character_buffer);
            if (character_count > 0 && character_count < final_digest_string.length()) {
                return final_digest_string.substr(0, character_count);
            }
            return final_digest_string;
        }

        static inline std::string read_system_property(const char *property_name) {
#if defined(__ANDROID__)
            char property_value_buffer[PROP_VALUE_MAX] = {0};
            int property_value_length = __system_property_get(property_name, property_value_buffer);
            if (property_value_length > 0) {
                return trim_string(std::string(property_value_buffer, property_value_length));
            }
#endif
            return std::string();
        }
    } // namespace detail

    struct HardwarePropertyEntry {
        std::string property_name;
        std::string property_value;
    };

    class SiliconIdentity {
    public:
        static constexpr const char *IMMUTABLE_PROPERTY_KEYS[11] = {
            "ro.boot.serialno",
            "ro.serialno",
            "ro.product.board",
            "ro.board.platform",
            "ro.boot.hardware",
            "ro.hardware",
            "ro.product.brand",
            "ro.product.manufacturer",
            "ro.product.model",
            "ro.product.name",
            "ro.product.device"
        };

        static std::vector<HardwarePropertyEntry> retrieve_raw_hardware_properties() {
            std::vector<HardwarePropertyEntry> retrieved_properties;
            for (const char *property_key : IMMUTABLE_PROPERTY_KEYS) {
                std::string property_value = detail::read_system_property(property_key);
                if (!property_value.empty() && property_value != "unknown") {
                    retrieved_properties.push_back({std::string(property_key), property_value});
                }
            }
            return retrieved_properties;
        }

        static std::string build_entropy_string(const std::vector<HardwarePropertyEntry> &property_entries) {
            std::string entropy_accumulator;
            for (const auto &entry : property_entries) {
                entropy_accumulator += entry.property_name + ":" + entry.property_value + ";";
            }
            return entropy_accumulator;
        }

        static std::string build_entropy_string() {
            return build_entropy_string(retrieve_raw_hardware_properties());
        }

        static std::string get_unique_identifier_16_hex() {
            std::string entropy_string = build_entropy_string();
            if (entropy_string.empty()) {
                return "0000000000000000";
            }
            return detail::compute_sha256_hexadecimal_digest(entropy_string, 16);
        }

        static std::string get_unique_identifier_full_sha256() {
            std::string entropy_string = build_entropy_string();
            if (entropy_string.empty()) {
                return "0000000000000000000000000000000000000000000000000000000000000000";
            }
            return detail::compute_sha256_hexadecimal_digest(entropy_string, 64);
        }
    };
} // namespace silicon

#endif // SILICON_IDENTITY_HPP
