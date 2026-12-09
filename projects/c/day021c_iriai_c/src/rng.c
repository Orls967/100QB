#include "rng.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

#define IRIAI_PI 3.14159265358979323846

void iriai_fnv_init(IriaiFNV1a* h) {
    h->state = IRIAI_FNV1A_OFFSET;
}

void iriai_fnv_bytes(IriaiFNV1a* h, const char* data, size_t len) {
    uint64_t s = h->state;
    for (size_t i = 0; i < len; ++i) {
        s ^= (uint8_t)data[i];
        s *= IRIAI_FNV1A_PRIME;
    }
    h->state = s;
}

void iriai_fnv_cstr(IriaiFNV1a* h, const char* s) {
    iriai_fnv_bytes(h, s, strlen(s));
}

void iriai_fnv_hex(const IriaiFNV1a* h, char out[17]) {
    snprintf(out, 17, "%016llx", (unsigned long long)h->state);
}

uint64_t iriai_fnv_hash_bytes(const char* data, size_t len) {
    IriaiFNV1a h;
    iriai_fnv_init(&h);
    iriai_fnv_bytes(&h, data, len);
    return h.state;
}

uint64_t iriai_splitmix64_step(uint64_t* state) {
    *state += 0x9e3779b97f4a7c15ULL;
    uint64_t z = *state;
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
    return z ^ (z >> 31);
}

void iriai_rng_seed(IriaiXoshiro* g, uint64_t seed) {
    uint64_t sm = seed ^ 0x517cc1b727220a95ULL;
    for (int i = 0; i < 4; ++i) {
        g->s[i] = iriai_splitmix64_step(&sm);
    }
}

static inline uint64_t iriai_rotl(uint64_t x, int k) {
    return (x << k) | (x >> (64 - k));
}

uint64_t iriai_rng_u64(IriaiXoshiro* g) {
    uint64_t res = iriai_rotl(g->s[0] + g->s[3], 23) + g->s[0];
    uint64_t t = g->s[1] << 17;
    g->s[2] ^= g->s[0];
    g->s[3] ^= g->s[1];
    g->s[1] ^= g->s[2];
    g->s[0] ^= g->s[3];
    g->s[2] ^= t;
    g->s[3] = iriai_rotl(g->s[3], 45);
    return res;
}

double iriai_rng_double(IriaiXoshiro* g) {
    return (double)(iriai_rng_u64(g) >> 11) * (1.0 / 9007199254740992.0);
}

double iriai_rng_normal(IriaiXoshiro* g) {
    double u1 = iriai_rng_double(g);
    if (u1 < 1e-12) u1 = 1e-12;
    double u2 = iriai_rng_double(g);
    return sqrt(-2.0 * log(u1)) * cos(2.0 * IRIAI_PI * u2);
}

int iriai_rng_poisson(IriaiXoshiro* g, double lambda) {
    if (lambda <= 0.0) return 0;
    if (lambda > 30.0) {
        double v = lambda + sqrt(lambda) * iriai_rng_normal(g);
        return v < 0.0 ? 0 : (int)llround(v);
    }
    double l = exp(-lambda);
    int k = 0;
    double p = 1.0;
    do {
        ++k;
        p *= iriai_rng_double(g);
    } while (p > l);
    return k - 1;
}

double iriai_rng_gamma(IriaiXoshiro* g, double shape, double scale) {
    if (shape <= 0.0 || scale <= 0.0) return 0.0;
    if (shape < 1.0) {
        double u = iriai_rng_double(g);
        if (u < 1e-12) u = 1e-12;
        return iriai_rng_gamma(g, shape + 1.0, scale) * pow(u, 1.0 / shape);
    }
    double d = shape - 1.0 / 3.0;
    double c = 1.0 / sqrt(9.0 * d);
    for (;;) {
        double x = iriai_rng_normal(g);
        double v = 1.0 + c * x;
        if (v <= 0.0) continue;
        double v3 = v * v * v;
        double u = iriai_rng_double(g);
        if (u < 1.0 - 0.0331 * (x * x) * (x * x)) return d * v3 * scale;
        if (log(u) < 0.5 * x * x + d * (1.0 - v3 + log(v3))) return d * v3 * scale;
    }
}

double iriai_rng_beta(IriaiXoshiro* g, double alpha, double beta_p) {
    double x = iriai_rng_gamma(g, alpha, 1.0);
    double y = iriai_rng_gamma(g, beta_p, 1.0);
    if (x + y <= 0.0) return 0.5;
    return x / (x + y);
}

double iriai_rng_weibull(IriaiXoshiro* g, double shape, double scale) {
    double u = iriai_rng_double(g);
    if (u < 1e-12) u = 1e-12;
    return scale * pow(-log(u), 1.0 / shape);
}

size_t iriai_fmt_i64(char* dst, int64_t v) {
    size_t pos = 0;
    if (v == 0) {
        dst[0] = '0';
        return 1;
    }
    uint64_t uv = 0;
    if (v < 0) {
        dst[pos++] = '-';
        uv = (uint64_t)(-(v + 1)) + 1ULL;
    } else {
        uv = (uint64_t)v;
    }
    char tmp[24];
    size_t n = 0;
    while (uv > 0) {
        tmp[n++] = (char)('0' + (uv % 10ULL));
        uv /= 10ULL;
    }
    for (size_t i = 0; i < n; ++i) {
        dst[pos++] = tmp[n - 1 - i];
    }
    return pos;
}

size_t iriai_fmt_fixed(char* dst, double v, int decimals) {
    if (!isfinite(v)) {
        dst[0] = '0'; dst[1] = '.'; dst[2] = '0';
        return 3;
    }
    size_t pos = 0;
    if (v < 0.0) {
        dst[pos++] = '-';
        v = -v;
    }
    double pow10 = 1.0;
    for (int i = 0; i < decimals; ++i) pow10 *= 10.0;
    int64_t scaled = (int64_t)llround(v * pow10);
    int64_t ip = scaled / (int64_t)pow10;
    int64_t fp = scaled % (int64_t)pow10;
    pos += iriai_fmt_i64(dst + pos, ip);
    if (decimals <= 0) return pos;
    dst[pos++] = '.';
    for (int i = decimals - 1; i >= 0; --i) {
        dst[pos + (size_t)i] = (char)('0' + (fp % 10));
        fp /= 10;
    }
    return pos + (size_t)decimals;
}
