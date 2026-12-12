#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace bojagi {

inline constexpr uint64_t kFNV1aOffset64 = 14695981039346656037ULL;
inline constexpr uint64_t kFNV1aPrime64 = 1099511628211ULL;

inline uint64_t fnv1a64_init() noexcept { return kFNV1aOffset64; }

inline uint64_t fnv1a64_update(uint64_t h, const char* data, std::size_t len) noexcept {
    for (std::size_t i = 0; i < len; ++i) {
        h ^= static_cast<uint8_t>(data[i]);
        h *= kFNV1aPrime64;
    }
    return h;
}

inline uint64_t fnv1a64_update_u64_be(uint64_t h, uint64_t v) noexcept {
    for (int shift = 56; shift >= 0; shift -= 8) {
        h ^= static_cast<uint8_t>((v >> shift) & 0xffULL);
        h *= kFNV1aPrime64;
    }
    return h;
}

uint64_t combine_digests_be(const std::vector<uint64_t>& digests) noexcept;
uint64_t combine_three_be(uint64_t a, uint64_t b, uint64_t c) noexcept;

// Canonical IEEE-754 double bit pattern with -0.0 normalized to +0.0.
uint64_t double_bits_canonical(double v) noexcept;

// Zero-allocation formatters writing into caller stack buffer; return pointer past end.
char* append_i64(char* dst, int64_t v) noexcept;
char* append_hex_u64(char* dst, uint64_t v) noexcept;
char* append_hex_double(char* dst, double v) noexcept;
char* append_char(char* dst, char c) noexcept;

std::string hex_u64(uint64_t v);
std::string hex_double(double v);

}  // namespace bojagi
