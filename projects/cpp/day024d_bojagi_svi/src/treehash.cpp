#include "treehash.hpp"

#include <cstring>

namespace bojagi {

static constexpr char kHexDigits[16] = {
    '0','1','2','3','4','5','6','7','8','9','a','b','c','d','e','f'
};

uint64_t combine_digests_be(const std::vector<uint64_t>& digests) noexcept {
    uint64_t h = fnv1a64_init();
    for (uint64_t d : digests) {
        h = fnv1a64_update_u64_be(h, d);
    }
    return h;
}

uint64_t combine_three_be(uint64_t a, uint64_t b, uint64_t c) noexcept {
    uint64_t h = fnv1a64_init();
    h = fnv1a64_update_u64_be(h, a);
    h = fnv1a64_update_u64_be(h, b);
    h = fnv1a64_update_u64_be(h, c);
    return h;
}

uint64_t double_bits_canonical(double v) noexcept {
    if (v == 0.0) v = 0.0;  // normalize -0.0 -> +0.0
    uint64_t bits = 0ULL;
    std::memcpy(&bits, &v, sizeof(bits));
    return bits;
}

char* append_char(char* dst, char c) noexcept {
    *dst++ = c;
    return dst;
}

char* append_i64(char* dst, int64_t v) noexcept {
    uint64_t uv = 0;
    if (v < 0) {
        *dst++ = '-';
        uv = static_cast<uint64_t>(-(v + 1)) + 1ULL;
    } else {
        uv = static_cast<uint64_t>(v);
    }
    char tmp[24];
    int n = 0;
    do {
        tmp[n++] = static_cast<char>('0' + (uv % 10ULL));
        uv /= 10ULL;
    } while (uv > 0ULL);
    for (int i = n - 1; i >= 0; --i) {
        *dst++ = tmp[i];
    }
    return dst;
}

char* append_hex_u64(char* dst, uint64_t v) noexcept {
    for (int shift = 60; shift >= 0; shift -= 4) {
        *dst++ = kHexDigits[(v >> shift) & 0xfULL];
    }
    return dst;
}

char* append_hex_double(char* dst, double v) noexcept {
    return append_hex_u64(dst, double_bits_canonical(v));
}

std::string hex_u64(uint64_t v) {
    char buf[16];
    append_hex_u64(buf, v);
    return std::string(buf, 16);
}

std::string hex_double(double v) {
    return hex_u64(double_bits_canonical(v));
}

}  // namespace bojagi
