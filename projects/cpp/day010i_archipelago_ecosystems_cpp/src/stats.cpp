#include "stats.hpp"
#include <algorithm>
#include <bit>

namespace nawasagara {

__extension__ using u128 = unsigned __int128;

int64_t abs64(int64_t x) { return x < 0 ? -x : x; }

int64_t clamp64(int64_t x, int64_t lo, int64_t hi) {
    if (x < lo) return lo;
    if (x > hi) return hi;
    return x;
}

int64_t min64(int64_t a, int64_t b) { return a < b ? a : b; }
int64_t max64(int64_t a, int64_t b) { return a > b ? a : b; }

int64_t fp_mul_div(int64_t a, int64_t b, int64_t denom) {
    if (denom == 0 || a == 0 || b == 0) return 0;
    if (a > -1000000000LL && a < 1000000000LL && b > -1000000000LL && b < 1000000000LL) {
        return (a * b) / denom;
    }
    bool neg = ((a < 0) != (b < 0)) != (denom < 0);
    uint64_t ua = static_cast<uint64_t>(abs64(a));
    uint64_t ub = static_cast<uint64_t>(abs64(b));
    uint64_t ud = static_cast<uint64_t>(abs64(denom));
    u128 prod = static_cast<u128>(ua) * static_cast<u128>(ub);
    uint64_t q = static_cast<uint64_t>(prod / ud);
    return neg ? -static_cast<int64_t>(q) : static_cast<int64_t>(q);
}

int64_t fp_mul(int64_t a, int64_t b) {
    return fp_mul_div(a, b, FP_SCALE);
}

int64_t fp_div(int64_t a, int64_t b) {
    if (b == 0) return 0;
    return fp_mul_div(a, FP_SCALE, b);
}

uint64_t isqrt_u64(uint64_t n) {
    if (n == 0) return 0;
    uint64_t x = 1ULL << ((std::bit_width(n) + 1) / 2);
    for (;;) {
        uint64_t y = (x + n / x) >> 1;
        if (y >= x) return x;
        x = y;
    }
}

std::string fmt_fp4(int64_t v) {
    bool neg = v < 0;
    uint64_t uv = static_cast<uint64_t>(abs64(v));
    uint64_t whole = uv / static_cast<uint64_t>(FP_SCALE);
    uint64_t frac = uv % static_cast<uint64_t>(FP_SCALE);
    char buf[32];
    int pos = 32;
    for (int i = 0; i < 4; ++i) {
        buf[--pos] = static_cast<char>('0' + (frac % 10));
        frac /= 10;
    }
    buf[--pos] = '.';
    if (whole == 0) {
        buf[--pos] = '0';
    } else {
        while (whole > 0) {
            buf[--pos] = static_cast<char>('0' + (whole % 10));
            whole /= 10;
        }
    }
    if (neg) buf[--pos] = '-';
    return std::string(buf + pos, static_cast<size_t>(32 - pos));
}

std::string fmt_fp2(int64_t v) {
    uint64_t rounded = (static_cast<uint64_t>(abs64(v)) + 50ULL) / 100ULL;
    uint64_t whole = rounded / 100ULL;
    uint64_t frac = rounded % 100ULL;
    std::string s = std::to_string(whole) + ".";
    s.push_back(static_cast<char>('0' + (frac / 10)));
    s.push_back(static_cast<char>('0' + (frac % 10)));
    if (v < 0 && rounded > 0) return "-" + s;
    return s;
}

int64_t mean_fp(const std::vector<int64_t>& xs) {
    if (xs.empty()) return 0;
    int64_t sum = 0;
    for (int64_t x : xs) sum += x;
    return sum / static_cast<int64_t>(xs.size());
}

void ci95_fp(const std::vector<int64_t>& xs, int64_t& mu, int64_t& lo, int64_t& hi) {
    size_t n = xs.size();
    if (n == 0) { mu = lo = hi = 0; return; }
    mu = mean_fp(xs);
    if (n == 1) { lo = hi = mu; return; }
    uint64_t var_sum = 0;
    for (int64_t x : xs) {
        uint64_t d = static_cast<uint64_t>(abs64(x - mu));
        var_sum += d * d;
    }
    uint64_t s2 = var_sum / static_cast<uint64_t>(n - 1);
    int64_t se = static_cast<int64_t>(isqrt_u64(s2 / static_cast<uint64_t>(n)));
    int64_t half = fp_mul(19600, se);
    lo = mu - half;
    hi = mu + half;
}

std::pair<int64_t, int64_t> median_iqr_fp(const std::vector<int64_t>& xs) {
    if (xs.empty()) return {0, 0};
    std::vector<int64_t> cp = xs;
    std::sort(cp.begin(), cp.end());
    size_t n = cp.size();
    int64_t med = (n % 2 == 1) ? cp[n / 2] : (cp[n / 2 - 1] + cp[n / 2]) / 2;
    return {med, cp[(3 * n) / 4] - cp[n / 4]};
}

int64_t jain_equity_fp(const std::vector<int64_t>& xs) {
    size_t n = xs.size();
    if (n == 0) return FP_SCALE;
    int64_t sum = 0;
    uint64_t sum_sq = 0;
    for (int64_t x : xs) {
        sum += x;
        uint64_t ux = static_cast<uint64_t>(abs64(x));
        sum_sq += ux * ux;
    }
    if (sum_sq == 0) return FP_SCALE;
    uint64_t us = static_cast<uint64_t>(abs64(sum));
    u128 num = static_cast<u128>(us) * static_cast<u128>(us) * static_cast<u128>(FP_SCALE);
    u128 den = static_cast<u128>(n) * static_cast<u128>(sum_sq);
    if (num >= den * static_cast<u128>(FP_SCALE)) return FP_SCALE;
    return static_cast<int64_t>(num / den);
}

int64_t gini_coeff_fp(const std::vector<int64_t>& xs) {
    size_t n = xs.size();
    if (n == 0) return 0;
    int64_t sum = 0;
    for (int64_t x : xs) sum += x;
    if (sum <= 0) return 0;
    int64_t diff_sum = 0;
    for (size_t i = 0; i < n; ++i) {
        for (size_t j = 0; j < n; ++j) {
            diff_sum += abs64(xs[i] - xs[j]);
        }
    }
    return fp_mul_div(diff_sum, FP_SCALE, 2 * static_cast<int64_t>(n) * sum);
}

} // namespace nawasagara
