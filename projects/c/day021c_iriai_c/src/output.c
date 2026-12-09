#include "output.h"
#include "rng.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

const char* iriai_scenarios_csv_header(void) {
    return "_scenario,disruption,fuel_regime,regen_regime,capacity,rule,policy,"
           "init_standing_wood_unit,regrown_wood_unit,harvested_wood_unit,poached_lost_wood_unit,final_standing_wood_unit,"
           "init_unmet_fuel_unit,requested_fuel_unit,supplied_fuel_unit,deferred_fuel_unit,final_unmet_fuel_unit,"
           "init_free_slot_unit,opened_slot_unit,used_slot_unit,idle_lost_slot_unit,final_free_slot_unit,"
           "canopy_depletion_peak_ratio,permit_wait_tick,hearth_wait_tick,patrol_wait_tick,"
           "no_show_idle_slot_unit,offseason_idle_slot_unit,watershed_risk_ratio,fuel_access_gap_ratio,"
           "median_recovery_tick,pair_coupling_score,expected_pairs,observed_pairs,missing_pairs,self_pairs\n";
}

size_t iriai_format_scenario_row(char* dst, const IriaiScenarioResult* r) {
    size_t pos = 0;
    pos += (size_t)sprintf(dst + pos, "sc_%05d,", r->spec.id);
    pos += iriai_fmt_i64(dst + pos, r->spec.disruption); dst[pos++] = ',';
    pos += iriai_fmt_i64(dst + pos, r->spec.fuel_regime); dst[pos++] = ',';
    pos += iriai_fmt_i64(dst + pos, r->spec.regen_regime); dst[pos++] = ',';
    pos += iriai_fmt_i64(dst + pos, r->spec.capacity); dst[pos++] = ',';
    pos += iriai_fmt_i64(dst + pos, r->spec.rule); dst[pos++] = ',';
    pos += iriai_fmt_i64(dst + pos, r->spec.policy); dst[pos++] = ',';

    int64_t ints[15] = {
        r->init_standing_wood_unit, r->regrown_wood_unit, r->harvested_wood_unit, r->poached_lost_wood_unit, r->final_standing_wood_unit,
        r->init_unmet_fuel_unit, r->requested_fuel_unit, r->supplied_fuel_unit, r->deferred_fuel_unit, r->final_unmet_fuel_unit,
        r->init_free_slot_unit, r->opened_slot_unit, r->used_slot_unit, r->idle_lost_slot_unit, r->final_free_slot_unit
    };
    for (int i = 0; i < 15; ++i) {
        pos += iriai_fmt_i64(dst + pos, ints[i]);
        dst[pos++] = ',';
    }
    pos += iriai_fmt_fixed(dst + pos, r->canopy_depletion_peak_ratio, 6); dst[pos++] = ',';
    pos += iriai_fmt_fixed(dst + pos, r->permit_wait_tick, 4); dst[pos++] = ',';
    pos += iriai_fmt_fixed(dst + pos, r->hearth_wait_tick, 4); dst[pos++] = ',';
    pos += iriai_fmt_fixed(dst + pos, r->patrol_wait_tick, 4); dst[pos++] = ',';
    pos += iriai_fmt_i64(dst + pos, r->no_show_idle_slot_unit); dst[pos++] = ',';
    pos += iriai_fmt_i64(dst + pos, r->offseason_idle_slot_unit); dst[pos++] = ',';
    pos += iriai_fmt_fixed(dst + pos, r->watershed_risk_ratio, 6); dst[pos++] = ',';
    pos += iriai_fmt_fixed(dst + pos, r->fuel_access_gap_ratio, 6); dst[pos++] = ',';
    pos += iriai_fmt_fixed(dst + pos, r->median_recovery_tick, 2); dst[pos++] = ',';
    pos += iriai_fmt_fixed(dst + pos, r->pair_coupling_score, 6); dst[pos++] = ',';
    pos += iriai_fmt_i64(dst + pos, r->expected_pairs); dst[pos++] = ',';
    pos += iriai_fmt_i64(dst + pos, r->observed_pairs); dst[pos++] = ',';
    pos += iriai_fmt_i64(dst + pos, r->missing_pairs); dst[pos++] = ',';
    pos += iriai_fmt_i64(dst + pos, r->self_pairs); dst[pos++] = '\n';
    dst[pos] = '\0';
    return pos;
}

void iriai_write_scenarios_csv(const char* path, const IriaiScenarioResult* results, int n, char hex_out[17]) {
    FILE* fp = fopen(path, "wb");
    if (!fp) return;
    const char* hdr = iriai_scenarios_csv_header();
    IriaiFNV1a h;
    iriai_fnv_init(&h);
    iriai_fnv_cstr(&h, hdr);
    fputs(hdr, fp);

    char row[768];
    for (int i = 0; i < n; ++i) {
        size_t len = iriai_format_scenario_row(row, &results[i]);
        iriai_fnv_bytes(&h, row, len);
        fwrite(row, 1, len, fp);
    }
    fclose(fp);
    iriai_fnv_hex(&h, hex_out);
}

void iriai_hash_scenarios_csv(const IriaiScenarioResult* results, int n, char hex_out[17]) {
    const char* hdr = iriai_scenarios_csv_header();
    IriaiFNV1a h;
    iriai_fnv_init(&h);
    iriai_fnv_cstr(&h, hdr);
    char row[768];
    for (int i = 0; i < n; ++i) {
        size_t len = iriai_format_scenario_row(row, &results[i]);
        iriai_fnv_bytes(&h, row, len);
    }
    iriai_fnv_hex(&h, hex_out);
}

void iriai_write_samples(const char* dir, const IriaiScenarioResult* results, int n) {
    const char* hdr = iriai_scenarios_csv_header();
    const char* hdr_rest = strchr(hdr, ',') + 1;
    int limit = n < 60 ? n : 60;
    char path[512], row[768];
    for (int i = 0; i < limit; ++i) {
        snprintf(path, sizeof(path), "%s/sc_%05d.csv", dir, i);
        FILE* fp = fopen(path, "wb");
        if (!fp) continue;
        fputs(hdr_rest, fp);
        size_t len = iriai_format_scenario_row(row, &results[i]);
        const char* comma = strchr(row, ',');
        if (comma) {
            size_t off = (size_t)(comma - row) + 1;
            fwrite(row + off, 1, len - off, fp);
        }
        fclose(fp);
    }
}

void iriai_write_traces(const char* path, const IriaiTraceRecord* traces, int n) {
    FILE* fp = fopen(path, "wb");
    if (!fp) return;
    fputs("scenario_id,tick,src_ent,dst_ent,route_kind,harvested_wood,poached_wood,supplied_fuel,deferred_fuel\n", fp);
    for (int i = 0; i < n; ++i) {
        const IriaiTraceRecord* t = &traces[i];
        fprintf(fp, "%d,%d,%d,%d,%u,%lld,%lld,%lld,%lld\n",
                t->scenario_id, t->tick, t->src_ent, t->dst_ent, (unsigned)t->route_kind,
                (long long)t->harvested_wood, (long long)t->poached_wood,
                (long long)t->supplied_fuel, (long long)t->deferred_fuel);
    }
    fclose(fp);
}

void iriai_write_stages(const char* dir, const IriaiStage stages[IRIAI_TOTAL_STAGES]) {
    char path[512];
    snprintf(path, sizeof(path), "%s/stages_manifest.csv", dir);
    FILE* fp = fopen(path, "wb");
    if (!fp) return;
    fputs("stage_id,group,title,artifact,status\n", fp);
    for (int i = 0; i < IRIAI_TOTAL_STAGES; ++i) {
        fprintf(fp, "%s,%s,%s,%s,%s\n", stages[i].id, stages[i].group, stages[i].title, stages[i].artifact, stages[i].status);
    }
    fclose(fp);
}

int iriai_write_manifest(const char* dir, int n_sc, int n_svg, int n_stg, int n_tr, int n_smp) {
    int total = n_sc + n_svg + n_stg + n_tr + n_smp;
    char path[512];
    snprintf(path, sizeof(path), "%s/manifest_summary.json", dir);
    FILE* fp = fopen(path, "wb");
    if (fp) {
        fprintf(fp, "{\n  \"scenarios\": %d,\n  \"svgs\": %d,\n  \"stages\": %d,\n  \"traces\": %d,\n  \"samples\": %d,\n  \"logical_manifest_entries\": %d\n}\n",
                n_sc, n_svg, n_stg, n_tr, n_smp, total);
        fclose(fp);
    }
    return total;
}

void iriai_sha256_file(const char* path, char hex_out[65]) {
    hex_out[0] = '\0';
    FILE* fp = fopen(path, "rb");
    if (!fp) return;
    fseek(fp, 0, SEEK_END);
    long fsz = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    size_t sz = fsz > 0 ? (size_t)fsz : 0;
    size_t pad_len = ((sz + 9 + 63) / 64) * 64;
    uint8_t* data = (uint8_t*)calloc(pad_len, 1);
    if (sz > 0) (void)fread(data, 1, sz, fp);
    fclose(fp);

    data[sz] = 0x80;
    uint64_t bitlen = (uint64_t)sz * 8ULL;
    for (int i = 0; i < 8; ++i) data[pad_len - 1 - i] = (uint8_t)((bitlen >> (i * 8)) & 0xFFU);

    static const uint32_t k[64] = {
        0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
        0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
        0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
        0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
        0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
        0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
        0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
        0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2
    };
    uint32_t h[8] = {0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19};

    for (size_t off = 0; off < pad_len; off += 64) {
        uint32_t w[64];
        for (int i = 0; i < 16; ++i) {
            w[i] = ((uint32_t)data[off + i * 4] << 24) | ((uint32_t)data[off + i * 4 + 1] << 16) |
                   ((uint32_t)data[off + i * 4 + 2] << 8) | (uint32_t)data[off + i * 4 + 3];
        }
        for (int i = 16; i < 64; ++i) {
            uint32_t s0 = ((w[i-15] >> 7) | (w[i-15] << 25)) ^ ((w[i-15] >> 18) | (w[i-15] << 14)) ^ (w[i-15] >> 3);
            uint32_t s1 = ((w[i-2] >> 17) | (w[i-2] << 15)) ^ ((w[i-2] >> 19) | (w[i-2] << 13)) ^ (w[i-2] >> 10);
            w[i] = w[i - 16] + s0 + w[i - 7] + s1;
        }
        uint32_t a = h[0], b = h[1], c = h[2], d = h[3], e = h[4], f = h[5], g = h[6], hh = h[7];
        for (int i = 0; i < 64; ++i) {
            uint32_t S1 = ((e >> 6) | (e << 26)) ^ ((e >> 11) | (e << 21)) ^ ((e >> 25) | (e << 7));
            uint32_t ch = (e & f) ^ ((~e) & g);
            uint32_t t1 = hh + S1 + ch + k[i] + w[i];
            uint32_t S0 = ((a >> 2) | (a << 30)) ^ ((a >> 13) | (a << 19)) ^ ((a >> 22) | (a << 10));
            uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
            uint32_t t2 = S0 + maj;
            hh = g; g = f; f = e; e = d + t1;
            d = c; c = b; b = a; a = t1 + t2;
        }
        h[0] += a; h[1] += b; h[2] += c; h[3] += d;
        h[4] += e; h[5] += f; h[6] += g; h[7] += hh;
    }
    free(data);
    for (int i = 0; i < 8; ++i) sprintf(hex_out + i * 8, "%08x", h[i]);
    hex_out[64] = '\0';
}
