#include "rng.h"

#include <math.h>
#include <stdio.h>

static uint64_t rotl64(uint64_t x, int k) {
    return (x << k) | (x >> (64 - k));
}

void cl_fnv1a_init(cl_fnv1a_t *h) {
    h->state = CL_FNV1A_OFFSET_BASIS;
}

void cl_fnv1a_write_bytes(cl_fnv1a_t *h, const char *data, size_t len) {
    uint64_t s = h->state;
    for (size_t i = 0; i < len; ++i) {
        s ^= (uint8_t)data[i];
        s *= CL_FNV1A_PRIME;
    }
    h->state = s;
}

void cl_fnv1a_write_str(cl_fnv1a_t *h, const char *s) {
    uint64_t st = h->state;
    for (size_t i = 0; s[i] != '\0'; ++i) {
        st ^= (uint8_t)s[i];
        st *= CL_FNV1A_PRIME;
    }
    h->state = st;
}

void cl_fnv1a_hex(const cl_fnv1a_t *h, char out[17]) {
    snprintf(out, 17, "%016llx", (unsigned long long)h->state);
}

uint64_t cl_hash_bytes(const char *data, size_t len) {
    cl_fnv1a_t h;
    cl_fnv1a_init(&h);
    cl_fnv1a_write_bytes(&h, data, len);
    return h.state;
}

uint64_t cl_splitmix64_step(uint64_t *state) {
    *state += UINT64_C(0x9e3779b97f4a7c15);
    uint64_t z = *state;
    z = (z ^ (z >> 30)) * UINT64_C(0xbf58476d1ce4e5b9);
    z = (z ^ (z >> 27)) * UINT64_C(0x94d049bb133111eb);
    return z ^ (z >> 31);
}

uint64_t cl_splitmix64_hash(uint64_t x) {
    uint64_t s = x;
    return cl_splitmix64_step(&s);
}

double cl_pair_noise(uint64_t i, uint64_t j, uint64_t scenario) {
    uint64_t key = ((i + 1ULL) * UINT64_C(0x9e3779b97f4a7c15)) ^
                   ((j + 1ULL) * UINT64_C(0xbf58476d1ce4e5b9)) ^
                   ((scenario + 1ULL) * UINT64_C(0x94d049bb133111eb));
    uint64_t h = cl_splitmix64_hash(key);
    double u = (double)(h >> 11) * (1.0 / 9007199254740992.0);
    return u * 2.0 - 1.0;
}

void cl_rng_seed(cl_xoshiro256pp_t *g, uint64_t seed) {
    uint64_t sm = seed ^ UINT64_C(0x517cc1b727220a95);
    for (int i = 0; i < 4; ++i) {
        g->s[i] = cl_splitmix64_step(&sm);
    }
}

uint64_t cl_rng_u64(cl_xoshiro256pp_t *g) {
    const uint64_t res = rotl64(g->s[0] + g->s[3], 23) + g->s[0];
    const uint64_t t = g->s[1] << 17;
    g->s[2] ^= g->s[0];
    g->s[3] ^= g->s[1];
    g->s[1] ^= g->s[2];
    g->s[0] ^= g->s[3];
    g->s[2] ^= t;
    g->s[3] = rotl64(g->s[3], 45);
    return res;
}

double cl_rng_double(cl_xoshiro256pp_t *g) {
    return (double)(cl_rng_u64(g) >> 11) * (1.0 / 9007199254740992.0);
}

double cl_rng_normal(cl_xoshiro256pp_t *g) {
    double u1 = cl_rng_double(g);
    if (u1 < 1e-12) {
        u1 = 1e-12;
    }
    double u2 = cl_rng_double(g);
    return sqrt(-2.0 * log(u1)) * cos(6.28318530717958647692 * u2);
}

int cl_rng_poisson(cl_xoshiro256pp_t *g, double lambda) {
    if (lambda <= 0.0) {
        return 0;
    }
    if (lambda < 30.0) {
        double l = exp(-lambda);
        int k = 0;
        double p = 1.0;
        for (;;) {
            ++k;
            p *= cl_rng_double(g);
            if (p <= l) {
                return k - 1;
            }
        }
    }
    double val = lambda + sqrt(lambda) * cl_rng_normal(g) + 0.5;
    if (val < 0.0) {
        return 0;
    }
    return (int)val;
}

double cl_rng_gamma(cl_xoshiro256pp_t *g, double shape, double scale) {
    if (shape <= 0.0 || scale <= 0.0) {
        return 0.0;
    }
    if (shape < 1.0) {
        double u = cl_rng_double(g);
        if (u < 1e-12) {
            u = 1e-12;
        }
        return cl_rng_gamma(g, shape + 1.0, scale) * pow(u, 1.0 / shape);
    }
    double d = shape - 1.0 / 3.0;
    double c = 1.0 / sqrt(9.0 * d);
    for (;;) {
        double x = cl_rng_normal(g);
        double v = 1.0 + c * x;
        if (v <= 0.0) {
            continue;
        }
        v = v * v * v;
        double u = cl_rng_double(g);
        if (u < 1.0 - 0.0331 * (x * x) * (x * x)) {
            return d * v * scale;
        }
        if (log(u) < 0.5 * x * x + d * (1.0 - v + log(v))) {
            return d * v * scale;
        }
    }
}

double cl_rng_beta(cl_xoshiro256pp_t *g, double alpha, double beta_p) {
    double x = cl_rng_gamma(g, alpha, 1.0);
    double y = cl_rng_gamma(g, beta_p, 1.0);
    if (x + y <= 0.0) {
        return 0.5;
    }
    return x / (x + y);
}

double cl_rng_weibull(cl_xoshiro256pp_t *g, double shape, double scale) {
    double u = cl_rng_double(g);
    if (u < 1e-12) {
        u = 1e-12;
    }
    return scale * pow(-log(u), 1.0 / shape);
}

double cl_rng_lognormal(cl_xoshiro256pp_t *g, double mu, double sigma) {
    return exp(mu + sigma * cl_rng_normal(g));
}

int cl_rng_categorical(cl_xoshiro256pp_t *g, const double *weights, int count) {
    double sum = 0.0;
    for (int i = 0; i < count; ++i) {
        if (weights[i] > 0.0) {
            sum += weights[i];
        }
    }
    if (sum <= 0.0) {
        return 0;
    }
    double u = cl_rng_double(g) * sum;
    double acc = 0.0;
    for (int i = 0; i < count; ++i) {
        if (weights[i] > 0.0) {
            acc += weights[i];
            if (u <= acc) {
                return i;
            }
        }
    }
    return count - 1;
}
